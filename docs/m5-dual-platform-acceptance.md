# M5 Dual-Platform Acceptance

## Final build and regression

M5.4-A used four new out-of-repository build directories on 2026-12-06. Source commit `f3ab8bced45b7498902a81e57650ca84cf8a6ce7` and tree `91b73c0c339d28cc2d68b36731d3d89a5e7a118e` matched on Linux and Windows.

Linux used Ubuntu 26.04.1 LTS (WSL2), GCC 15.2.0, CMake 4.2.3 and GNU Make 4.4.1. Windows used Windows 11 Home 10.0.26300, MSVC 19.51.36260.0 and CMake 4.3.1-msvc1 with the Visual Studio 18 2026 x64 generator.

| Platform and configuration | Observed C++ flags | Configure / build / CTest exit | Project warnings | CTest |
| --- | --- | --- | ---: | --- |
| Linux Debug | `-g -std=c++17 -Wall -Wextra -pedantic` | 0 / 0 / 0 | 0 | 12/12 |
| Linux Release | `-O3 -DNDEBUG -std=c++17 -Wall -Wextra -pedantic` | 0 / 0 / 0 | 0 | 12/12 |
| Windows x64 Debug | `/Zi /Od /Ob0 /RTC1 /MDd /std:c++17 /W4` | 0 / 0 / 0 | 0 | 12/12 |
| Windows x64 Release | `/O2 /Ob2 /D NDEBUG /MD /std:c++17 /W4` | 0 / 0 / 0 | 0 | 12/12 |

The Linux build root was `/var/tmp/vta-m5.4a.BohTxl3K`. The Windows root was the session workspace `work/m5.4a-windows`. Each root has independent Debug and Release build directories. In the commands below `<build>` selects the corresponding directory.

```text
Linux, each of Debug and Release
cmake -S <repo> -B <build> -G "Unix Makefiles" -DCMAKE_BUILD_TYPE=<config> -DBUILD_TESTING=ON -DCMAKE_CXX_COMPILER=/usr/bin/g++ -DCMAKE_EXPORT_COMPILE_COMMANDS=ON
cmake --build <build> --parallel 4
ctest --test-dir <build> --verbose --output-on-failure

Windows, independent configure for each build directory
cmake -S <repo> -B <build> -G "Visual Studio 18 2026" -A x64 -DBUILD_TESTING=ON
cmake --build <build> --config <config> --parallel 4
ctest --test-dir <build> -C <config> --verbose --output-on-failure
```

## Release CLI and file protection

Each final Release executable ran 24 additional CLI scenarios outside Git. Successful commands used exit 0 and empty stderr. The report-file mode also had empty stdout. Failed commands used empty stdout and an error on stderr.

| Scenario | Observed result on Linux and Windows |
| --- | --- |
| LF, CRLF, UTF-8 BOM, no final newline | All four variants passed and produced the same report body. |
| Empty file and header only | Both exited 1. |
| All invalid, mixed valid and invalid | All-invalid exited 1 with line diagnostics. Mixed input exited 0 with an invalid-record count. |
| Help, version, bad option, no arguments, missing input file | Help and version exited 0. Bad option and no arguments exited 2. Missing input file exited 1. |
| Spaces in input and output paths | CLI created the requested report successfully. |
| Existing output and use of input as output | Both exited 1. The original report and original input SHA-256 values were unchanged. |
| Missing parent and directory used as output file | Both exited 1. The missing parent was not created. |
| Names starting with two hyphens | Bare input and output paths exited 2. Directory-qualified paths exited 0. |

## Large datasets and cross-platform comparison

Both platforms used the M5.1 inputs below with the default 120 km/h threshold. The CLI and independent verifier exited 0 for every large case. Each report was checked in full.

| Records | Input bytes | Input SHA-256 | Verified vehicles / metrics per vehicle / exceedances | Report SHA-256 on both platforms |
| ---: | ---: | --- | --- | --- |
| 10,000 | 410,054 | `3de622a2025bc6bff31a1c5ac8a42839252840a31a1e75251946f20a5753b040` | 100 / 8 / 5,000 | `83a020ffe99f13be6c108802834264d9da8c65114558b2428a937b2774df5cd7` |
| 100,000 | 4,100,054 | `ab8f4576c87cc7f86cb7105b3edf78ae05e92535dcc32688e1559e32979e2981` | 1,000 / 8 / 50,000 | `a97a06eed9fa301bd4fda377cc2177c9ccff5e0688feb9765132e513a2196238` |

All records were valid. The reports confirm that each vehicle has 100 samples, minimum 80 km/h, maximum 140 km/h, average 110 km/h, 50 exceedances, 50% exceedance rate, 50 GPS samples and 50% GPS coverage. Each exceedance was verified against its input line and original order. Both platforms produced byte-identical reports at each scale. Their report hashes also match M5.1.

Build logs, separate CLI stdout/stderr, status records and independent validation evidence remain outside Git. Report files and input data are excluded from the proposed commit. See [Final Acceptance](m5-final-acceptance.md) for remaining limitations and the delivery gate.
