#include "telemetry/report.h"

#include <cstdlib>
#include <iostream>
#include <locale>
#include <sstream>
#include <string>

namespace {

class CommaDecimal : public std::numpunct<char> {
protected:
    char do_decimal_point() const override { return ','; }
};

} // namespace

int main()
{
    using namespace telemetry;

    int checks = 0;
    int failures = 0;
    const auto check = [&](bool condition, const char* message) {
        ++checks;
        if (!condition) {
            std::cerr << message << '\n';
            ++failures;
        }
    };

    AnalysisConfig config;
    config.inputPath = "simulated input.csv";
    config.thresholdKmh = 80.25;
    config.sortMode = SortMode::MaxSpeed;

    LoadResult loaded;
    loaded.quality = {4, 2, 1, 1, 0, 1};
    loaded.diagnostics = {
        {5, RecordIssue::DuplicateRecord, "Duplicate simulated record.", 2},
        {6, RecordIssue::InvalidSpeed, "Invalid simulated speed.", std::nullopt}
    };

    AnalysisResult analysis;
    analysis.vehicles = {{"B", 4, 5.25, 99.5, 41.126, 1, 0.25, 3, 0.75}};
    analysis.exceedances = {
        {{"2026-12-06T08:00:02Z", "B", 99.5, GpsPosition{0, -1.2345678}, 3}, 19.25},
        {{"2026-12-06T08:00:01Z", "A", 81.5, std::nullopt, 4}, 1.25}
    };

    const auto originalLocale = std::locale::global(std::locale(std::locale::classic(), new CommaDecimal));
    const auto report = generateReport(config, loaded, analysis);
    std::locale::global(originalLocale);
    const auto configuration = report.find("Analysis Configuration\n");
    const auto quality = report.find("\nData Quality Summary\n");
    const auto vehicles = report.find("\nVehicle Statistics\n");
    const auto exceedances = report.find("\nSpeed Exceedances\n");
    const auto diagnostics = report.find("\nRecord Diagnostics\n");
    check(configuration == 0 && configuration < quality && quality < vehicles &&
              vehicles < exceedances && exceedances < diagnostics && diagnostics != std::string::npos,
          "Expected all sections in order.");
    check(report.find("Input: simulated input.csv\nThreshold: 80.25 km/h\nSort: max-speed\nOutput: stdout\n") !=
              std::string::npos, "Expected configuration in the classic locale.");
    check(report.find("Total records: 4\nValid records: 2\nInvalid records: 1\nDuplicate records: 1\n"
                      "Conflicting records: 0\nBlank lines: 1\n") != std::string::npos,
          "Expected all data quality counters.");
    check(report.find("B\t4\t5.25\t99.50\t41.13\t1\t25.00%\t3\t75.00%\n") != std::string::npos,
          "Expected supplied Analyzer statistics and two decimals.");
    check(report.find("3\tB\t2026-12-06T08:00:02Z\t99.50\t19.25\t0.000000\t-1.234568\n"
                      "4\tA\t2026-12-06T08:00:01Z\t81.50\t1.25\tN/A\tN/A\n") != std::string::npos,
          "Expected physical order, six GPS decimals and N/A.");
    std::ostringstream output;
    writeRecordDiagnostics(output, loaded.diagnostics);
    const std::string expectedDiagnostics =
        "Line 5 (related line 2): Duplicate simulated record.\nLine 6: Invalid simulated speed.\n";
    check(output.str() == expectedDiagnostics && report.find(expectedDiagnostics) != std::string::npos,
          "Expected ordered diagnostics with related physical line.");

    config.outputPath = "simulated report.txt";
    const auto emptyReport = generateReport(config, {}, {});
    check(emptyReport.find("Output: simulated report.txt\n") != std::string::npos &&
              emptyReport.find("\nNone\n\nRecord Diagnostics\nNone\n") != std::string::npos,
          "Expected output path and explicit empty detail sections.");

    std::cout << "Report checks: " << checks << ", failures: " << failures << '\n';
    return failures == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
