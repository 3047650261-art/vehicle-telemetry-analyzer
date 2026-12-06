# V1.0 Architecture

## Processing flow

The planned C++17 pipeline is **CLI → Loader → Analyzer → Sort → Report**. The entry point in `main` coordinates the flow, output, exit codes, and the outermost standard-exception boundary. Help and version exit after CLI parsing. Fatal errors interrupt normal processing. See the [requirements](requirements.md#exit-codes-and-streams) for exit behavior.

## Target layout

```text
include/telemetry/
  types.h
  csv_parser.h
  validator.h
  loader.h
  analyzer.h
  cli.h
  report.h
src/
  main.cpp
  csv_parser.cpp
  validator.cpp
  loader.cpp
  analyzer.cpp
  cli.cpp
  report.cpp
tests/
  CMakeLists.txt
  [module test sources]
  fixtures/
data/
  sample_telemetry.csv
docs/
AGENTS.md
```

This is the target layout for later milestones. At the start of M2, move the root `main.cpp` to `src/main.cpp` and update CMake. M1 adds no placeholder sources or tests.

## CMake targets

- `telemetry_core` is an internal static library.
- `vehicle_telemetry_analyzer` is the executable and links to `telemetry_core`.
- Standalone test executables link to `telemetry_core` and are registered with CTest. Control test builds with `BUILD_TESTING`.

Retain C++17 and the Linux and Windows compiler warning settings. Use lightweight project-owned tests without a third-party framework. See the [test strategy](testing.md).

## Shared types

Use namespace `telemetry` for public types and functions. The following sketch specifies the interface design.

```cpp
struct GpsPosition {
    double latitude;
    double longitude;
};

struct TelemetrySample {
    std::string timestampUtc;
    std::string vehicleId;
    double speedKmh;
    std::optional<GpsPosition> position;
    std::size_t sourceLine;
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

struct LoadResult {
    std::vector<TelemetrySample> samples;
    DataQualitySummary quality;
    std::vector<RecordDiagnostic> diagnostics;
    std::optional<FatalError> fatalError;
};

struct AnalysisResult {
    std::vector<VehicleStatistics> vehicles;
    std::vector<SpeedExceedance> exceedances;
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
```

`TelemetrySample` holds only validated data, and `sourceLine` identifies its original physical line. Store both `VehicleStatistics` fractions in [0, 1]. `SpeedExceedance` owns a sample by value to avoid dangling references. Set `relatedLine` to the earlier accepted record's line for duplicates and conflicts. `FatalError` carries a clear category and description.

## Module interfaces

Result types may be refined during their implementation milestones while preserving the interface semantics below.

### CSV parser

```cpp
CsvParseResult parseCsvLine(const std::string& line);
```

Return parsed fields or a CSV syntax error. Field count and telemetry constraints belong to validation. Parse a single physical line with the following finite-state machine.

| State | Meaning | Comma | Double quote | Other character | End of line |
| --- | --- | --- | --- | --- | --- |
| `FieldStart` | No character has been read for the current field. | Emit an empty field and remain at `FieldStart`. | Enter `Quoted`. | Append it and enter `Unquoted`. | Emit an empty field and finish. |
| `Unquoted` | Collecting unquoted content. | Emit the field and enter `FieldStart`. | Reject the line. | Append it and remain in `Unquoted`. | Emit the field and finish. |
| `Quoted` | Collecting content inside quotes. | Append the comma and remain in `Quoted`. | Enter `AfterQuote`. | Append it and remain in `Quoted`. | Reject the unclosed quote. |
| `AfterQuote` | A quote may close the field or begin an escaped quote. | Emit the field and enter `FieldStart`. | Append one literal double quote and return to `Quoted`. | Reject the line. | Emit the field and finish. |

The loader skips empty physical lines before calling the parser. See the [CSV syntax](csv-format.md#encoding-and-csv-syntax).

### Validator

```cpp
ValidationResult validateSample(const std::vector<std::string>& fields, std::size_t sourceLine);
```

Return a valid sample or the first telemetry validation diagnostic. Keep date and numeric validation helpers independently testable. Apply the field count and field checks defined in the [CSV format](csv-format.md#errors-and-accounting).

### Loader

```cpp
LoadResult loadTelemetry(std::istream& input);
LoadResult loadTelemetryFile(const std::filesystem::path& path);
```

Open and read the file, check the header, handle blank lines, call the parser and validator, deduplicate records, and collect diagnostics and quality counts. The file entry point and in-memory streams share the core loading logic.

### Analyzer and sorting

```cpp
AnalysisResult analyzeTelemetry(const std::vector<TelemetrySample>& samples, double thresholdKmh);
void sortVehicleStatistics(std::vector<VehicleStatistics>& vehicles, SortMode mode);
```

Analyze validated samples and a validated threshold. Preserve input samples and keep file access and report output outside the analyzer. Implement sorting in the analyzer using `std::sort` with multi-key comparators.

### CLI

```cpp
CliParseResult parseCommandLine(int argc, char* argv[]);
```

Distinguish `Analyze`, `Help`, `Version`, and `Error` results.

### Report

```cpp
std::string generateReport(
    const AnalysisConfig& config,
    const LoadResult& loadResult,
    const AnalysisResult& analysisResult);
FileWriteResult writeReportFile(const std::filesystem::path& path, const std::string& report);
```

Separate text generation from output. Use a period as the decimal separator and the precision specified in the [report requirements](requirements.md#report).

## Deduplication

Use `std::unordered_map<std::string, std::unordered_map<std::string, std::size_t>>`. The outer key is the vehicle ID and the inner key is the timestamp. The value is the index of the accepted sample in the valid sample vector.

Validate before looking up the key and append only accepted samples. Preserve vector order and keep every accepted sample so the stored indexes remain valid. Long-lived indexes must avoid pointers or iterators that vector growth can invalidate.

## Grouped statistics

Use `std::unordered_map` keyed by vehicle ID to maintain a `VehicleAccumulator` containing `sampleCount`, `speedSum`, `minSpeedKmh`, `maxSpeedKmh`, `exceedanceCount`, and `gpsSampleCount`. Initialize both extrema from the first valid sample for each vehicle.

Use one pass through the valid samples to group, accumulate, and collect exceedances. Compute the mean and fractions when converting the accumulators to `VehicleStatistics`. Avoid storing an additional full set of samples for each vehicle.

## Sorting rules

Apply the four [sort orders](requirements.md#sorting) to unformatted internal values. Comparators must satisfy strict weak ordering. Avoid tolerance-based comparisons that can break transitivity. Use vehicle ID as the final tie-breaker for deterministic ordering. Cross-platform results must agree semantically with reasonable floating-point precision. Bitwise agreement on every extreme floating-point input is outside the guarantee.

## Output overwrite protection

Create report files exclusively. Prefer a standard library mode available in the C++17 environment, such as `fopen` with an `x` mode. Encapsulate any required Windows compatibility code inside the file output function.

A separate existence check followed by ordinary overwrite-capable opening cannot enforce the protection. Use RAII and check open, write, and close results. Preserve every existing destination. V1.0 provides no transactional write guarantee. A failed write may leave an incomplete newly created report file. Report the failure explicitly.

## Error handling and dependencies

Use explicit result types for foreseeable business errors. The outer exception boundary in `main` converts standard exceptions into the applicable failure exit code. Generate a normal report only in the absence of a `fatalError`.

- `main` depends on CLI, Loader, Analyzer, and Report.
- Loader depends on CSV Parser and Validator.
- Modules exchange data through shared types and keep dependencies acyclic.
- Analyzer stays independent of loader internals. CSV Parser stays independent of CLI.
- Report formats computed statistics without recomputing them.

## Complexity

Let N be the input record count, B the input size in bytes, V the valid vehicle count, and R the report length. The average time target is `O(B + N + V log V + R)`, which simplifies to `O(N + V log V)` for ordinary bounded record lengths. Average constant-time hash lookups provide no strict worst-case guarantee.

The space target is `O(N + V + R)` for bounded record and diagnostic lengths. Actual string lengths and the buffer for one physical line also affect memory use. V1.0 reads line by line while retaining valid samples, diagnostics, and analysis results in memory.
