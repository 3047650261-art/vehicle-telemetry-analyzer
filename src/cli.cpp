#include "telemetry/cli.h"

#include "sort_mode_names.h"
#include "validation_helpers.h"

#include <algorithm>
#include <string_view>
#include <unordered_set>

namespace telemetry {

CliParseResult parseCommandLine(int argc, char* argv[])
{
    AnalysisConfig config;
    std::unordered_set<std::string_view> seen;

    for (int i = 1; i < argc; ++i) {
        const std::string_view option = argv[i];
        if (option == "--help" || option == "--version") {
            if (argc != 2) {
                return CliError{std::string(option) + " must be used alone."};
            }
            if (option == "--help") {
                return HelpCommand{};
            }
            return VersionCommand{};
        }
        if (option != "--input" && option != "--threshold" && option != "--sort" && option != "--output") {
            return CliError{"Unknown argument: " + std::string(option)};
        }
        if (!seen.insert(option).second) {
            return CliError{"Repeated option: " + std::string(option)};
        }
        if (i + 1 == argc) {
            return CliError{"Missing value for " + std::string(option) + "."};
        }

        const std::string_view value = argv[++i];
        if (value.empty() || value.substr(0, 2) == "--") {
            return CliError{"Missing value for " + std::string(option) + "."};
        }

        if (option == "--input") {
            config.inputPath = value;
        } else if (option == "--output") {
            config.outputPath.emplace(value);
        } else if (option == "--threshold") {
            const auto threshold = detail::parseStrictDecimal(value);
            if (!threshold || *threshold < 0.0 || *threshold > 400.0) {
                return CliError{"--threshold must be a decimal in [0, 400]."};
            }
            config.thresholdKmh = *threshold;
        } else {
            const auto mode = std::find_if(detail::sortModeNames.begin(), detail::sortModeNames.end(),
                                           [value](const auto& entry) { return entry.first == value; });
            if (mode == detail::sortModeNames.end()) {
                return CliError{"Unknown sort mode: " + std::string(value)};
            }
            config.sortMode = mode->second;
        }
    }

    if (config.inputPath.empty()) {
        return CliError{"--input is required for analysis."};
    }
    return config;
}

} // namespace telemetry
