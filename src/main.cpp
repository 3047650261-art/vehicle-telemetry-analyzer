#include "telemetry/analyzer.h"
#include "telemetry/cli.h"
#include "telemetry/loader.h"
#include "telemetry/report.h"

#include <csignal>
#include <exception>
#include <iostream>
#include <string_view>

namespace {

constexpr std::string_view helpText =
    "Vehicle Telemetry Analyzer\n"
    "Usage: vehicle_telemetry_analyzer --input <path> [--threshold <km/h>] "
    "[--sort <mode>] [--output <path>]\n"
    "       vehicle_telemetry_analyzer --help\n"
    "       vehicle_telemetry_analyzer --version\n\n"
    "--input <path>       Read telemetry from a CSV file.\n"
    "--threshold <km/h>  Accept a decimal from 0 to 400 (default: 120).\n"
    "--sort <mode>       vehicle-id (default), avg-speed, max-speed, or exceedance-count.\n"
    "--output <path>     Create a new report file (default: standard output).\n"
    "If a path equals an option name, add a directory prefix (for example, ./--help).\n";

int printToStdout(std::string_view text)
{
#ifdef SIGPIPE
    // 让断开的管道通过流错误走统一的退出码和诊断。
    std::signal(SIGPIPE, SIG_IGN);
#endif
    std::cout << text << std::flush;
    if (!std::cout) {
        std::cerr << "Error: Could not write to standard output.\n";
        return 1;
    }
    return 0;
}

} // namespace

int main(int argc, char* argv[])
{
    using namespace telemetry;

    try {
        const auto command = parseCommandLine(argc, argv);
        if (const auto* error = std::get_if<CliError>(&command)) {
            std::cerr << "Error: " << error->message << "\nUse --help for usage.\n";
            return 2;
        }
        if (std::holds_alternative<HelpCommand>(command)) {
            return printToStdout(helpText);
        }
        if (std::holds_alternative<VersionCommand>(command)) {
            return printToStdout("Vehicle Telemetry Analyzer 1.0.0\n");
        }

        const auto& config = std::get<AnalysisConfig>(command);
        const auto loaded = loadTelemetryFile(config.inputPath);
        if (loaded.fatalError) {
            std::cerr << "Error: " << config.inputPath.string() << ": " << loaded.fatalError->message << '\n';
            writeRecordDiagnostics(std::cerr, loaded.diagnostics);
            return 1;
        }

        auto analysis = analyzeTelemetry(loaded.samples, config.thresholdKmh);
        sortVehicleStatistics(analysis.vehicles, config.sortMode);
        const auto report = generateReport(config, loaded, analysis);
        if (!config.outputPath) {
            return printToStdout(report);
        }

        const auto written = writeReportFile(*config.outputPath, report);
        if (written.error) {
            std::cerr << "Error: " << config.outputPath->string() << ": " << *written.error << '\n';
            return 1;
        }
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "Error: " << error.what() << '\n';
        return 1;
    }
}
