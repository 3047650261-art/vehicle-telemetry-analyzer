#ifndef TELEMETRY_VALIDATION_HELPERS_H
#define TELEMETRY_VALIDATION_HELPERS_H

#include <optional>
#include <string_view>

namespace telemetry::detail {

bool isValidUtcTimestamp(std::string_view text);
std::optional<double> parseStrictDecimal(std::string_view text);

} // namespace telemetry::detail

#endif
