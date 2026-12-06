#ifndef TELEMETRY_SORT_MODE_NAMES_H
#define TELEMETRY_SORT_MODE_NAMES_H

#include "telemetry/types.h"

#include <array>
#include <string_view>
#include <utility>

namespace telemetry::detail {

inline constexpr std::array<std::pair<std::string_view, SortMode>, 4> sortModeNames{{
    {"vehicle-id", SortMode::VehicleId},
    {"avg-speed", SortMode::AverageSpeed},
    {"max-speed", SortMode::MaxSpeed},
    {"exceedance-count", SortMode::ExceedanceCount}
}};

} // namespace telemetry::detail

#endif
