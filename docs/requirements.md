# V1.0 Requirements

## Project scope

Vehicle Telemetry Analyzer is a planned C++17 offline command-line tool for vehicle test engineers, software developers, and vehicle data analysts. It will validate and deduplicate simulated CSV telemetry, aggregate statistics by vehicle, detect speed threshold exceedances, handle GPS samples, and produce text reports. All business features below are approved requirements and await implementation.

V1.0 includes offline CSV analysis, data quality checks, vehicle statistics, speed exceedance detection, GPS sample handling, the CLI, reports, automated tests, and Linux and Windows support. Ship a user sample clearly labeled as simulated data. Performance claims require measurements.

V1.0 excludes a GUI, databases, network services, live vehicle communication, map display, map matching, route planning, real-time navigation, trajectory reconstruction, distance calculation, real road speed-limit judgments, event merging, and multithreaded processing.

## Functional requirements

| ID | Requirement | Milestone |
| --- | --- | --- |
| FR-01 | Read the input CSV file. | M2 |
| FR-02 | Parse CSV syntax. | M2 |
| FR-03 | Validate telemetry field values. | M2 |
| FR-04 | Handle duplicate and conflicting records. | M2 |
| FR-05 | Read and retain optional GPS data. | M2 |
| FR-06 | Collect data quality counts and record diagnostics. | M2 |
| FR-07 | Group valid samples by vehicle ID. | M3 |
| FR-08 | Compute minimum, maximum, and average speeds. | M3 |
| FR-09 | Detect speed exceedances and retain their details. | M3 |
| FR-10 | Compute GPS coverage and the speed exceedance rate. | M3 |
| FR-11 | Sort vehicle statistics using the specified tie-breakers. | M3 |
| FR-12 | Parse command-line arguments. | M4 |
| FR-13 | Generate a text analysis report. | M4 |
| FR-14 | Write the report to a file when requested and handle failures. | M4 |

The [CSV format](csv-format.md) defines input, validation, and data quality rules. The [architecture](architecture.md) defines module responsibilities. The [test strategy](testing.md) defines milestone acceptance.

## Command-line interface

| Argument | Behavior |
| --- | --- |
| `--input <path>` | Required for analysis. |
| `--threshold <value>` | Defaults to 120 km/h. Accepts values in the inclusive range [0, 400] under the strict decimal rules in the [CSV format](csv-format.md#decimal-format). |
| `--output <path>` | Optional report destination. Without it, write the report to stdout. |
| `--sort <mode>` | Defaults to `vehicle-id`. See [Sorting](#sorting). |
| `--help` | Standalone command that prints help. |
| `--version` | Standalone command that prints the version. |

Analysis arguments may appear in any order. Reject unknown or repeated arguments, missing values, and invalid values. Support ordinary ASCII paths, including paths with spaces protected by shell quoting. Full Unicode path compatibility is outside the mandatory V1.0 scope. Short options, configuration files, and environment-variable configuration are unsupported.

## Vehicle statistics

1. Vehicle ID
2. Sample Count
3. Min Speed
4. Max Speed
5. Avg Speed
6. Exceedance Count
7. Exceedance Rate
8. GPS Sample Count
9. GPS Coverage

Average speed is the arithmetic mean of valid sample speeds. Time weighting and distance divided by travel time are outside this calculation. An exceedance occurs only when speed is strictly greater than the threshold. Divide the exceedance count and the valid GPS sample count by the vehicle's valid sample count to compute their respective rates.

Each exceedance retains the vehicle ID, timestamp, speed, amount above the threshold, original physical line number, and GPS coordinates when present. Treat consecutive exceedances as separate samples. They carry no implication about compliance with real traffic laws.

## Sorting

| Mode | Sort keys in priority order |
| --- | --- |
| `vehicle-id` | Vehicle ID ascending |
| `avg-speed` | Average speed descending, maximum speed descending, vehicle ID ascending |
| `max-speed` | Maximum speed descending, average speed descending, vehicle ID ascending |
| `exceedance-count` | Exceedance count descending, maximum speed descending, vehicle ID ascending |

Sorting changes only vehicle statistics display order. It preserves statistics and original records. List exceedance details and record diagnostics in original physical line order.

## Report

Generate a plain-text English report with these sections in this order.

1. Analysis Configuration
2. Data Quality Summary
3. Vehicle Statistics
4. Speed Exceedances
5. Record Diagnostics

The quality summary reports total, valid, invalid, duplicate, and conflicting record counts, plus blank lines. Each diagnostic gives the original physical line number and the reason. Duplicate and conflicting records also identify the earlier accepted line.

Display speeds and percentages with two decimal places, and GPS coordinates with six. Display missing GPS as `N/A`. Use unformatted internal values for calculations and comparisons. Use a common report generator for stdout and file output. A specified output path must never overwrite an existing file, including the input file.

## Exit codes and streams

| Code | Meaning |
| --- | --- |
| 0 | Analysis, help, or version completed successfully. |
| 1 | Execution failed, for example due to an input open or read failure, invalid header, absence of valid records, or output failure. |
| 2 | Command-line argument error. |

Use stdout for help, version information, and normal reports without a file destination. Use stderr for fatal errors. If valid records remain and the analysis succeeds, return 0 and include record diagnostics in the report. If no records are valid, return 1 with the failure reason and relevant diagnostics on stderr. Generate a normal report only when loading succeeds.

## Nonfunctional requirements

| ID | Requirement |
| --- | --- |
| NFR-01 | Support Windows and Linux. |
| NFR-02 | Keep the code maintainable with clear module responsibilities. |
| NFR-03 | Handle invalid input and failure paths reliably. |
| NFR-04 | Enable independent tests of core logic. |
| NFR-05 | Produce reproducible results. |
| NFR-06 | Provide help, sample data, and error messages. |
| NFR-07 | Manage resources with RAII. |
| NFR-08 | Prefer the C++ standard library. |
| NFR-09 | Avoid unnecessary quadratic data processing. |
