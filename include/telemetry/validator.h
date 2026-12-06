#ifndef TELEMETRY_VALIDATOR_H
#define TELEMETRY_VALIDATOR_H

#include "telemetry/types.h"

#include <cstddef>
#include <string>
#include <variant>
#include <vector>

namespace telemetry {

using ValidationResult = std::variant<TelemetrySample, RecordDiagnostic>;

ValidationResult validateSample(
    const std::vector<std::string>& fields, std::size_t sourceLine);

} // namespace telemetry

#endif
