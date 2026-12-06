# M5 Linux Memory Safety Report

## Scope

M5.2 used GCC 15.2.0, CMake 4.2.3 and GNU Make 4.4.1 on Ubuntu 26.04.1 LTS with WSL2 kernel 6.18.58.1-microsoft-standard-WSL2. The archived final Git log identifies M4 commit `f3ab8bced45b7498902a81e57650ca84cf8a6ce7` and tree `91b73c0c339d28cc2d68b36731d3d89a5e7a118e`. The two Debug build directories were under `/var/tmp/vta-m5.2.EgJcfDcM`, outside Git.

## Build and runtime configuration

Both builds used C++17 with `-Wall -Wextra -pedantic`. Target flags and executable ELF runtime dependencies were inspected for the static core, the CLI and all seven C++ test executables.

| Build | Compile flags | Executable linker and runtime settings |
| --- | --- | --- |
| ASan Debug | `-fsanitize=address -fno-omit-frame-pointer -g` | `-fsanitize=address`, ELF `libasan.so.8`, `ASAN_OPTIONS=detect_leaks=1:halt_on_error=1` |
| UBSan Debug | `-fsanitize=undefined -fno-sanitize-recover=all -fno-omit-frame-pointer -g` | `-fsanitize=undefined`, ELF `libubsan.so.1`, `UBSAN_OPTIONS=print_stacktrace=1:halt_on_error=1` |

The runtime SONAMEs are from the original build evidence. The M5.4-A package query shows installed Ubuntu packages `libasan8` and `libubsan1` at `16-20260322-1ubuntu1`. The archive did not record the exact M5.2 package version.

## Execution results

| Build | Configure / build | Final CTest | 10,000-record CLI / verifier | 100,000-record CLI / verifier |
| --- | --- | --- | --- | --- |
| ASan | 0 / 0 | Exit 0, 12/12 | 0 / 0 | 0 / 0 |
| UBSan | 0 / 0 | Exit 0, 12/12 | 0 / 0 | 0 / 0 |

All four CLI runs used verified M5.1 inputs and independent output paths. Each verifier checked the five report sections, eight metrics for 100 or 1,000 vehicles, and all 5,000 or 50,000 exceedance rows. The final CTest runs and large CLI runs reported no sanitizer diagnostics.

## Initial ASan execution environment failure

The first ASan CTest invocation ran 12 tests and failed all 12, exiting 8. A verbose standalone reproduction from `telemetry_types` reported that LeakSanitizer could not open `/proc/6214/task` and could not read the executable name for symbolization. The CLI end-to-end stack frames were the script checks for exit status and stderr. The original WSL entry lacked usable procfs for these processes, and no application memory-access error was identified in that failure.

The rerun mounted procfs in a private mount namespace for the executing processes and reused the same ASan binaries and options. Leak detection remained enabled in the initial run, the subsequent full CTest run and both large CLI runs. The private mount did not change persistent WSL configuration.

## Evidence and limits

M5.4-A opened `m5.2-linux-evidence.tar.gz`, checked its SHA-256, read the original and successful CTest logs, checked compile/runtime flags and matched the four archived report hashes against the independent verifier outputs. The Git preflight and final diff showed no changed C++ source, existing test or CMake configuration, so the sanitizer scope was unaffected and M5.2 was not rerun.

These results cover the CTest and large CLI cases that ran. They do not establish the absence of defects for untested paths. Windows Sanitizer was not run and is optional in the formal test strategy. See [Final Acceptance](m5-final-acceptance.md).
