# Simulated Telemetry CSV Format

This input contract supports [V1.0 requirements](requirements.md#functional-requirements). Expected outcomes are specified in the [test strategy](testing.md).

## Header

The required first line is a header with exactly these five fields in this order.

```csv
timestamp_utc,vehicle_id,speed_kmh,latitude,longitude
```

Parse the header using the same CSV syntax as a data line. The resulting field names must match exactly, including case.

## Timestamp

`timestamp_utc` is required. Use the restricted RFC 3339-style UTC form `YYYY-MM-DDTHH:MM:SSZ`.

- Years range from 0001 to 9999. Validate Gregorian dates strictly, including leap years.
- Hours range from 00 to 23. Minutes and seconds range from 00 to 59.
- Use uppercase `T` and `Z`. Fractional seconds, time zone offsets, and leap seconds are unsupported.
- Records may appear in any timestamp order. Store the validated fixed-format string.

## Vehicle ID

`vehicle_id` is required and must contain 1 to 32 ASCII letters, digits, underscores, or hyphens. IDs are case-sensitive. Preserve the original spelling and leading zeros without trimming.

## Speed

`speed_kmh` is required and uses km/h. Store it as `double` in the inclusive range [0, 400]. The upper bound is a validation limit for this project's simulated data.

## GPS

`latitude` and `longitude` are an optional pair of WGS 84 coordinates in decimal degrees. Latitude must lie in the inclusive range [-90, 90] and longitude in [-180, 180]. Both fields must be empty or both must contain valid coordinates. Reject a record with only one coordinate. `0,0` is a valid position. Store the pair as `std::optional<GpsPosition>`.

## Decimal format

Use the following strict decimal syntax for all numeric fields and the CLI threshold.

```text
-?[0-9]+(\.[0-9]+)?
```

Use a period as the decimal separator. Reject a leading plus sign, scientific notation, digit group separators, `NaN`, `Inf`, extra characters, surrounding spaces, `.5`, and `5.`. Require complete conversion and reject overflow, non-finite results, and nonzero values that underflow to zero. Apply each field's range after conversion.

## Encoding and CSV syntax

- Use UTF-8. Remove an optional UTF-8 BOM at the start of the file.
- Accept LF, CRLF, and a final line without a line ending.
- Skip only empty physical lines after removing their line endings. A line containing only spaces is an invalid record.
- Comments, extra fields, and automatic field trimming are unsupported. Keep both empty field positions when GPS is absent.
- Accept unquoted fields, empty fields, and fields enclosed in double quotes. Inside a quoted field, a comma is literal and two consecutive double quotes represent one literal double quote.
- Reject an unclosed quote, a quote inside an unquoted field, and any illegal character after a closing quote.
- Parse each physical line independently. Quoted fields cannot span lines. An unclosed quote is an error on the current line, and parsing starts independently on the next line.

These rules define a project-specific CSV subset with no claim of full RFC 4180 compliance. CSV syntax determines whether a line can be split into fields. Telemetry validation determines whether those fields constitute a valid sample.

## Duplicates and conflicts

The joint key is the case-sensitive vehicle ID and validated timestamp. Apply **First Valid Record Wins** after validation.

- A repeated key with identical parsed business field values is a duplicate. For example, `60` and `60.0` compare equal after conversion.
- A repeated key with a different speed or GPS value, including whether GPS is present, is a conflict.
- Skip duplicates and conflicts and record a diagnostic with the accepted line number.
- Invalid records never occupy a key. The original physical line number is excluded from business value comparisons.

## Errors and accounting

Fatal errors include file open failure, file read failure, an empty file, an invalid or missing header, and no valid records.

Apply checks in this order. Record only the first record-level error for each invalid record.

1. CSV syntax
2. Field count
3. Timestamp
4. Vehicle ID
5. Speed
6. GPS
7. Duplicate or conflict check for otherwise valid records

Physical line numbers start at 1 and include the header and blank lines. The total record count excludes the header and blank lines. After a complete read:

```text
totalRecords = validRecords + invalidRecords + duplicateRecords + conflictingRecords
```

Preserve input order for valid samples and record diagnostics.
