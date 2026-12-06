# Vehicle Telemetry Analyzer

An early-stage C++17 project intended to analyze vehicle telemetry data. The current executable is a small console program used to verify the build setup.

## Development environment

Linux is the primary development environment. Windows is used for cross-platform verification.

- The Linux baseline uses WSL 2 with Ubuntu 26.04.1 LTS, CMake 4.2.3, GNU C++ 15.2.0, and GNU Make 4.4.1.
- The Windows baseline was verified on Windows 11 with Visual Studio 2026, CMake 4.3.1-msvc1, and MSVC 19.51.36260.0 (v145). The build used the Visual Studio 18 2026 generator with x64 and Debug.

The project declares CMake 3.20 as its minimum. The Windows generator used below, Visual Studio 18 2026, requires CMake 4.2 or later. [CMake generator documentation](https://cmake.org/cmake/help/v4.2/generator/Visual%20Studio%2018%202026.html)

## Build and run

Run the commands for your platform from the repository root.

### Linux

Install CMake, a C++17 compiler, and GNU Make.

```bash
cmake -S . -B build-linux -G "Unix Makefiles" -DCMAKE_BUILD_TYPE=Debug
cmake --build build-linux
./build-linux/vehicle_telemetry_analyzer
```

### Windows

Install CMake and the Desktop development with C++ workload in Visual Studio 2026. Open a Visual Studio Developer PowerShell.

```powershell
cmake -S . -B build-windows -G "Visual Studio 18 2026" -A x64
cmake --build build-windows --config Debug
.\build-windows\Debug\vehicle_telemetry_analyzer.exe
```

The program prints `Vehicle Telemetry Analyzer`.

Clean CMake builds and runs of the initial console program passed on both Linux and Windows.

## Planned work

- Read and validate telemetry data from CSV files.
- Compute per-vehicle statistics and handle invalid input.
- Generate reports and add automated tests.
