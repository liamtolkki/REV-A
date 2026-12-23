# Standalone simulation

M002 starts with the `RevASimulation` static library and a CTest executable. Both use C++20 and the standard library. They run independently of Unreal. See the [next simulation checks](../docs/technical/simulation-architecture.md).

## Build and test

Install the C++ CMake tools for Windows component in Visual Studio. Run these commands from the repository root in PowerShell. They add the bundled tools to PATH for this shell.

```powershell
$vs = & "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe" -latest -products '*' -requires Microsoft.VisualStudio.Component.VC.CMake.Project -property installationPath
if (!$vs) { throw 'Visual Studio CMake tools not found' }
$env:Path = "$vs\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin;$env:Path"
cmake -S Simulation -B Simulation/build -G "Visual Studio 18 2026" -A x64
if ($LASTEXITCODE -ne 0) { throw 'Configure failed' }
foreach ($config in 'Debug','Release') {
    cmake --build Simulation/build --config $config
    if ($LASTEXITCODE -ne 0) { throw 'Build failed' }
    ctest --test-dir Simulation/build -C $config --output-on-failure --no-tests=error
    if ($LASTEXITCODE -ne 0) { throw 'Tests failed' }
}
```

Verified on Windows 11 x64 with CMake and CTest 4.3.1-msvc1, Visual Studio 18.13.2, MSVC compiler 19.52.37032 and Windows SDK 10.0.26100.0. The [Unreal build](../docs/technical/build.md) selects its own toolset.

## Clock contract

[SimulationClock](include/reva/SimulationClock.h) starts at zero. The caller supplies whole milliseconds. One second of normal play advances the clock by 1,000 ms. The caller must retain fractional milliseconds across updates. No fixed tick, wall clock or random source is involved.

[The test](tests/SimulationClockTests.cpp) compares a single second with three unequal advances totaling one second. Zero is a successful no-op. Negative intervals and overflow return false and leave elapsed time unchanged. This only verifies the clock. Inventory, jobs and snapshots are pending.
