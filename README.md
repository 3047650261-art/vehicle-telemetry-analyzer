# Vehicle Telemetry Analyzer

Vehicle Telemetry Analyzer is a C++17 command-line tool for offline analysis of simulated vehicle telemetry. It reads CSV data, checks data quality, groups accepted records by vehicle, and reports speed statistics, GPS coverage, and samples above a configured speed threshold. The threshold is an analysis setting for simulated data.

## Get the source

Download the V1.0 source archive from the [GitHub release](https://github.com/3047650261-art/vehicle-telemetry-analyzer/releases/tag/v1.0.0), or use Git.

```bash
git clone --branch v1.0.0 https://github.com/3047650261-art/vehicle-telemetry-analyzer.git
cd vehicle-telemetry-analyzer
```

## Build and test

Run the commands from the source directory. The application requires CMake 3.20 or later and a C++17 toolchain. The Windows commands use the Visual Studio 18 2026 generator, which requires [CMake 4.2 or later](https://cmake.org/cmake/help/v4.2/generator/Visual%20Studio%2018%202026.html).

### Linux

Use GCC and GNU Make. The release was verified on Ubuntu under WSL2.

```bash
cmake -S . -B build-linux -G "Unix Makefiles" -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build-linux
ctest --test-dir build-linux --output-on-failure
./build-linux/vehicle_telemetry_analyzer --help
./build-linux/vehicle_telemetry_analyzer --input data/sample_telemetry.csv
./build-linux/vehicle_telemetry_analyzer --input data/sample_telemetry.csv --output "build-linux/sample report.txt"
```

### Windows

Use the Desktop development with C++ workload in Visual Studio 2026. Run these commands in a Visual Studio Developer PowerShell.

```powershell
cmake -S . -B build-windows -G "Visual Studio 18 2026" -A x64 -DBUILD_TESTING=ON
cmake --build build-windows --config Release
ctest --test-dir build-windows -C Release --output-on-failure
.\build-windows\Release\vehicle_telemetry_analyzer.exe --help
.\build-windows\Release\vehicle_telemetry_analyzer.exe --input data/sample_telemetry.csv
.\build-windows\Release\vehicle_telemetry_analyzer.exe --input data/sample_telemetry.csv --output "build-windows/sample report.txt"
```

## Prepare input data

[data/sample_telemetry.csv](data/sample_telemetry.csv) contains five hand-authored, simulated records for two fictional vehicles. Create a UTF-8 file with this exact header and one record per physical line.

```csv
timestamp_utc,vehicle_id,speed_kmh,latitude,longitude
```

Use UTC timestamps such as `2026-12-06T08:00:00Z`, an ASCII vehicle ID, and a speed from 0 to 400 km/h. Supply both WGS 84 coordinates in decimal degrees or leave both fields empty. Preserve the last two comma-separated fields even when GPS is absent. The [CSV specification](docs/csv-format.md) covers quoting, allowed values, and the first-valid-record rule for repeated vehicle and timestamp pairs.

## Run the analyzer

| Option | Behavior |
| --- | --- |
| `--input <path>` | Required for analysis. |
| `--threshold <km/h>` | Defaults to 120. Accepts decimal values from 0 to 400. An exceedance requires a speed strictly above the threshold. |
| `--sort <mode>` | Defaults to `vehicle-id`. Also accepts `avg-speed`, `max-speed`, and `exceedance-count`. |
| `--output <path>` | Creates a new report in an existing directory. Omit this option to write the report to stdout. |
| `--help` | Standalone usage command. |
| `--version` | Standalone version command. |

Quote paths that contain spaces. Paths such as `--sample.csv` work directly after a path option. When a filename exactly matches a recognized option, use a directory prefix such as `./--help`.

Choose a new filename on each file-output run. Existing files are protected. A failed write can leave a partial report at the newly created path.

| Exit code | Meaning |
| --- | --- |
| 0 | Analysis, help, or version succeeded. |
| 1 | Execution failed. See stderr for details. |
| 2 | Command-line argument error. Calling the program without arguments prints an error to stderr and directs you to `--help`. |

If some rows are invalid and at least one valid record remains, analysis can succeed. The report includes the diagnostics.

## Read the report

1. **Analysis Configuration** records the input path, threshold, sort mode, and output destination.
2. **Data Quality Summary** counts accepted, invalid, duplicate, and conflicting records, plus blank lines.
3. **Vehicle Statistics** gives sample counts, minimum, maximum, and average speed, exceedance counts and rates, and GPS coverage for each vehicle.
4. **Speed Exceedances** lists matching records in the order they appeared in the CSV. Missing coordinates appear as `N/A`.
5. **Record Diagnostics** lists rejected records with their physical line numbers. Duplicate and conflicting records also identify the earlier accepted line.

With the sample and default options, expect 5 accepted records, no rejected records, and one exceedance. Vehicle `V001` averages 113.33 km/h and has 66.67% GPS coverage. Its 140 km/h sample on line 6 exceeds the threshold by 20.00 km/h.

See the [requirements](docs/requirements.md), [architecture](docs/architecture.md), [test strategy](docs/testing.md), and [M5 dual-platform validation](docs/m5-dual-platform-acceptance.md) for implementation and verification details.

## License

The source code, documentation, and simulated telemetry samples in this repository are available under the [MIT License](LICENSE).
