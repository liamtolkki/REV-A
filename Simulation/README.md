# Standalone simulation

The `RevASimulation` static library and its CTest executables use C++20 and the standard library. They run independently of Unreal. The [M002 replay](tests/ReplayTests.cpp) exercises the whole path from empty hands to a stone axe.

The [Unreal client](../docs/technical/build.md) compiles the same source files with its own toolchain. Keep engine headers and frame conversion in the [world subsystem](../RevA/Source/RevA/Private/RevASimulationSubsystem.h). Add new core translation units to `src` and [CMakeLists.txt](CMakeLists.txt). Keep standalone test programs in `tests`.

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

## Test coverage

CTest runs nine tests in each configuration. The checks stay active in Release.

| Test | What it verifies |
| --- | --- |
| [SimulationClock](tests/SimulationClockTests.cpp) | Equal elapsed time across uneven steps, zero, negative time and overflow. |
| [Inventory](tests/InventoryTests.cpp) | Whole item counts, independent stock, insufficient quantities and arithmetic limits. |
| [Gathering](tests/GatheringTests.cpp) | Stable IDs, single transfers, rejected retries, snapshot isolation and full inventory. |
| [Crafting](tests/CraftingTests.cpp) | Adjustable recipes, repeated inputs, invalid commands, reservations, oversized timesteps and output capacity. |
| [Replay](tests/ReplayTests.cpp) | Missing fiber, blocked work, restoration and identical snapshots across update schedules. |
| [Harvesting](tests/HarvestingTests.cpp) | Tree registration, tool ownership, bare hands, equipment, protected output capacity and restoration around a single harvest. |
| [SnapshotValidation](tests/SnapshotValidationTests.cpp) | Valid records, invalid source quantities, mismatched source definitions, equipment ownership, job reservations, progress and output capacity. |
| [Construction](tests/ConstructionTests.cpp) | Empty-handed start, material cost, invalid and obstructed placements, quarter-turn footprints, stable IDs, paid materials and restored geometry. |
| [Equipment](tests/EquipmentTests.cpp) | Interior constraints, service access, movement, paid recovery, ID allocation after removal, debug funding, snapshot validation and blocked output capacity. |

## Using the core

Create a [Simulation](include/reva/Simulation.h) with empty inventory, no pickups and no active job. Use `addPickup` to register each source once. A successful `gather` moves the whole stack from that ID to `inventory()`. A depleted pickup retains its ID and reports zero. An unknown ID has no stack.

Pass `stoneAxeRecipe()` or an edited copy to `startCraft`. Check the status and use `missing` for the first unavailable ingredient. While work is active, read `craft()` for the reserved inputs, output, duration, progress and blocked flag. The client can call `setBlocked(true)` and `setBlocked(false)` to suspend and resume work.

Use `addTree(id, wood)` for an axe-gated source. It shares the pickup ID space. Call `setAxeEquipped(true)` after crafting, then `gather(id)` to transfer the wood once. An equipped axe remains in inventory and cannot be reserved as an ingredient. Call `setAxeEquipped(false)` to stow it.

Use `checkShell(plan, siteClear)` to preview an experimental [construction plan](include/reva/Construction.h), then `placeShell(plan, siteClear)` to commit it. Coordinates and dimensions are integral centimetres. The host supplies the static site clearance check at command time. The core checks plan validity, overlaps with existing shell footprints and available wood. A successful placement moves its whole-unit wood cost into the shell with a stable ID. Read `shells()` for the permanent plan and paid wood. The placement and material ledger are included in every snapshot.

Use `checkEquipment(plan,siteClear,funding,movingId)` to check a unit's shell-local 25 cm grid position, physical volume, service area, doorway and route from the entrance. `placeEquipment` allocates a new identity and charges wood. `moveEquipment` retains the identity and original paid quantity. `removeEquipment` returns exactly the paid wood, provided available inventory can accept it and preserve pending craft output capacity. Read `equipment()` for the persistent units and `equipmentSpec()` for dimensions, named connection points, service area and cost. Both placement commands accept explicit `BuildFunding::Debug` to keep the material charge at zero. Debug-funded records retain zero paid wood, including after reload or removal. The client owns the temporary debug toggle.

Save with `const auto saved = world.snapshot()` and restore with `reva::Simulation restored(saved)`. Each instance owns its data. `saved.data()` exposes the snapshot record for serialization. Create an untrusted `Simulation::State` and call `Simulation::validateSnapshot` to obtain a restorable snapshot. `matchesSources` checks the IDs, items, original quantities and tool requirements against registered sources. Disk I/O and fractional frame time belong to the Unreal adapter. See the [simulation contract and example](../docs/technical/simulation-architecture.md) for failure cases and command order.

## Clock contract

[SimulationClock](include/reva/SimulationClock.h) starts at zero. The caller supplies whole milliseconds. One second of normal play advances the clock by 1,000 ms. The caller must retain fractional milliseconds across updates. No fixed tick, wall clock or random source is involved.

Call `Simulation::advance` with each interval. Zero is a successful no-op. Negative intervals and clock overflow return false and leave the entire simulation unchanged.
