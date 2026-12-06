#include "telemetry/validator.h"

#include "validation_helpers.h"

#include <cmath>
#include <cstddef>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <optional>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

namespace {

using Fields = std::vector<std::string>;
using telemetry::GpsPosition;
using telemetry::RecordDiagnostic;
using telemetry::RecordIssue;
using telemetry::TelemetrySample;
using telemetry::validateSample;

bool sameNumber(double actual, double expected)
{
    return actual == expected && std::signbit(actual) == std::signbit(expected);
}

} // namespace

int main()
{
    std::size_t cases = 0;
    std::size_t failures = 0;
    const auto check = [&](bool condition, const std::string& name, const char* expectation) {
        ++cases;
        if (!condition) {
            std::cerr << name << ": " << expectation << '\n';
            ++failures;
        }
    };

    const auto expectSample = [&](const std::string& name, const Fields& fields,
                                  double speed, std::optional<GpsPosition> position) {
        const std::size_t line = 100 + cases;
        const auto result = validateSample(fields, line);
        const auto* sample = std::get_if<TelemetrySample>(&result);
        const bool matchesPosition =
            sample && sample->position.has_value() == position.has_value() &&
            (!position || (sameNumber(sample->position->latitude, position->latitude) &&
                           sameNumber(sample->position->longitude, position->longitude)));
        check(sample && sample->timestampUtc == fields[0] && sample->vehicleId == fields[1] &&
                  sameNumber(sample->speedKmh, speed) && matchesPosition && sample->sourceLine == line,
              name, "expected the complete sample with unchanged text, numeric values, GPS, and source line");
    };

    const auto expectError = [&](const std::string& name, const Fields& fields, RecordIssue issue) {
        const std::size_t line = 100 + cases;
        const auto result = validateSample(fields, line);
        const auto* diagnostic = std::get_if<RecordDiagnostic>(&result);
        check(diagnostic && diagnostic->issue == issue && diagnostic->sourceLine == line &&
                  !diagnostic->relatedLine && !diagnostic->message.empty(),
              name, "expected the specified issue, source line, message, and no related line");
    };

    // All records and field values below are synthetic test data.
    const Fields baseline{"2026-12-06T08:00:00Z", "00Va_1-z", "60", "", ""};
    expectSample("ordinary record with missing GPS", baseline, 60.0, std::nullopt);

    const char* validTimestamps[] = {
        "0001-01-01T00:00:00Z",
        "9999-12-31T23:59:59Z",
        "2000-02-29T09:00:00Z",
        "2024-02-29T09:00:00Z",
        "1900-02-28T09:00:00Z",
        "2026-04-30T09:00:00Z",
        "2026-07-31T09:00:00Z",
    };
    const char* invalidTimestamps[] = {
        "", "0000-01-01T00:00:00Z", "1900-02-29T09:00:00Z", "2100-02-29T09:00:00Z",
        "2023-02-29T09:00:00Z", "2024-02-30T09:00:00Z", "2026-04-31T09:00:00Z",
        "2026-01-32T09:00:00Z", "2026-00-01T09:00:00Z", "2026-13-01T09:00:00Z",
        "2026-06-00T09:00:00Z", "2026-06-01T24:00:00Z", "2026-06-01T00:60:00Z",
        "2026-06-01T00:00:60Z", "2026-06-01t09:00:00Z", "2026-06-01T09:00:00z",
        "2026-06-01T09:00:00.1Z", "2026-06-01T09:00:00+00:00", "2026/06-01T09:00:00Z",
        "2026-06-01T09-00:00Z", "2026-6-01T09:00:00Z", "2X26-06-01T09:00:00Z",
        "2026-06-01T0X:00:00Z", "2026-06-01T09:00:00Z ", "2026-06-01 09:00:00Z",
    };
    for (const char* timestamp : validTimestamps) {
        auto fields = baseline;
        fields[0] = timestamp;
        expectSample("valid timestamp [" + fields[0] + "]", fields, 60.0, std::nullopt);
    }
    for (const char* timestamp : invalidTimestamps) {
        auto fields = baseline;
        fields[0] = timestamp;
        expectError("invalid timestamp [" + fields[0] + "]", fields, RecordIssue::InvalidTimestamp);
    }

    const std::string validIds[] = {"Z", std::string(32, 'a'), "00Va_1-z"};
    const std::string invalidIds[] = {"", std::string(33, 'a'), " V1", "V1 ", "bad id",
                                      "V.1", "V\xC3\xA9"};
    for (const auto& id : validIds) {
        auto fields = baseline;
        fields[1] = id;
        expectSample("valid vehicle ID [" + id + "]", fields, 60.0, std::nullopt);
    }
    for (const auto& id : invalidIds) {
        auto fields = baseline;
        fields[1] = id;
        expectError("invalid vehicle ID [" + id + "]", fields, RecordIssue::InvalidVehicleId);
    }

    const std::string overflow(400, '9');
    const std::string underflow = "0." + std::string(400, '0') + "1";
    const std::string longZero = std::string(450, '0') + "." + std::string(450, '0');
    const std::string tinyNormal = "0." + std::string(299, '0') + "1";
    struct SpeedCase {
        const char* name;
        std::string text;
        double expected;
    };
    const SpeedCase validSpeeds[] = {
        {"zero", "0", 0.0}, {"maximum", "400", 400.0}, {"ordinary integer", "83", 83.0},
        {"ordinary decimal", "78.125", 78.125}, {"equivalent decimal spelling", "060.000", 60.0},
        {"negative zero", "-0.0", -0.0}, {"long exact zero", longZero, 0.0},
        {"tiny normal decimal", tinyNormal, 1e-300},
    };
    for (const auto& test : validSpeeds) {
        auto fields = baseline;
        fields[2] = test.text;
        expectSample(test.name, fields, test.expected, std::nullopt);
    }
    // GCC and MSVC on the target platforms use IEEE 754 binary64 for double.
    if (std::numeric_limits<double>::is_iec559 && std::numeric_limits<double>::digits == 53 &&
        std::numeric_limits<double>::min_exponent == -1021) {
        auto fields = baseline;
        fields[2] = "0." + std::string(319, '0') + "1";
        expectSample("representable subnormal decimal", fields,
                     2024.0 * std::numeric_limits<double>::denorm_min(), std::nullopt);
    }

    const std::string invalidSpeeds[] = {
        "-0.001", "400.001", "", "text", "1x", "+1", "1e2", "0E0", ".5", "5.",
        " 5", "5 ", "NaN", "Inf", "1,000", "1,5", "1_000", "-", "--1", "1.2.3",
        "\xD9\xA1",
    };
    for (const auto& speed : invalidSpeeds) {
        auto fields = baseline;
        fields[2] = speed;
        expectError("invalid speed [" + speed + "]", fields, RecordIssue::InvalidSpeed);
    }
    auto fields = baseline;
    fields[2] = overflow;
    expectError("speed conversion overflow", fields, RecordIssue::InvalidSpeed);
    fields[2] = underflow;
    expectError("speed conversion underflows to zero", fields, RecordIssue::InvalidSpeed);
    fields[2] = "-" + underflow;
    expectError("negative speed conversion underflows to zero", fields, RecordIssue::InvalidSpeed);

    struct GpsCase {
        const char* name;
        const char* latitude;
        const char* longitude;
        GpsPosition expected;
    };
    const GpsCase validGps[] = {
        {"ordinary GPS", "39.9", "116.4", {39.9, 116.4}},
        {"GPS origin", "0", "0", {0.0, 0.0}},
        {"positive GPS bounds", "90", "180", {90.0, 180.0}},
        {"negative GPS bounds", "-90", "-180", {-90.0, -180.0}},
    };
    for (const auto& test : validGps) {
        auto record = baseline;
        record[3] = test.latitude;
        record[4] = test.longitude;
        expectSample(test.name, record, 60.0, test.expected);
    }

    struct InvalidGpsCase {
        const char* name;
        std::string latitude;
        std::string longitude;
    };
    const InvalidGpsCase invalidGps[] = {
        {"latitude above maximum", "90.001", "1"},
        {"latitude below minimum", "-90.001", "1"},
        {"longitude above maximum", "1", "180.001"},
        {"longitude below minimum", "1", "-180.001"},
        {"latitude missing", "", "1"},
        {"longitude missing", "1", ""},
        {"invalid latitude syntax", "+1", "1"},
        {"invalid longitude syntax", "1", "1e1"},
        {"whitespace is not missing GPS", " ", " "},
        {"latitude overflow", overflow, "1"},
        {"longitude overflow", "1", overflow},
        {"latitude underflow", underflow, "1"},
        {"longitude underflow", "1", underflow},
    };
    for (const auto& test : invalidGps) {
        auto record = baseline;
        record[3] = test.latitude;
        record[4] = test.longitude;
        expectError(test.name, record, RecordIssue::InvalidGpsPosition);
    }

    expectError("too few fields before timestamp", {"bad", "bad id", "-1", "91"},
                RecordIssue::InvalidFieldCount);
    expectError("too many fields", {"bad", "bad id", "-1", "91", "181", "extra"},
                RecordIssue::InvalidFieldCount);
    expectError("timestamp precedes ID, speed and GPS", {"bad", "bad id", "-1", "91", "181"},
                RecordIssue::InvalidTimestamp);
    expectError("ID precedes speed and GPS", {baseline[0], "bad id", "-1", "91", "181"},
                RecordIssue::InvalidVehicleId);
    expectError("speed precedes GPS", {baseline[0], baseline[1], "-1", "91", "181"},
                RecordIssue::InvalidSpeed);
    expectError("GPS follows valid timestamp, ID and speed",
                {baseline[0], baseline[1], baseline[2], "91", "181"}, RecordIssue::InvalidGpsPosition);

    check(telemetry::detail::isValidUtcTimestamp(
              std::string_view{"[2024-02-29T12:00:00Z]"}.substr(1, 20)),
          "timestamp helper with a bounded view", "expected the timestamp inside the view to be valid");
    const auto decimal = telemetry::detail::parseStrictDecimal(std::string_view{"[12.5]"}.substr(1, 4));
    check(decimal && *decimal == 12.5, "decimal helper with a bounded view",
          "expected conversion to stop at the end of the view");
    const auto negativeZero = telemetry::detail::parseStrictDecimal("-" + longZero);
    check(negativeZero && sameNumber(*negativeZero, -0.0), "decimal helper with long signed zero",
          "expected an exact negative zero");

    std::cout << "Validator cases executed: " << cases << '\n';
    return failures == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
