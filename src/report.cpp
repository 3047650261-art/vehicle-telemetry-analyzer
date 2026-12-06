#include "telemetry/report.h"

#include "report_file_io.h"
#include "sort_mode_names.h"

#include <algorithm>
#include <cerrno>
#include <cstdio>
#include <iomanip>
#include <locale>
#include <memory>
#include <sstream>
#include <system_error>

namespace telemetry {

void writeRecordDiagnostics(std::ostream& output, const std::vector<RecordDiagnostic>& diagnostics)
{
    for (const auto& diagnostic : diagnostics) {
        output << "Line " << diagnostic.sourceLine;
        if (diagnostic.relatedLine) {
            output << " (related line " << *diagnostic.relatedLine << ')';
        }
        output << ": " << diagnostic.message << '\n';
    }
}

std::string generateReport(
    const AnalysisConfig& config, const LoadResult& loadResult, const AnalysisResult& analysisResult)
{
    std::ostringstream output;
    output.exceptions(std::ios::badbit | std::ios::failbit);
    output.imbue(std::locale::classic());
    output << std::fixed << std::setprecision(2);

    const auto mode = std::find_if(detail::sortModeNames.begin(), detail::sortModeNames.end(),
                                   [&config](const auto& entry) { return entry.second == config.sortMode; });
    output << "Analysis Configuration\n"
           << "Input: " << config.inputPath.string() << '\n'
           << "Threshold: " << config.thresholdKmh << " km/h\n"
           << "Sort: " << (mode == detail::sortModeNames.end() ? "Unknown" : mode->first) << '\n'
           << "Output: " << (config.outputPath ? config.outputPath->string() : "stdout") << "\n\n";

    const auto& quality = loadResult.quality;
    output << "Data Quality Summary\n"
           << "Total records: " << quality.totalRecords << '\n'
           << "Valid records: " << quality.validRecords << '\n'
           << "Invalid records: " << quality.invalidRecords << '\n'
           << "Duplicate records: " << quality.duplicateRecords << '\n'
           << "Conflicting records: " << quality.conflictingRecords << '\n'
           << "Blank lines: " << quality.blankLines << "\n\n";

    output << "Vehicle Statistics\n"
           << "Vehicle ID\tSample Count\tMin Speed (km/h)\tMax Speed (km/h)\tAvg Speed (km/h)\t"
           << "Exceedance Count\tExceedance Rate\tGPS Sample Count\tGPS Coverage\n";
    for (const auto& vehicle : analysisResult.vehicles) {
        output << vehicle.vehicleId << '\t' << vehicle.sampleCount << '\t' << vehicle.minSpeedKmh
               << '\t' << vehicle.maxSpeedKmh << '\t' << vehicle.avgSpeedKmh << '\t'
               << vehicle.exceedanceCount << '\t' << vehicle.exceedanceRate * 100.0 << "%\t"
               << vehicle.gpsSampleCount << '\t' << vehicle.gpsCoverage * 100.0 << "%\n";
    }

    output << "\nSpeed Exceedances\n"
           << "Line\tVehicle ID\tTimestamp (UTC)\tSpeed (km/h)\tExcess (km/h)\tLatitude\tLongitude\n";
    if (analysisResult.exceedances.empty()) {
        output << "None\n";
    }
    for (const auto& exceedance : analysisResult.exceedances) {
        const auto& sample = exceedance.sample;
        output << std::setprecision(2) << sample.sourceLine << '\t' << sample.vehicleId << '\t'
               << sample.timestampUtc << '\t' << sample.speedKmh << '\t' << exceedance.excessSpeedKmh << '\t';
        if (sample.position) {
            output << std::setprecision(6) << sample.position->latitude << '\t' << sample.position->longitude;
        } else {
            output << "N/A\tN/A";
        }
        output << '\n';
    }

    output << "\nRecord Diagnostics\n";
    if (loadResult.diagnostics.empty()) {
        output << "None\n";
    }
    writeRecordDiagnostics(output, loadResult.diagnostics);
    return output.str();
}

FileWriteResult writeReportFile(const std::filesystem::path& path, const std::string& report)
{
    if (path.empty()) {
        return {"Output path is empty."};
    }

    // Exclusive creation checks and opens the destination in a single operation.
#if defined(_MSC_VER)
    std::FILE* stream = nullptr;
    const int openError = _wfopen_s(&stream, path.c_str(), L"wbx");
#else
    std::FILE* stream = std::fopen(path.c_str(), "wbx");
    const int openError = stream ? 0 : errno;
#endif
    if (!stream) {
        if (openError == EEXIST) {
            return {"Output file already exists; it was not overwritten."};
        }
        return {"Could not create report file: " + std::error_code(openError, std::generic_category()).message()};
    }

    const auto closeFile = [](std::FILE* handle) { std::fclose(handle); };
    std::unique_ptr<std::FILE, decltype(closeFile)> file(stream, closeFile);
    const bool written = detail::writeReportBytes(file.get(), report) == report.size();
    const int closeResult = detail::closeReportFile(file.release());
    if (!written) {
        return {"Could not write the complete report file."};
    }
    if (closeResult != 0) {
        return {"Could not finish writing and close the report file."};
    }
    return {};
}

} // namespace telemetry
