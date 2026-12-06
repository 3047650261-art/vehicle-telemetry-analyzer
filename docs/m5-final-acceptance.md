# M5 Final Acceptance

## Scope and baseline

Vehicle Telemetry Analyzer reads simulated vehicle telemetry from CSV and produces an offline analysis report. M5 validates the existing M4 C++17 implementation. The requirements and the release gates remain in [Requirements](requirements.md) and [Test Strategy](testing.md).

- Date 2026-12-06
- M4 commit `f3ab8bced45b7498902a81e57650ca84cf8a6ce7`
- M4 tree `91b73c0c339d28cc2d68b36731d3d89a5e7a118e`
- Local branch `feature/m5-large-data-validation` on Linux and Windows
- Local main and cached origin/main and origin/feature/m4-cli-report matched M4. The live GitHub main and M4 branch also matched. The M5 feature branch was local only at preflight.

## Milestone evidence

| Stage | Outcome |
| --- | --- |
| M5.0 | M4 Git and architectural baseline audited on both platforms. The audit identified two usability findings carried below. |
| M5.1 | Both platforms independently generated and verified identical 10,000- and 100,000-record CSV inputs. Separate Release CLI reports matched byte for byte and all expected rows were verified. |
| M5.2 | Separate Linux ASan with leak detection and UBSan Debug builds each passed 12 CTest cases and both large CLI datasets. ASan required a private procfs mount in the execution environment. See [Memory Safety Report](m5-memory-safety-report.md). |
| M5.3 | The Release baseline contains 32 serial runs across Linux WSL2 and native Windows. All reports were verified. The 10,000-record Linux RSS remains unverified. See [Performance Report](m5-performance-report.md). |
| M5.4-A | Four fresh Debug/Release builds completed without project compiler warnings. All four CTest runs passed 12/12. Each platform passed 24 additional Release CLI scenarios, including both large inputs and file protection. See [Dual Platform Acceptance](m5-dual-platform-acceptance.md). |

## M5.1 utility review

`tests/generate_large_telemetry.py` and `tests/validate_large_telemetry.py` use only Python standard-library modules. The generator uses a fixed start time, fixed row order and integer coordinate formatting. It writes five-field UTF-8/LF records with exclusive file creation and accepts only vehicle counts from 1 through 1,000. For each vehicle it generates 100 distinct UTC timestamps, 50 records at each speed and 50 complete GPS pairs. Outputs for this acceptance were placed outside Git.

The independent verifier opens the actual CSV in binary mode and hashes the bytes read. It checks the header, UTF-8 and LF profile, CSV fields, Gregorian UTC timestamps, vehicle IDs, numeric syntax and bounds, complete GPS pairs, unique vehicle/timestamp keys, and per-vehicle sample, speed and GPS counts. Duplicate and conflicting keys fail explicitly. It derives statistics and expected report rows from the CSV, using the approved 120 km/h default and vehicle-ID order. The report comparison covers all five sections, every metric, and every exceedance in physical line order. It consumes no generator manifest. Malformed inputs and report mismatches return nonzero. The verifier is scoped to the generated LF dataset and default CLI settings. General CSV newline and failure cases are exercised by the product tests.

The utilities were reviewed without edits. Historical evidence includes 16 deliberately failing utility cases per platform. The final run independently verified both large inputs and new reports on each platform.

## Requirements traceability

The IDs below refer to the approved requirements. `Verified` indicates that the cited scenarios support the requirement. `Partial` identifies an observed limitation or an outstanding delivery item.

| ID | Requirement | Implementation and verification | Status |
| --- | --- | --- | --- |
| FR-01 | Read input CSV | Loader file/stream entry points. CTest and final CLI accepted real files and handled missing inputs. | Verified |
| FR-02 | Parse CSV syntax | CSV parser and loader. CTest covers quoting and illegal syntax. Final CLI covered LF, CRLF, BOM and missing final newline. | Verified |
| FR-03 | Validate field values | Validator and loader. CTest covers date, ID, speed, numeric and coordinate boundaries. Final CLI rejected all-invalid input and diagnosed mixed input. | Verified |
| FR-04 | Handle duplicate and conflicting records | Loader uses accepted sample indices and first-valid-record semantics. Loader and mixed-fixture CTest cases verify duplicates, conflicts and related lines. | Verified |
| FR-05 | Retain optional GPS | Optional position in the data model. Validator, analyzer and report checks cover missing GPS, valid zero coordinates and complete positions. | Verified |
| FR-06 | Count quality outcomes and retain diagnostics | Loader and report. CTest verifies accounting, original line numbers and diagnostic order. Final mixed and large CLI reports were checked. | Verified |
| FR-07 | Group by vehicle ID | Analyzer accumulator keyed by ID. Verified in CTest and for all 100 and 1,000 vehicles in the two large inputs. | Verified |
| FR-08 | Compute minimum, maximum and average speed | Analyzer speed accumulator. CTest and the independent report verifier check all three statistics. | Verified |
| FR-09 | Detect and retain speed exceedances | Analyzer uses a strict greater-than threshold. CTest covers equality and boundaries. The two large reports checked 5,000 and 50,000 details in input order. | Verified |
| FR-10 | Compute GPS coverage and exceedance rate | Analyzer divides by accepted samples per vehicle. CTest and independent per-vehicle comparisons checked both rates. | Verified |
| FR-11 | Sort vehicle statistics | Analyzer comparators. CTest exercises all four modes and tie-breakers. Large reports verify default vehicle-ID order. | Verified |
| FR-12 | Parse CLI arguments | CLI parser and entry point. Options, default values, spaced paths, help and version passed. Bare relative paths starting with two hyphens reproduce the known restriction. | Partial |
| FR-13 | Generate a text report | Shared report generator. CTest and independent verification check section order, precision and all reported rows. | Verified |
| FR-14 | Write reports and handle failures | Exclusive file creation. Final tests verify file creation, unchanged protected contents, missing parent and directory target. No injected post-open short write or close failure. | Verified for tested paths |
| NFR-01 | Support Linux and Windows | Four final build/test configurations, both large datasets, and matching cross-platform reports. | Verified |
| NFR-02 | Keep clear module responsibilities | CLI, loader, validator, analyzer and reporting are separate. Source review and module-level tests support the design. | Verified by review and tests |
| NFR-03 | Handle invalid input and failures reliably | Explicit error paths and exit codes. CTest and CLI checks cover the common failure paths. The FR-12 boundary and FR-14 fault-injection gap remain. | Partial |
| NFR-04 | Enable independent core tests | Static core library, stream entry points, seven C++ test programs and five CTest CLI scenarios. | Verified |
| NFR-05 | Produce reproducible results | Deterministic generated inputs and fixed report ordering. The final 10,000- and 100,000-record report hashes agree across platforms. | Verified |
| NFR-06 | Provide help, sample data and errors | Help and errors passed. The mixed fixture is test data. The end-user README and user sample are planned M6 deliverables. | Partial |
| NFR-07 | Manage resources with RAII | Resource-lifetime review plus Linux ASan, leak detection and UBSan for the exercised paths. | Verified for tested paths |
| NFR-08 | Prefer the C++ standard library | Dependency review and clean builds on both toolchains. The output implementation isolates platform-specific exclusive open behavior. | Verified |
| NFR-09 | Avoid unnecessary quadratic processing | Hash-based deduplication and accumulation, with sorting confined to vehicles. Static review and the two measured scales support the design. | Verified for reviewed paths |

## Known issues and unverified items

- Bare relative input and output names beginning with two hyphens return exit 2 on both platforms. The same files work when passed with a directory prefix, such as `./--sample.csv` or `./--report.txt`. FR-12 remains partial for this boundary. The workaround makes it non-blocking for M5 technical handoff. Carry the issue into V1.0 release review.
- README says that invoking the executable without options prints the program name. Both final Release binaries instead return exit 2 and require `--input`. The CLI help and error text work. Updating the user instructions and supplying the user sample are explicit M6 prerequisites for publishing V1.0. The current README therefore remains an open V1.0 release gate and was preserved in this M5 review.
- Windows Sanitizer is optional in the test strategy and was not run. Linux 10,000-record CLI-specific peak RSS remains unverified. Real permission denial, post-open short writes or close failures, and simultaneous attempts to create a report were not independently injected.

## Acceptance and delivery status

The M5 technical preflight passed at the stated scope. The M5 feature changes are ready for review with the open items above. This result does not grant V1.0 release approval.

The proposed technical handoff contains the two Python utilities and the four M5 documents. All six files remain untracked before delivery. No production C++ source, existing test, CMake file, README or approved design file changed. Input CSVs, generated reports and raw evidence remain outside the repositories. No staging, commits, pushes, merges, tags or releases occurred. Formal M5 delivery requires Chat review, explicit user authorization and the approved Git commit, push and fast-forward sequence.

## Post-M5.4-A validator hardening

The M5.1 verifier originally checked each vehicle ID against the general CSV pattern and checked the vehicle count. The original checks accepted a whole-vehicle rename when the replacement matched that pattern and preserved the number of vehicles, unique timestamp keys, and every per-vehicle count and distribution. Independent review identified this gap after the initial M5.4-A preflight.

For `--vehicles N`, `read_dataset()` now checks the actual ID set against exactly `V0001` through `V{N:04d}` immediately after the vehicle-count check. It raises `ValueError` for a missing or unexpected ID and shows up to five sorted IDs per category plus the number omitted. The original record, numeric, timestamp, GPS, distribution and report checks remain in place.

| Follow-up check | Linux | Windows |
| --- | --- | --- |
| New data from the unchanged generator, 1 / 100 / 1,000 vehicles | All passed, exit 0 | All passed, exit 0 |
| Original 100,000-record input and newly regenerated formal input | Both passed, exit 0, matching SHA-256 | Both passed, exit 0, matching SHA-256 |
| Rename all 100 `V0001` records to `X0001` | Old verifier exited 0. Updated verifier exited 1 and identified missing `V0001` and unexpected `X0001`. | Same |
| Rename all 100 `V0001` records to `V1001` | Old verifier exited 0. Updated verifier exited 1 and identified missing `V0001` and unexpected `V1001`. | Same |
| Rename six complete vehicles | Updated verifier exited 1, displaying five missing and five unexpected IDs with one omitted in each list. | Same |
| Replay the recovered M5.1 fault tests in a new external directory | All 16 expected failures confirmed, 15 exits of 1 and one exit of 2. | Same |
| Revalidate the original 10,000- and 100,000-record CSVs and their original reports with `--report` | Both passed, exit 0, covering 100 and 1,000 vehicles and 5,000 and 50,000 exceedance rows. | Same |

Each single-vehicle injection retained 100,000 records, 1,000 vehicles, 100 records per vehicle and 100,000 unique vehicle/timestamp keys. Only the vehicle ID field of the selected records was changed. The original and regenerated formal CSV SHA-256 is `ab8f4576c87cc7f86cb7105b3edf78ae05e92535dcc32688e1559e32979e2981`.

The updated validator is byte-identical across Linux and Windows. Its SHA-256 is `5df776e687821df5926ca3cf7cfb874c38c231955b1018812e0d35ce772f02f8`. The generator remained byte-identical to the pre-change copy, with SHA-256 `0cb2f5b387fc0673502691f005d8a7906980dff5b81fdfffd2432887f62346ce`. The acceptance document is synchronized across both repositories. Production C++ code, the original M5.1 datasets and reports, and historical evidence were preserved. This section records follow-up checks separately from the original M5.1 acceptance and initial M5.4-A preflight above.
