#include "telemetry/analyzer.h"

#include <algorithm>
#include <unordered_map>

namespace telemetry {
namespace {

struct VehicleAccumulator {
    explicit VehicleAccumulator(double firstSpeedKmh)
        : minSpeedKmh(firstSpeedKmh), maxSpeedKmh(firstSpeedKmh)
    {
    }

    std::size_t sampleCount = 0;
    double speedSum = 0.0;
    double minSpeedKmh;
    double maxSpeedKmh;
    std::size_t exceedanceCount = 0;
    std::size_t gpsSampleCount = 0;
};

} // namespace

AnalysisResult analyzeTelemetry(
    const std::vector<TelemetrySample>& samples, double thresholdKmh)
{
    AnalysisResult result;
    std::unordered_map<std::string, VehicleAccumulator> accumulators;

    for (const auto& sample : samples) {
        const double speed = sample.speedKmh;
        auto& vehicle = accumulators.try_emplace(sample.vehicleId, speed).first->second;
        ++vehicle.sampleCount;
        vehicle.speedSum += speed;
        vehicle.minSpeedKmh = std::min(vehicle.minSpeedKmh, speed);
        vehicle.maxSpeedKmh = std::max(vehicle.maxSpeedKmh, speed);

        if (sample.position.has_value()) {
            ++vehicle.gpsSampleCount;
        }
        if (speed > thresholdKmh) {
            ++vehicle.exceedanceCount;
            result.exceedances.push_back({sample, speed - thresholdKmh});
        }
    }

    result.vehicles.reserve(accumulators.size());
    for (const auto& [vehicleId, vehicle] : accumulators) {
        const auto count = static_cast<double>(vehicle.sampleCount);
        result.vehicles.push_back({
            vehicleId,
            vehicle.sampleCount,
            vehicle.minSpeedKmh,
            vehicle.maxSpeedKmh,
            vehicle.speedSum / count,
            vehicle.exceedanceCount,
            static_cast<double>(vehicle.exceedanceCount) / count,
            vehicle.gpsSampleCount,
            static_cast<double>(vehicle.gpsSampleCount) / count
        });
    }

    return result;
}

} // namespace telemetry
