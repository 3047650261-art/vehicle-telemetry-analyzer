#include "telemetry/loader.h"

#include "telemetry/csv_parser.h"
#include "telemetry/validator.h"

#include <fstream>
#include <istream>
#include <string>
#include <unordered_map>
#include <utility>
#include <variant>
#include <vector>

namespace telemetry {
namespace {

enum class LineRead { Line, End, Failure };

LineRead readPhysicalLine(std::istream& input, std::string& line)
{
    line.clear();
    try {
        std::getline(input, line);
    } catch (const std::ios_base::failure&) {
        // Streams may throw on EOF or failbit. Interpret the state below.
    } catch (...) {
        // A stream buffer can rethrow its original exception when badbit is enabled.
        if (!input.bad()) {
            throw;
        }
    }

    if (input.bad() || (input.fail() && !input.eof())) {
        return LineRead::Failure;
    }
    if (input.fail()) {
        return LineRead::End;
    }

    // EOF after extracting text means there was no LF to pair with a trailing CR.
    if (!input.eof() && !line.empty() && line.back() == '\r') {
        line.pop_back();
    }
    return LineRead::Line;
}

const char* csvErrorMessage(CsvSyntaxError error)
{
    switch (error) {
    case CsvSyntaxError::UnclosedQuote:
        return "Unclosed quoted CSV field.";
    case CsvSyntaxError::QuoteInUnquotedField:
        return "Unexpected quote inside an unquoted CSV field.";
    case CsvSyntaxError::UnexpectedCharacterAfterQuote:
        return "Unexpected character after a closing CSV quote.";
    }
    return "Invalid CSV syntax.";
}

bool samePosition(const std::optional<GpsPosition>& first, const std::optional<GpsPosition>& second)
{
    if (first.has_value() != second.has_value()) {
        return false;
    }
    return !first || (first->latitude == second->latitude && first->longitude == second->longitude);
}

} // namespace

LoadResult loadTelemetry(std::istream& input)
{
    LoadResult result;
    std::string line;
    const auto headerRead = readPhysicalLine(input, line);
    if (headerRead == LineRead::Failure) {
        result.fatalError.emplace(FatalErrorCategory::FileReadFailure, "Could not read the CSV header.");
        return result;
    }
    if (headerRead == LineRead::End) {
        result.fatalError.emplace(FatalErrorCategory::EmptyFile, "The input contains no physical lines.");
        return result;
    }

    constexpr char utf8Bom[] = "\xEF\xBB\xBF";
    if (line.compare(0, 3, utf8Bom) == 0) {
        line.erase(0, 3);
    }
    const std::vector<std::string> expectedHeader{
        "timestamp_utc", "vehicle_id", "speed_kmh", "latitude", "longitude"
    };
    const auto header = parseCsvLine(line);
    const auto* headerFields = std::get_if<std::vector<std::string>>(&header);
    if (!headerFields || *headerFields != expectedHeader) {
        result.fatalError.emplace(FatalErrorCategory::InvalidHeader, "The first physical line is not the required CSV header.");
        return result;
    }

    std::unordered_map<std::string, std::unordered_map<std::string, std::size_t>> accepted;
    auto& quality = result.quality;
    std::size_t sourceLine = 1;
    LineRead readStatus;
    while ((readStatus = readPhysicalLine(input, line)) == LineRead::Line) {
        ++sourceLine;
        if (line.empty()) {
            ++quality.blankLines;
            continue;
        }

        ++quality.totalRecords;
        const auto parsed = parseCsvLine(line);
        if (const auto* error = std::get_if<CsvSyntaxError>(&parsed)) {
            result.diagnostics.push_back(
                {sourceLine, RecordIssue::CsvSyntaxError, csvErrorMessage(*error), std::nullopt});
            ++quality.invalidRecords;
            continue;
        }

        auto validated = validateSample(std::get<std::vector<std::string>>(parsed), sourceLine);
        if (auto* diagnostic = std::get_if<RecordDiagnostic>(&validated)) {
            result.diagnostics.push_back(std::move(*diagnostic));
            ++quality.invalidRecords;
            continue;
        }

        auto& sample = std::get<TelemetrySample>(validated);
        auto& timestamps = accepted[sample.vehicleId];
        const auto insertion = timestamps.try_emplace(sample.timestampUtc, result.samples.size());
        if (insertion.second) {
            result.samples.push_back(std::move(sample));
            ++quality.validRecords;
            continue;
        }

        const auto& earlier = result.samples[insertion.first->second];
        if (sample.speedKmh == earlier.speedKmh && samePosition(sample.position, earlier.position)) {
            result.diagnostics.push_back(
                {sourceLine, RecordIssue::DuplicateRecord, "Duplicate of an earlier accepted record.", earlier.sourceLine});
            ++quality.duplicateRecords;
        } else {
            result.diagnostics.push_back(
                {sourceLine, RecordIssue::ConflictingRecord, "Conflicts with an earlier accepted record.", earlier.sourceLine});
            ++quality.conflictingRecords;
        }
    }

    if (readStatus == LineRead::Failure) {
        result.fatalError.emplace(FatalErrorCategory::FileReadFailure, "Could not finish reading the telemetry input.");
    } else if (result.samples.empty()) {
        result.fatalError.emplace(FatalErrorCategory::NoValidRecords, "The input contains no valid telemetry records.");
    }
    return result;
}

LoadResult loadTelemetryFile(const std::filesystem::path& path)
{
    std::ifstream input(path, std::ios::binary);
    if (!input.is_open()) {
        LoadResult result;
        result.fatalError.emplace(FatalErrorCategory::FileOpenFailure, "Could not open the telemetry input file.");
        return result;
    }
    return loadTelemetry(input);
}

} // namespace telemetry
