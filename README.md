# Vehicle Telemetry Analyzer

An early-stage C++17 project intended to analyze vehicle telemetry data. The current executable is a small console program used to verify the build setup.

## Development environment

Windows 11, Visual Studio 2026, and C++17.

## Build and run
In Visual Studio Installer, make sure the Desktop development with C++ workload is installed.

Open a Visual Studio Developer PowerShell and run these commands from the repository root.

```powershell
New-Item -ItemType Directory -Path build -Force
cl /nologo /std:c++17 /EHsc /W4 /Fobuild\main.obj /Febuild\vehicle-telemetry-analyzer.exe main.cpp
.\build\vehicle-telemetry-analyzer.exe
```

The program prints `Vehicle Telemetry Analyzer`.

## Planned work

- Read and validate telemetry data from CSV files.
- Compute per-vehicle statistics and handle invalid input.
- Generate reports and add automated tests.
