#ifndef TELEMETRY_CLI_H
#define TELEMETRY_CLI_H

#include "telemetry/types.h"

#include <string>
#include <variant>

namespace telemetry {

struct HelpCommand {};
struct VersionCommand {};

struct CliError {
    std::string message;
};

using CliParseResult = std::variant<AnalysisConfig, HelpCommand, VersionCommand, CliError>;

CliParseResult parseCommandLine(int argc, char* argv[]);

} // namespace telemetry

#endif
