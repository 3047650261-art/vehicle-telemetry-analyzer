#include "telemetry/types.h"

#include <cstdlib>
#include <iostream>

int main()
{
    using namespace telemetry;

    int failures = 0;
    const auto check = [&failures](bool condition, const char* message) {
        if (!condition) {
            std::cerr << message << '\n';
            ++failures;
        }
    };

    const TelemetrySample defaultSample;
    check(defaultSample.timestampUtc.empty() && defaultSample.vehicleId.empty(),
          "A default sample should have no timestamp or vehicle ID.");
    check(defaultSample.speedKmh == 0.0 && defaultSample.sourceLine == 0,
          "A default sample should have zero speed and an unassigned source line.");
    check(!defaultSample.position.has_value(), "A default sample should have no GPS position.");

    const TelemetrySample sample{"2026-12-06T08:00:00Z", "00Ab_1", 0.0, GpsPosition{0.0, 0.0}, 2};
    check(sample.timestampUtc == "2026-12-06T08:00:00Z" && sample.vehicleId == "00Ab_1",
          "A sample should preserve the timestamp and vehicle ID exactly.");
    check(sample.position && sample.position->latitude == 0.0 && sample.position->longitude == 0.0,
          "A GPS position at (0, 0) should remain present with both coordinates intact.");

    const GpsPosition position{39.9, 116.4};
    TelemetrySample sampleWithPosition = sample;
    sampleWithPosition.position = position;
    check(sampleWithPosition.position &&
              sampleWithPosition.position->latitude == position.latitude &&
              sampleWithPosition.position->longitude == position.longitude,
          "A present GPS position should retain both decimal coordinates.");

    LoadResult result;
    check(result.samples.empty() && result.diagnostics.empty(),
          "A default load result should contain no samples or diagnostics.");
    check(!result.fatalError.has_value(), "A default load result should contain no fatal error.");

    const auto& quality = result.quality;
    check(quality.totalRecords == 0 && quality.validRecords == 0 && quality.invalidRecords == 0 &&
              quality.duplicateRecords == 0 && quality.conflictingRecords == 0 &&
              quality.blankLines == 0,
          "All six data quality counters should start at zero.");

    const RecordDiagnostic duplicate{7, RecordIssue::DuplicateRecord, "Duplicate record", 2};
    check(duplicate.sourceLine == 7 && duplicate.issue == RecordIssue::DuplicateRecord &&
              duplicate.message == "Duplicate record" && duplicate.relatedLine == 2,
          "A duplicate diagnostic should retain its issue, message, and accepted line.");
    const RecordDiagnostic invalid{9, RecordIssue::InvalidSpeed, "Invalid speed", {}};
    check(!invalid.relatedLine.has_value(),
          "A diagnostic without a related record should leave the related line absent.");

    result.fatalError.emplace(FatalErrorCategory::FileReadFailure, "Could not read input");
    check(result.fatalError && result.fatalError->category == FatalErrorCategory::FileReadFailure &&
              result.fatalError->message == "Could not read input",
          "A fatal error should retain its category and description.");

    return failures == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
