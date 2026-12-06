#include "telemetry/types.h"

#include <utility>

namespace telemetry {

FatalError::FatalError(FatalErrorCategory category, std::string message)
    : category(category), message(std::move(message))
{
}

} // namespace telemetry
