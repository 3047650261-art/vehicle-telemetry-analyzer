# V1.0 Test Strategy

## Test architecture

Use unit, integration, and end-to-end tests, with lightweight project-owned C++17 test code and CTest. A failure must produce a nonzero exit status in both Debug and Release. An `assert` alone is insufficient. Develop tests alongside features and run regressions throughout development.

This document defines coverage and expected outcomes. See the [requirements](requirements.md), [CSV format](csv-format.md), and [architecture](architecture.md) for the behavior under test.

## CSV parser

- Plain fields, empty middle fields, and empty trailing fields.
- Quoted fields, commas inside quoted fields, doubled quote escapes, and empty quoted fields.
- Unclosed quotes, quotes in unquoted fields, and illegal characters after closing quotes.

## Validator

- Ordinary dates, leap years including the century rule, and date and time boundaries.
- Invalid dates and hours, fractional seconds, time zone offsets, and leap seconds.
- Allowed vehicle ID characters, leading zeros, lengths 1 and 32, empty IDs, and overlength IDs.
- Speeds of 0 and 400 and nearby out-of-range values.
- Strict decimal syntax, invalid text, `NaN`, `Inf`, overflow, and nonzero values that underflow to zero.
- Coordinate bounds, ordinary GPS positions, `0,0`, both coordinates missing, one coordinate missing, and out-of-range coordinates.
- Wrong field counts and the fixed first-error category when multiple fields are invalid.

## Loader

- All-valid input and mixed valid and invalid records.
- Duplicate records, speed conflicts, GPS conflicts, equivalent numeric spellings, and a valid record following an invalid record with the same key.
- LF, CRLF, an initial UTF-8 BOM, and a final line without a line ending. Construct exact fixture bytes for newline and BOM tests to avoid Git newline conversion.
- Empty lines, spaces-only lines, and quoted fields that attempt to span physical lines.
- Invalid headers, empty files, header-only files, and files with only invalid records.
- Missing files and read failures.
- Original physical line numbers, related line numbers, diagnostic order, and the data quality accounting invariant.

## Analyzer

- One sample for one vehicle, all vehicles stationary, and minimum speed when every speed is positive.
- Interleaved records for multiple vehicles.
- Strictly greater-than threshold comparisons, including equality and thresholds of 0 and 400 km/h.
- GPS present for none, all, or some of a vehicle's samples.
- All four sort modes and their tie-breakers.
- Exceedance details in physical line order.

Use a reasonable floating-point tolerance for calculated statistics. The suggested absolute tolerance is `1e-9`. Compare counts, IDs, error categories, and ordering exactly.

## CLI and report

- Valid analysis commands, help, and version output.
- Missing input, unknown or duplicate options, missing values, invalid thresholds, and invalid sort modes.
- Paths with spaces.
- Paths starting with two hyphens and directory-qualified paths that match recognized option names.
- A missing input file, all-invalid records, and partially invalid input.
- Creation of a new report file, refusal to overwrite an existing report, identical input and output paths, and an unwritable destination.
- Concurrent creation of the same destination, with one complete winning report and one rejected writer.
- Short writes and close failures through a test executable that substitutes the affected file I/O results. Linux CTest also verifies the CLI's exit code and diagnostic when a report pipe loses its reader.
- Exit codes, stdout, and stderr.
- All five report sections, numeric precision, missing GPS, and record ordering.

Overwrite protection tests must compare original file contents before and after the operation.

## Mixed telemetry fixture

Create `tests/fixtures/mixed_telemetry.csv` in M2 from the following simulated data.

```csv
timestamp_utc,vehicle_id,speed_kmh,latitude,longitude
2026-12-06T08:00:00Z,V002,100,39.9,116.4
2026-12-06T08:00:00Z,V001,0,,
2026-12-06T08:00:01Z,V002,140,,
2026-12-06T08:00:01Z,V001,120,39.9,116.4
2026-12-06T08:00:02Z,V001,130,0,0
2026-12-06T08:00:00Z,V002,100.0,39.90,116.40
2026-12-06T08:00:00Z,V002,101,39.9,116.4
2026-12-06T08:00:00Z,V003,-1,,
2026-12-06T08:00:00Z,V003,60,,

2026-12-06T08:00:03Z,V001,90,39.9,
2026-12-06T08:00:00Z,"V004"x,80,,
2026-12-06T08:00:02Z,V002,400,90,-180
```

The expected totals are 12 records, 7 valid, 3 invalid, 1 duplicate, 1 conflict, and 1 blank line. Valid samples occur on physical lines 2, 3, 4, 5, 6, 10, and 14.

| Line | Issue | Related line |
| ---: | --- | ---: |
| 7 | `DuplicateRecord` | 2 |
| 8 | `ConflictingRecord` | 2 |
| 9 | `InvalidSpeed` | |
| 12 | `InvalidGpsPosition` | |
| 13 | `CsvSyntaxError` | |

At the default 120 km/h threshold, the expected statistics are as follows. Speeds are in km/h and rates are shown as fractions.

| Vehicle ID | Sample count | Min speed | Max speed | Avg speed | Exceedance count | Exceedance rate | GPS sample count | GPS coverage |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| V001 | 3 | 0 | 130 | 250/3 | 1 | 1/3 | 2 | 2/3 |
| V002 | 3 | 100 | 400 | 640/3 | 2 | 2/3 | 2 | 2/3 |
| V003 | 1 | 60 | 60 | 60 | 0 | 0 | 0 | 0 |

Exceedances occur in order on lines 4, 6, and 14, with excess speeds of 20, 10, and 280 km/h. Default vehicle order is V001, V002, V003. For this fixture, sorting by average speed, maximum speed, or exceedance count gives V002, V001, V003.

The expectations above are derived by hand and checked by the loader, analyzer, and CLI tests. The [user sample](../data/sample_telemetry.csv) is checked separately by following the README commands during release acceptance.

## Data scale and performance

| Records | Purpose |
| ---: | --- |
| 10–100 | Functional and boundary verification |
| 10,000 | Routine processing and regression tests |
| 100,000 | Larger-scale correctness and performance observations |

Use a reproducible generator for the large simulated dataset and keep bulk generated data out of Git. Generate 1,000 vehicles with 100 distinct valid timestamps per vehicle. Each vehicle has 50 samples at 80 km/h, 50 at 140 km/h, and 50% GPS coverage. All records are valid, unique, and conflict-free.

At the default threshold, expect 100,000 valid records and 50,000 exceedances overall, with 110 km/h average speed and 50% GPS coverage for each vehicle.

In M5, use Release builds on both platforms and record actual input size, elapsed time, throughput, environment, compiler, and commit. Record peak memory when measurement tools are available. There are no unverified fixed elapsed-time or throughput targets. Correct analysis of 100,000 records on both platforms is required for release.

## Cross-platform verification

Verify the C++17 build, compiler warnings, Debug and Release automated tests, LF and CRLF, paths with spaces, the complete CLI workflow, overwrite protection, and the 100,000-record dataset on both Linux and Windows.

M5 plans ASan and UBSan runs in a separate Linux build directory. If tooling is limited, document the reason and report only checks that ran. Resolve any release-blocking issue found. Windows sanitizer runs are optional.

## Milestone acceptance

| Milestone | Acceptance |
| --- | --- |
| M2 | Implement FR-01 through FR-06. Verify core module tests and mixed fixture quality counts. Pass builds and tests on both platforms and complete code review and Git synchronization. |
| M3 | Implement FR-07 through FR-11. Verify statistics, threshold detection, and all four sort orders. Pass new tests and M2 regressions on both platforms. |
| M4 | Implement FR-12 through FR-14. Verify CLI, reports, exit codes, error streams, and overwrite protection. Pass end-to-end and regression tests on both platforms. |
| M5 | Complete Debug and Release testing on both platforms, the 100,000-record test, planned memory checks, and actual performance measurements. Resolve known release blockers. |
| M6 | Complete the README, usage instructions, and simulated sample. Check design against implementation, build and test from a clean repository, and formally tag and publish `v1.0.0`. |

## Release gates

- Implement and accept FR-01 through FR-14, and satisfy NFR-01 through NFR-09.
- Pass normal, boundary, and invalid-input tests.
- Build cleanly on Linux and Windows and pass all Debug and Release automated tests.
- Resolve compiler warnings in project-owned code.
- Pass the 100,000-record test on both platforms.
- Resolve errors in completed memory checks and all known release blockers.
- Complete the README, design documents, and sample data.
- Confirm GitHub `main` points to the release commit.
- Obtain the user's review of the code and confirm their understanding of key modules.

GoogleTest, GitHub Actions CI, fixed coverage gates, fuzz testing, and million-record tests are optional for V1.0.
