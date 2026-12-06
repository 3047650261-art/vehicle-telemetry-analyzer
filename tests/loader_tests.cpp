#include "telemetry/loader.h"

#include <cstdlib>
#include <filesystem>
#include <iostream>
#include <optional>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

using namespace telemetry;

const std::string header = "timestamp_utc,vehicle_id,speed_kmh,latitude,longitude";
const std::string time = "2026-12-06T08:00:00Z";
const std::string nextTime = "2026-12-06T08:00:01Z";
const std::string single = time + ",V001,60,,";
constexpr char bom[] = "\xEF\xBB\xBF";

struct ExpectedIssue {
    std::size_t line;
    RecordIssue issue;
    std::optional<std::size_t> relatedLine;
};

struct ExpectedLoad {
    DataQualitySummary quality{};
    std::vector<TelemetrySample> samples{};
    std::vector<ExpectedIssue> issues{};
    std::optional<FatalErrorCategory> fatal{};
};

class InterruptedBuffer : public std::stringbuf {
public:
    explicit InterruptedBuffer(const std::string& bytes) : std::stringbuf(bytes, std::ios::in) {}

protected:
    int_type underflow() override
    {
        throw std::runtime_error("Simulated read failure after the supplied bytes");
    }
};

LoadResult fromBytes(const std::string& bytes, std::ios::iostate exceptions = std::ios::goodbit)
{
    std::istringstream input(bytes);
    input.exceptions(exceptions);
    return loadTelemetry(input);
}

bool sameQuality(const DataQualitySummary& a, const DataQualitySummary& b)
{
    return a.totalRecords == b.totalRecords && a.validRecords == b.validRecords &&
           a.invalidRecords == b.invalidRecords && a.duplicateRecords == b.duplicateRecords &&
           a.conflictingRecords == b.conflictingRecords && a.blankLines == b.blankLines;
}

bool sameSample(const TelemetrySample& a, const TelemetrySample& b)
{
    return a.timestampUtc == b.timestampUtc && a.vehicleId == b.vehicleId &&
           a.speedKmh == b.speedKmh && a.sourceLine == b.sourceLine &&
           a.position.has_value() == b.position.has_value() &&
           (!a.position ||
            (a.position->latitude == b.position->latitude && a.position->longitude == b.position->longitude));
}

class TestRun {
public:
    void verify(const char* name, const LoadResult& result, const ExpectedLoad& expected)
    {
        ++cases;
        const auto& q = result.quality;
        check(sameQuality(q, expected.quality), name, "unexpected quality counters");
        check(q.totalRecords == q.validRecords + q.invalidRecords + q.duplicateRecords + q.conflictingRecords &&
                  q.validRecords == result.samples.size() &&
                  q.invalidRecords + q.duplicateRecords + q.conflictingRecords == result.diagnostics.size(),
              name, "quality accounting invariant failed");
        check(result.fatalError.has_value() == expected.fatal.has_value() &&
                  (!expected.fatal ||
                   (result.fatalError && result.fatalError->category == expected.fatal &&
                    !result.fatalError->message.empty())),
              name, "unexpected fatal status, category, or empty message");

        check(result.samples.size() == expected.samples.size(), name, "unexpected sample count");
        for (std::size_t i = 0; i < result.samples.size() && i < expected.samples.size(); ++i) {
            if (!sameSample(result.samples[i], expected.samples[i])) {
                check(false, name, "sample mismatch at index " + std::to_string(i));
            }
        }

        check(result.diagnostics.size() == expected.issues.size(), name, "unexpected diagnostic count");
        for (std::size_t i = 0; i < result.diagnostics.size() && i < expected.issues.size(); ++i) {
            const auto& actual = result.diagnostics[i];
            const auto& wanted = expected.issues[i];
            if (actual.sourceLine != wanted.line || actual.issue != wanted.issue ||
                actual.relatedLine != wanted.relatedLine || actual.message.empty()) {
                check(false, name, "diagnostic mismatch at index " + std::to_string(i));
            }
        }
    }

    std::size_t cases = 0;
    std::size_t failures = 0;

private:
    void check(bool condition, const char* name, const std::string& message)
    {
        if (!condition) {
            std::cerr << name << ": " << message << '\n';
            ++failures;
        }
    }
};

void testPhysicalLines(TestRun& tests)
{
    const ExpectedLoad one{{1, 1, 0, 0, 0, 0}, {{time, "V001", 60, {}, 2}}};
    tests.verify("LF", fromBytes(header + "\n" + single + "\n"), one);
    tests.verify("CRLF", fromBytes(header + "\r\n" + single + "\r\n"), one);
    tests.verify("initial UTF-8 BOM and CRLF", fromBytes(bom + header + "\r\n" + single + "\r\n"), one);
    tests.verify("final line without LF", fromBytes(header + "\n" + single), one);
    tests.verify("final line when EOF exceptions are enabled",
                 fromBytes(header + "\n" + single, std::ios::eofbit | std::ios::failbit), one);
    tests.verify("EOF exceptions following a terminated line",
                 fromBytes(header + "\n" + single + "\n", std::ios::eofbit | std::ios::failbit), one);
    tests.verify("quoted header via CSV parser",
                 fromBytes("\"timestamp_utc\",vehicle_id,speed_kmh,latitude,\"longitude\"\n" + single), one);

    tests.verify("empty line, spaces, and independent parsing after an open quote",
                 fromBytes(header + "\r\n\r\n   \n\"" + time + "\n" + single + "\n"),
                 {{3, 1, 2, 0, 0, 1}, {{time, "V001", 60, {}, 5}},
                  {{3, RecordIssue::InvalidFieldCount, {}}, {4, RecordIssue::CsvSyntaxError, {}}}});

    tests.verify("CR within a field, CR before CRLF, final bare CR, and noninitial BOM",
                 fromBytes(header + "\n" + time + ",\"V\r001\",60,,\r\n" +
                           single + "\r\r\n" + bom + single + "\n" + single + "\r"),
                 {{4, 0, 4, 0, 0, 0}, {},
                  {{2, RecordIssue::InvalidVehicleId, {}}, {3, RecordIssue::InvalidGpsPosition, {}},
                   {4, RecordIssue::InvalidTimestamp, {}}, {5, RecordIssue::InvalidGpsPosition, {}}},
                  FatalErrorCategory::NoValidRecords});

    const ExpectedLoad invalidHeader{{}, {}, {}, FatalErrorCategory::InvalidHeader};
    tests.verify("wrong header name", fromBytes("TIMESTAMP_utc,vehicle_id,speed_kmh,latitude,longitude\n" + single),
                 invalidHeader);
    tests.verify("extra header field", fromBytes(header + ",extra\n" + single), invalidHeader);
    tests.verify("header fields in wrong order",
                 fromBytes("vehicle_id,timestamp_utc,speed_kmh,latitude,longitude\n" + single), invalidHeader);
    tests.verify("malformed quoted header", fromBytes("\"timestamp_utc\n" + single), invalidHeader);
    tests.verify("missing header", fromBytes(single + "\n"), invalidHeader);
    tests.verify("blank line before header", fromBytes("\n" + header + "\n" + single), invalidHeader);
    tests.verify("empty file", fromBytes(""), {{}, {}, {}, FatalErrorCategory::EmptyFile});
    tests.verify("header without data or newline", fromBytes(header),
                 {{}, {}, {}, FatalErrorCategory::NoValidRecords});
    tests.verify("header with empty data line", fromBytes(header + "\r\n\r\n"),
                 {{0, 0, 0, 0, 0, 1}, {}, {}, FatalErrorCategory::NoValidRecords});
}

void testDeduplication(TestRun& tests)
{
    const std::string bytes = header + "\n" +
        time + ",Car,-1,,\n" +
        time + ",Car,60,1,2\n" +
        time + ",Car,60,1,2\n" +
        time + ",Car,60.0,01.0,2.00\n" +
        time + ",Car,61,1,2\n" +
        time + ",Car,60,1.001,2\n" +
        time + ",Car,60,1,2.001\n" +
        time + ",Car,60,,\n" +
        time + ",car,60,,\n" +
        time + ",Other,75,,\n" +
        nextTime + ",Car,60,,\n" +
        time + ",Car,60,1,2\n" +
        time + ",Car,-1,1,2\n";
    tests.verify("validate first, retain first accepted sample, and compare exact business values", fromBytes(bytes),
                 {{13, 4, 2, 3, 4, 0},
                  {{time, "Car", 60, GpsPosition{1, 2}, 3},
                   {time, "car", 60, {}, 10}, {time, "Other", 75, {}, 11},
                   {nextTime, "Car", 60, {}, 12}},
                  {{2, RecordIssue::InvalidSpeed, {}}, {4, RecordIssue::DuplicateRecord, 3},
                   {5, RecordIssue::DuplicateRecord, 3}, {6, RecordIssue::ConflictingRecord, 3},
                   {7, RecordIssue::ConflictingRecord, 3}, {8, RecordIssue::ConflictingRecord, 3},
                   {9, RecordIssue::ConflictingRecord, 3}, {13, RecordIssue::DuplicateRecord, 3},
                   {14, RecordIssue::InvalidSpeed, {}}}});

    std::string largeInput = header + "\n";
    ExpectedLoad grown;
    constexpr std::size_t uniqueCount = 512;
    for (std::size_t i = 0; i < uniqueCount; ++i) {
        const std::string id = "V" + std::to_string(i);
        largeInput += time + "," + id + ",60,,\n";
        grown.samples.push_back({time, id, 60, {}, i + 2});
    }
    largeInput += time + ",V0,60.0,,\n" + time + ",V0,60,0,0";
    grown.quality = {uniqueCount + 2, uniqueCount, 0, 1, 1, 0};
    grown.issues = {{uniqueCount + 2, RecordIssue::DuplicateRecord, 2},
                    {uniqueCount + 3, RecordIssue::ConflictingRecord, 2}};
    tests.verify("duplicate lookup after vector growth and missing-to-present GPS conflict",
                 fromBytes(largeInput), grown);
}

void testReadFailures(TestRun& tests, const std::filesystem::path& fixture)
{
    tests.verify("file open failure", loadTelemetryFile(fixture / "missing.csv"),
                 {{}, {}, {}, FatalErrorCategory::FileOpenFailure});
#ifdef __linux__
    // On Linux a directory opens as a file descriptor, but reading it fails.
    tests.verify("file entry point read failure", loadTelemetryFile(fixture.parent_path()),
                 {{}, {}, {}, FatalErrorCategory::FileReadFailure});
#endif

    InterruptedBuffer missingHeader("partial header");
    std::istream headerInput(&missingHeader);
    tests.verify("failure during header", loadTelemetry(headerInput),
                 {{}, {}, {}, FatalErrorCategory::FileReadFailure});

    const auto bytes = header + "\n" + single + "\n" + time + ",V002,-1,,\n" +
                       time + ",V003,61,,";
    const ExpectedLoad prefix{{2, 1, 1, 0, 0, 0}, {{time, "V001", 60, {}, 2}},
                              {{3, RecordIssue::InvalidSpeed, {}}}, FatalErrorCategory::FileReadFailure};
    InterruptedBuffer stopped(bytes);
    std::istream input(&stopped);
    tests.verify("read error preserves completed prefix and discards partial record", loadTelemetry(input), prefix);

    InterruptedBuffer throwing(bytes);
    std::istream throwingInput(&throwing);
    throwingInput.exceptions(std::ios::badbit);
    tests.verify("streambuf exception with badbit exceptions enabled", loadTelemetry(throwingInput), prefix);

    std::istringstream failed(header);
    failed.setstate(std::ios::failbit);
    tests.verify("preexisting failbit without EOF", loadTelemetry(failed),
                 {{}, {}, {}, FatalErrorCategory::FileReadFailure});
}

void testMixedFixture(TestRun& tests, const std::filesystem::path& fixture)
{
    const auto result = loadTelemetryFile(fixture);
    tests.verify("official mixed telemetry fixture", result,
                 {{12, 7, 3, 1, 1, 1},
                  {{time, "V002", 100, GpsPosition{39.9, 116.4}, 2},
                   {time, "V001", 0, {}, 3},
                   {nextTime, "V002", 140, {}, 4},
                   {nextTime, "V001", 120, GpsPosition{39.9, 116.4}, 5},
                   {"2026-12-06T08:00:02Z", "V001", 130, GpsPosition{0, 0}, 6},
                   {time, "V003", 60, {}, 10},
                   {"2026-12-06T08:00:02Z", "V002", 400, GpsPosition{90, -180}, 14}},
                  {{7, RecordIssue::DuplicateRecord, 2}, {8, RecordIssue::ConflictingRecord, 2},
                   {9, RecordIssue::InvalidSpeed, {}}, {12, RecordIssue::InvalidGpsPosition, {}},
                   {13, RecordIssue::CsvSyntaxError, {}}}});
    const auto& q = result.quality;
    std::cout << "Mixed fixture: total=" << q.totalRecords << ", valid=" << q.validRecords
              << ", invalid=" << q.invalidRecords << ", duplicate=" << q.duplicateRecords
              << ", conflict=" << q.conflictingRecords << ", blank=" << q.blankLines
              << ", fatal=" << (result.fatalError ? "yes" : "no") << '\n';
    std::cout << "Accepted physical lines:";
    for (const auto& sample : result.samples) {
        std::cout << ' ' << sample.sourceLine;
    }
    std::cout << '\n';
    for (const auto& diagnostic : result.diagnostics) {
        std::cout << "Line " << diagnostic.sourceLine;
        if (diagnostic.relatedLine) {
            std::cout << " (related " << *diagnostic.relatedLine << ')';
        }
        std::cout << ": " << diagnostic.message << '\n';
    }
}

} // namespace

int main(int argc, char* argv[])
{
    if (argc != 2) {
        std::cerr << "Expected the official mixed telemetry fixture path.\n";
        return EXIT_FAILURE;
    }

    const std::filesystem::path fixture(argv[1]);
    TestRun tests;
    testPhysicalLines(tests);
    testDeduplication(tests);
    testReadFailures(tests, fixture);
    testMixedFixture(tests, fixture);
    std::cout << "Loader cases executed: " << tests.cases << '\n';
    return tests.failures == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
