#include "telemetry/cli.h"

#include <cstdlib>
#include <initializer_list>
#include <iostream>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace {

using namespace telemetry;

CliParseResult parse(std::initializer_list<std::string> arguments)
{
    std::vector<std::string> storage{"vehicle_telemetry_analyzer"};
    storage.insert(storage.end(), arguments.begin(), arguments.end());
    std::vector<char*> argv;
    for (auto& argument : storage) {
        argv.push_back(argument.data());
    }
    return parseCommandLine(static_cast<int>(argv.size()), argv.data());
}

} // namespace

int main()
{
    int failures = 0;
    int checks = 0;
    const auto check = [&](bool condition, const std::string& message) {
        ++checks;
        if (!condition) {
            std::cerr << message << '\n';
            ++failures;
        }
    };
    const auto rejects = [&](std::initializer_list<std::string> args, const std::string& message) {
        const auto result = parse(args);
        const auto* error = std::get_if<CliError>(&result);
        check(error && !error->message.empty(), message);
    };

    const auto minimal = parse({"--input", "input file.csv"});
    const auto* defaults = std::get_if<AnalysisConfig>(&minimal);
    check(defaults && defaults->inputPath == "input file.csv" && defaults->thresholdKmh == 120.0 &&
              defaults->sortMode == SortMode::VehicleId && !defaults->outputPath,
          "Expected analysis with input path and defaults.");

    const auto configured = parse({"--output", "output file.txt", "--sort", "avg-speed",
                                   "--threshold", "0120.125", "--input", "input file.csv"});
    const auto* config = std::get_if<AnalysisConfig>(&configured);
    check(config && config->inputPath == "input file.csv" && config->thresholdKmh == 120.125 &&
              config->sortMode == SortMode::AverageSpeed && config->outputPath &&
              *config->outputPath == "output file.txt",
          "Expected all options in arbitrary order.");

    const auto barePaths = parse({"--output", "--report.txt", "--input", "--sample.csv"});
    const auto* bareConfig = std::get_if<AnalysisConfig>(&barePaths);
    check(bareConfig && bareConfig->inputPath == "--sample.csv" && bareConfig->outputPath &&
              *bareConfig->outputPath == "--report.txt",
          "Expected paths starting with two hyphens in path value positions.");

    const auto qualifiedPaths = parse({"--input", "./--help", "--output", "./--output"});
    const auto* qualifiedConfig = std::get_if<AnalysisConfig>(&qualifiedPaths);
    check(qualifiedConfig && qualifiedConfig->inputPath == "./--help" && qualifiedConfig->outputPath &&
              *qualifiedConfig->outputPath == "./--output",
          "Expected directory-qualified paths that match option names.");

    const std::pair<const char*, SortMode> modes[] = {
        {"vehicle-id", SortMode::VehicleId}, {"avg-speed", SortMode::AverageSpeed},
        {"max-speed", SortMode::MaxSpeed}, {"exceedance-count", SortMode::ExceedanceCount}
    };
    for (const auto& [name, expected] : modes) {
        const auto result = parse({"--input", "in.csv", "--sort", name});
        const auto* analysis = std::get_if<AnalysisConfig>(&result);
        check(analysis && analysis->sortMode == expected, std::string("Expected sort mode ") + name);
    }

    for (const auto value : {"0", "-0.0", "400", "400.00"}) {
        const auto result = parse({"--input", "in.csv", "--threshold", value});
        const auto* analysis = std::get_if<AnalysisConfig>(&result);
        const double expected = std::string_view(value).front() == '4' ? 400.0 : 0.0;
        check(analysis && analysis->thresholdKmh == expected, std::string("Expected boundary ") + value);
    }

    check(std::holds_alternative<HelpCommand>(parse({"--help"})), "Expected help command.");
    check(std::holds_alternative<VersionCommand>(parse({"--version"})), "Expected version command.");
    rejects({}, "Missing input must be rejected.");
    rejects({"--threshold", "20"}, "An option cannot replace required input.");
    rejects({"in.csv"}, "Positional input must be rejected.");
    rejects({"-i", "in.csv"}, "Short options must be rejected.");
    rejects({"--input=in.csv"}, "Assignment form is unsupported.");
    rejects({"--input", "in.csv", "--unknown"}, "Unknown options must be rejected.");
    rejects({"--input", "", "--help"}, "Empty input must be rejected.");
    rejects({"--input", "in.csv", "--output", ""}, "Empty output must be rejected.");
    rejects({"--input", "--help"}, "A following option cannot serve as the input value.");
    rejects({"--input", "--output", "report.txt"}, "A following analysis option cannot replace an input path.");
    rejects({"--input", "in.csv", "--output", "--version"}, "A following option cannot replace an output path.");

    for (const auto option : {"--input", "--output", "--sort", "--threshold"}) {
        rejects({option}, std::string("Missing value for ") + option);
    }
    rejects({"--input", "in.csv", "--input", "another.csv"}, "Repeated input must be rejected.");
    rejects({"--input", "in.csv", "--output", "r", "--output", "r"}, "Repeated output must be rejected.");
    rejects({"--input", "in.csv", "--sort", "vehicle-id", "--sort", "avg-speed"}, "Repeated sort must be rejected.");
    rejects({"--input", "in.csv", "--threshold", "1", "--threshold", "2"}, "Repeated threshold must be rejected.");
    rejects({"--help", "--version"}, "Special commands cannot be combined.");
    rejects({"--help", "--help"}, "Repeated help must be rejected.");
    rejects({"--version", "--version"}, "Repeated version must be rejected.");
    rejects({"--input", "in.csv", "--help"}, "Help cannot be mixed with analysis.");
    rejects({"--version", "--input", "in.csv"}, "Version cannot be mixed with analysis.");
    rejects({"--input", "in.csv", "--sort", "AVG-SPEED"}, "Sort names are case-sensitive.");
    rejects({"--input", "in.csv", "--sort", "average"}, "Unknown sort names are invalid.");

    for (const auto value : {"", " ", " 12", "12 ", "+12", "--12", "12.2.2", "2e2",
                             "1,2", "1,000", ".5", "5.", "NaN", "Inf", "-Inf", "-0.01",
                             "400.01", "2x", "-"}) {
        rejects({"--input", "in.csv", "--threshold", value}, std::string("Invalid threshold ") + value);
    }
    rejects({"--input", "in.csv", "--threshold", std::string(350, '9')}, "Overflow must be rejected.");
    rejects({"--input", "in.csv", "--threshold", "0." + std::string(350, '0') + "1"},
            "Nonzero underflow must be rejected.");

    std::cout << "CLI checks: " << checks << ", failures: " << failures << '\n';
    return failures == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
