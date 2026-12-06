# M5 Release Performance Report

## Environment and build

Measurements were taken on 2026-12-06 at 22:21 China Standard Time, on one Intel Core i7-12800HX machine with 24 logical processors visible in both environments. Both binaries were from the M4 commit `f3ab8bced45b7498902a81e57650ca84cf8a6ce7` and tree `91b73c0c339d28cc2d68b36731d3d89a5e7a118e`.

| Platform | Environment and filesystem | Memory | Release toolchain and flags |
| --- | --- | --- | --- |
| Linux | Ubuntu 26.04.1 LTS on WSL2 kernel 6.18.58.1-microsoft-standard-WSL2, native ext4 | MemTotal 16,237,520 KiB | GCC 15.2.0, CMake 4.2.3, GNU Make 4.4.1, `-O3 -DNDEBUG -std=c++17 -Wall -Wextra -pedantic` |
| Windows | Windows 11 Home 10.0.26300, native D: NTFS | 34,074,669,056 bytes physical RAM | MSVC 19.51.36260.0, CMake 4.3.1-msvc1, Visual Studio 18 2026 x64, `/O2 /Ob2 /D NDEBUG /std:c++17 /MD /EHsc /W4` |

The measurement reused the M5.0 Release binaries. The original Linux configuration used `cmake -S <repo> -B <build> -G "Unix Makefiles" -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON`, then `cmake --build <build> --parallel 4`. Windows used `cmake -S <repo> -B <build> -G "Visual Studio 18 2026" -A x64 -DBUILD_TESTING=ON`, then `cmake --build <build> --config Release --parallel 4`. Configuration and build exited 0 without project compiler warnings. Before measurement both Release CTest runs again passed 12/12.

- Measured Linux executable SHA-256 `dd343eb52c6e7e8fd1921e81d45e36566b1f66a5441a6e3369806e8b103897e0`
- Measured Windows executable SHA-256 `208bdb3857f8b4b2e5ff2800a8680e532b2a2d2608e83509ad6d99ff141ed0d8`

## Inputs and method

| Records | Vehicles | Bytes | SHA-256 |
| ---: | ---: | ---: | --- |
| 10,000 | 100 | 410,054 | `3de622a2025bc6bff31a1c5ac8a42839252840a31a1e75251946f20a5753b040` |
| 100,000 | 1,000 | 4,100,054 | `ab8f4576c87cc7f86cb7105b3edf78ae05e92535dcc32688e1559e32979e2981` |

The two M5.1 inputs were independently validated and their hashes checked before and after measurement. All four groups ran serially, Linux first. Each group had one warmup and seven measured runs, for 32 CLI invocations. Python `perf_counter_ns()` measured from before child creation to after wait. The timed interval includes process startup, loading, parsing, validation, analysis, sorting, report generation, file output and close. Input generation, compilation and independent verification were outside the interval. Each invocation used a distinct report path and the default 120 km/h threshold. Measurements used warm caches.

Linux read from `/var/tmp/vta-m5.1.eIBTK91B` and wrote to `/var/tmp/vta-m5.3a.PWMgHFUi`. Windows read from the session workspace `work/m5.1-windows` and wrote to `work/m5.3a-windows`. All 32 CLI exits and independent report checks returned 0, with empty CLI stdout and stderr.

## Results

Times are in milliseconds. Minimum, median, maximum and throughput exclude warmup. Throughput is the number of records divided by actual wall time in seconds.

| Platform and rows | Warmup | Seven measured times in order | Min / median / max | Median records/s |
| --- | ---: | --- | --- | ---: |
| Linux 10,000 | 10.618 | 9.416, 8.678, 8.554, 9.056, 9.103, 8.862, 8.993 | 8.554 / 8.993 / 9.416 | 1,111,924 |
| Linux 100,000 | 89.081 | 90.302, 87.309, 81.457, 87.090, 82.234, 83.652, 89.734 | 81.457 / 87.090 / 90.302 | 1,148,232 |
| Windows 10,000 | 31.271 | 31.378, 30.378, 29.337, 36.994, 31.702, 29.853, 42.024 | 29.337 / 31.378 / 42.024 | 318,693 |
| Windows 100,000 | 204.607 | 213.675, 212.022, 212.288, 209.226, 217.465, 222.016, 212.067 | 209.226 / 212.288 / 222.016 | 471,057 |

| Platform and rows | Raw peak min / median / max | Interpretation |
| --- | --- | --- |
| Linux 10,000 | 22,512 / 22,512 / 22,512 KiB | CLI-specific peak RSS unverified. |
| Linux 100,000 | 40,280 / 40,300 / 40,368 KiB | Observed child peak above the launcher floor. |
| Windows 10,000 | 8,785,920 / 8,847,360 / 9,560,064 bytes | Peak Working Set obtained on every invocation. |
| Windows 100,000 | 47,935,488 / 48,005,120 / 48,017,408 bytes | Peak Working Set obtained on every invocation. |

Linux used child `wait4().ru_maxrss`. Calibration with `/usr/bin/true` returned 19,180 KiB through the Python launcher and 1,476 KiB via GNU time, exposing the pre-exec RSS floor. The 10,000-record raw readings are preserved and excluded from CLI-specific peak growth claims. Windows queried `GetProcessMemoryInfo.PeakWorkingSetSize` after exit while the child handle was open. Both tools include child startup within their measurement boundaries. The metrics use different operating-system accounting.

## Interpretation and evidence

A tenfold input increase raised Linux median time 9.68x and Windows median time 6.77x. Linux median throughput increased about 3.3% and Windows about 47.8%. At 100,000 records, native Windows took about 2.44x the WSL2 time on this setup. The comparison bundles OS, compiler, runtime and filesystem. It cannot isolate any one of them.

Report size increased from about 0.308 MB to 3.121 MB. Windows median working set increased 5.43x. Retained exceedance details and report materialization are candidates for investigation. No independent phase timings were captured, so neither these candidates nor CSV loading, deduplication or sorting have a measured share of elapsed time. Cold cache, millions of records and reliable Linux 10,000-record peak RSS remain unverified. No fixed performance target is specified and no optimization was performed.

M5.4-A recomputed the per-run throughput and all group statistics from the two archive JSONL files, matched every archived report SHA-256 and retained the RSS qualification. The external evidence is `m5.3a-performance-data.json`, `m5.3a-linux-evidence.tar.gz` and `m5.3a-windows-evidence.tar.gz`. The archives contain the exact nanosecond measurements, per-run memory values, commands and validation output. See [Final Acceptance](m5-final-acceptance.md) for the quality handoff.
