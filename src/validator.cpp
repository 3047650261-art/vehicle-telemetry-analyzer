#include "telemetry/validator.h"

#include "validation_helpers.h"

#include <algorithm>
#include <charconv>
#include <cmath>
#include <optional>
#include <string_view>
#include <system_error>

namespace telemetry {
namespace {

bool isAsciiDigit(char character)
{
    return character >= '0' && character <= '9';
}

int readDigits(std::string_view text)
{
    int value = 0;
    for (const char character : text) {
        if (!isAsciiDigit(character)) {
            return -1;
        }
        value = value * 10 + (character - '0');
    }
    return value;
}

bool isValidVehicleId(std::string_view text)
{
    return !text.empty() && text.size() <= 32 &&
           std::all_of(text.begin(), text.end(), [](char character) {
               return (character >= 'A' && character <= 'Z') ||
                      (character >= 'a' && character <= 'z') ||
                      isAsciiDigit(character) || character == '_' || character == '-';
           });
}

} // namespace

namespace detail {

bool isValidUtcTimestamp(std::string_view text)
{
    if (text.size() != 20 || text[4] != '-' || text[7] != '-' || text[10] != 'T' ||
        text[13] != ':' || text[16] != ':' || text[19] != 'Z') {
        return false;
    }

    const int year = readDigits(text.substr(0, 4));
    const int month = readDigits(text.substr(5, 2));
    const int day = readDigits(text.substr(8, 2));
    const int hour = readDigits(text.substr(11, 2));
    const int minute = readDigits(text.substr(14, 2));
    const int second = readDigits(text.substr(17, 2));

    if (year < 1 || month < 1 || month > 12 || day < 1 ||
        hour < 0 || hour > 23 || minute < 0 || minute > 59 ||
        second < 0 || second > 59) {
        return false;
    }

    constexpr int daysPerMonth[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    const bool leapYear = year % 4 == 0 && (year % 100 != 0 || year % 400 == 0);
    const int daysInMonth = daysPerMonth[month - 1] + (month == 2 && leapYear ? 1 : 0);
    return day <= daysInMonth;
}

std::optional<double> parseStrictDecimal(std::string_view text)
{
    const bool negative = !text.empty() && text.front() == '-';
    std::size_t offset = negative ? 1 : 0;
    bool hasNonzeroDigit = false;

    const auto consumeDigits = [&] {
        const std::size_t first = offset;
        while (offset < text.size() && isAsciiDigit(text[offset])) {
            if (text[offset] != '0') {
                hasNonzeroDigit = true;
            }
            ++offset;
        }
        return offset != first;
    };

    if (!consumeDigits()) {
        return std::nullopt;
    }
    if (offset < text.size() && text[offset] == '.') {
        ++offset;
        if (!consumeDigits()) {
            return std::nullopt;
        }
    }
    if (offset != text.size()) {
        return std::nullopt;
    }

    // An all-zero mantissa is exact regardless of the length of the input.
    if (!hasNonzeroDigit) {
        return negative ? -0.0 : 0.0;
    }

    double value = 0.0;
    const char* end = text.data() + text.size();
    const auto conversion = std::from_chars(text.data(), end, value, std::chars_format::fixed);
    if (conversion.ec != std::errc{} || conversion.ptr != end ||
        !std::isfinite(value) || value == 0.0) {
        return std::nullopt;
    }
    return value;
}

} // namespace detail

ValidationResult validateSample(const std::vector<std::string>& fields, std::size_t sourceLine)
{
    const auto diagnostic = [sourceLine](RecordIssue issue, const char* message) {
        return RecordDiagnostic{sourceLine, issue, message, std::nullopt};
    };

    if (fields.size() != 5) {
        return diagnostic(RecordIssue::InvalidFieldCount, "Expected exactly five telemetry fields.");
    }
    if (!detail::isValidUtcTimestamp(fields[0])) {
        return diagnostic(RecordIssue::InvalidTimestamp,
                          "timestamp_utc must be a valid UTC timestamp in YYYY-MM-DDTHH:MM:SSZ form.");
    }
    if (!isValidVehicleId(fields[1])) {
        return diagnostic(RecordIssue::InvalidVehicleId,
                          "vehicle_id must contain 1 to 32 ASCII letters, digits, underscores, or hyphens.");
    }

    const auto speed = detail::parseStrictDecimal(fields[2]);
    if (!speed || *speed < 0.0 || *speed > 400.0) {
        return diagnostic(RecordIssue::InvalidSpeed, "speed_kmh must be a decimal in [0, 400].");
    }

    const auto& latitudeText = fields[3];
    const auto& longitudeText = fields[4];
    if (latitudeText.empty() != longitudeText.empty()) {
        return diagnostic(RecordIssue::InvalidGpsPosition, "latitude and longitude must both be present or both empty.");
    }

    std::optional<GpsPosition> position;
    if (!latitudeText.empty()) {
        const auto latitude = detail::parseStrictDecimal(latitudeText);
        if (!latitude || *latitude < -90.0 || *latitude > 90.0) {
            return diagnostic(RecordIssue::InvalidGpsPosition, "latitude must be a decimal in [-90, 90].");
        }
        const auto longitude = detail::parseStrictDecimal(longitudeText);
        if (!longitude || *longitude < -180.0 || *longitude > 180.0) {
            return diagnostic(RecordIssue::InvalidGpsPosition, "longitude must be a decimal in [-180, 180].");
        }
        position = GpsPosition{*latitude, *longitude};
    }

    return TelemetrySample{fields[0], fields[1], *speed, position, sourceLine};
}

} // namespace telemetry
