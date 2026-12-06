#ifndef TELEMETRY_TYPES_H
#define TELEMETRY_TYPES_H

#include <cstddef>
#include <filesystem>
#include <optional>
#include <string>
#include <vector>

namespace telemetry {

struct GpsPosition {
    double latitude = 0.0;
    double longitude = 0.0;
};

struct TelemetrySample {
    std::string timestampUtc;
    std::string vehicleId;
    double speedKmh = 0.0;
    std::optional<GpsPosition> position;
    std::size_t sourceLine = 0;
};

struct VehicleStatistics {
    std::string vehicleId;
    std::size_t sampleCount;
    double minSpeedKmh;
    double maxSpeedKmh;
    double avgSpeedKmh;
    std::size_t exceedanceCount;
    double exceedanceRate;
    std::size_t gpsSampleCount;
    double gpsCoverage;
};

struct SpeedExceedance {
    TelemetrySample sample;
    double excessSpeedKmh;
};

struct AnalysisResult {
    std::vector<VehicleStatistics> vehicles;
    std::vector<SpeedExceedance> exceedances;
};

struct DataQualitySummary {
    std::size_t totalRecords = 0;
    std::size_t validRecords = 0;
    std::size_t invalidRecords = 0;
    std::size_t duplicateRecords = 0;
    std::size_t conflictingRecords = 0;
    std::size_t blankLines = 0;
};

enum class RecordIssue {
    CsvSyntaxError,
    InvalidFieldCount,
    InvalidTimestamp,
    InvalidVehicleId,
    InvalidSpeed,
    InvalidGpsPosition,
    DuplicateRecord,
    ConflictingRecord
};

struct RecordDiagnostic {
    std::size_t sourceLine;
    RecordIssue issue;
    std::string message;
    std::optional<std::size_t> relatedLine;
};

enum class FatalErrorCategory {
    FileOpenFailure,
    FileReadFailure,
    EmptyFile,
    InvalidHeader,
    NoValidRecords
};

struct FatalError {
    FatalError(FatalErrorCategory category, std::string message);

    FatalErrorCategory category;
    std::string message;
};

struct LoadResult {
    std::vector<TelemetrySample> samples;
    DataQualitySummary quality;
    std::vector<RecordDiagnostic> diagnostics;
    std::optional<FatalError> fatalError;
};

enum class SortMode {
    VehicleId,
    AverageSpeed,
    MaxSpeed,
    ExceedanceCount
};

struct AnalysisConfig {
    std::filesystem::path inputPath;
    double thresholdKmh = 120;
    SortMode sortMode = SortMode::VehicleId;
    std::optional<std::filesystem::path> outputPath;
};

} // namespace telemetry

#endif
