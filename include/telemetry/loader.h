#ifndef TELEMETRY_LOADER_H
#define TELEMETRY_LOADER_H

#include "telemetry/types.h"

#include <filesystem>
#include <iosfwd>

namespace telemetry {

LoadResult loadTelemetry(std::istream& input);
LoadResult loadTelemetryFile(const std::filesystem::path& path);

} // namespace telemetry

#endif
