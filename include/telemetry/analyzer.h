#ifndef TELEMETRY_ANALYZER_H
#define TELEMETRY_ANALYZER_H

#include "telemetry/types.h"

#include <vector>

namespace telemetry {

// Analyze validated samples and threshold. Exceedances follow input order.
AnalysisResult analyzeTelemetry(
    const std::vector<TelemetrySample>& samples, double thresholdKmh);

void sortVehicleStatistics(std::vector<VehicleStatistics>& vehicles, SortMode mode);

} // namespace telemetry

#endif
