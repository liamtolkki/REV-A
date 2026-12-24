# Windows build and project checks

M001 was verified on Windows 11 x64 with Unreal Engine 5.9.0 (CL 61469031), Visual Studio Community 18.13.2, MSVC 14.50.35741, Windows SDK 10.0.26100.0 and Unreal's bundled .NET 10.0 SDK. Install the Visual Studio Game development with C++ workload and the matching compiler and SDK. Git for Windows 2.55.0 and Git LFS 3.7.1 were used.

## Build from a checkout

Close the editor first. Run PowerShell from the repository root. Set `UE` to the installation directory containing `Engine`.

```powershell
git lfs install --local
git lfs pull
$UE = Read-Host 'Unreal Engine 5.9 installation directory'
$Project = (Resolve-Path .\RevA\RevA.uproject).Path
$Build = "$UE\Engine\Build\BatchFiles\Build.bat"
& $Build RevAEditor Win64 Development "-Project=$Project" -WaitMutex
if ($LASTEXITCODE -ne 0) { throw 'Editor build failed' }
& $Build RevA Win64 Development "-Project=$Project" -WaitMutex
if ($LASTEXITCODE -ne 0) { throw 'Game build failed' }
```

Both targets compiled and linked for M009. [RevA.Build.cs](../../RevA/Source/RevA/RevA.Build.cs) adds the sibling `Simulation/src` directory to the runtime module and makes `Simulation/include` available to that module. Keep both top-level directories together. No CMake build or prebuilt library is needed for Unreal. Run the [standalone tests](../../Simulation/README.md) separately.

If Live Coding blocks the build, save and close the editor before retrying. The editor build warned about the bundled Fab plugin's missing ToolsetRegistry dependency declaration. Building the game target does not cook or package content. To work interactively, open [RevA.uproject](../../RevA/RevA.uproject) after building the editor target. Generated Visual Studio solutions are optional.

## M009 equipment, construction and opening loop

Run this from the same PowerShell session after the editor build. Each suite starts the default map in a fresh uncooked game client with a fixed 60 Hz timestep, the original spawn, empty inventory and untouched sources. It needs a working graphics device. Omit `-YardScreenshots` to skip captures.

```powershell
$Run = Join-Path (Split-Path $Project) "Saved/Automation/M009-$([guid]::NewGuid())"
$Save = Join-Path $Run 'TestSession.sav'
foreach ($Suite in 'RevA.Crafting', 'RevA.Equipment', 'RevA.LayoutResume', 'RevA.Construction', 'RevA.BuildResume', 'RevA.Persistence', 'RevA.Gathering', 'RevA.Yard') {
    $Report = Join-Path $Run $Suite
    & "$UE\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" $Project -game -windowed -ResX=1280 -ResY=720 -YardScreenshots -UseFixedTimeStep -fps=60 -unattended -RenderOffscreen -nosound -nop4 -NoSplash -NoLiveCoding "-RevATestSavePath=$Save" "-ExecCmds=Automation RunTests $Suite; SoftQuit" "-ReportExportPath=$Report" -stdout
    if ($LASTEXITCODE -ne 0) { throw "Client automation failed ($LASTEXITCODE)" }
    $Result = Get-Content -Raw -LiteralPath "$Report/index.json" -ErrorAction Stop | ConvertFrom-Json
    $Result.tests | Select-Object fullTestPath,state,errors,warnings
    if ($Result.succeeded -ne 1 -or $Result.failed -ne 0) { throw "Expected $Suite to pass" }
}
```

Expect eight passes. Run crafting before equipment, construction and persistence so each fresh process can load the harvested or midway fixture. Run layout resume after equipment and build resume after construction. The isolated test paths keep the player's save slot separate. Captures go to `RevA/Saved/Screenshots/WindowsEditor`. Compare previews, blocked access, debug status and loaded layouts with the [yard guide](test-yard.md).

- [RevA.Crafting.FirstTool](../../RevA/Source/RevA/Private/Tests/RevACraftingTests.cpp) walks the gathering route, attempts an incomplete recipe, checks reservations, blocks work, restores halfway and tests the tree with bare hands and the equipped axe. It checks range, both views, collision, depletion, retries, K/L and restored counts.
- [RevA.Persistence.Resume](../../RevA/Source/RevA/Private/Tests/RevAPersistenceTests.cpp) starts in a new client and loads the halfway, blocked and harvested fixtures with L. It checks reservations, stalled progress, inventory, equipment and depleted resources.
- [RevA.Construction.Place](../../RevA/Source/RevA/Private/Tests/RevAConstructionTests.cpp) rejects empty-handed and blocked placement, adjusts all dimensions and rotation using input, places the shell, replaces its visual model, checks collision and foundation, saves, rewinds and reloads.
- [RevA.BuildResume.FreshClient](../../RevA/Source/RevA/Private/Tests/RevAConstructionTests.cpp) loads the built shell in a fresh process, checks paid materials and identity, then reloads it again to check for duplicate actors.
- [RevA.Equipment.Layout](../../RevA/Source/RevA/Private/Tests/RevAEquipmentTests.cpp) tests keyboard-driven free and paid construction, the supplemental source, rejected service clearance, moving and rotation, model replacement, single material recovery and a workshop converted to storage. It saves and reloads each stage.
- [RevA.LayoutResume.FreshClient](../../RevA/Source/RevA/Private/Tests/RevAEquipmentTests.cpp) opens the debug, workshop, empty and storage fixtures in a separate process. It verifies stable identity and zero recovery from debug-built equipment with debug off.
- [RevA.Gathering.Interaction](../../RevA/Source/RevA/Private/Tests/RevAGatheringTests.cpp) checks obstruction in both views, range, retries, holding E, visible source counts and snapshot recovery.
- [RevA.Yard.Traversal](../../RevA/Source/RevA/Private/Tests/RevAYardTests.cpp) sends keyboard and mouse events to the possessed character and repositions it between stations.

## Simulation automation

After building the editor, run this in the same PowerShell session with a working graphics device. Each run writes a fresh report under the ignored `RevA/Saved/Automation` directory. The editor exits automatically.

```powershell
$Report = Join-Path (Split-Path $Project) "Saved/Automation/M003-$([guid]::NewGuid())"
& "$UE\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" $Project -unattended -RenderOffscreen -nosound -nop4 -NoSplash -NoLiveCoding "-ExecCmds=Automation RunTests RevA.Simulation; SoftQuit" "-ReportExportPath=$Report" -stdout
if ($LASTEXITCODE -ne 0) { throw "Editor automation failed ($LASTEXITCODE)" }
$Result = Get-Content -Raw -LiteralPath "$Report/index.json" -ErrorAction Stop | ConvertFrom-Json
$Result.tests | Select-Object fullTestPath,state,errors,warnings
if ($Result.succeeded -ne 3 -or $Result.failed -ne 0) { throw 'Expected all three simulation tests to pass' }
```

The [Unreal timing and replay tests](../../RevA/Source/RevA/Private/Tests/RevASimulationTests.cpp) create temporary game worlds. Expect `RevA.Simulation.WorldTime`, `RevA.Simulation.Replay` and [RevA.Simulation.Persistence](../../RevA/Source/RevA/Private/Tests/RevAPersistenceTests.cpp) to succeed. The persistence test destroys and creates worlds between disk reloads and checks invalid-save rejection, previous-save recovery and schema 1 compatibility. Inspect `$Report/index.json` and `RevA/Saved/Logs/RevA.log` for failures. The tests need no authored level or player input.

## Offscreen editor check

In the same shell, run the following with a working graphics device.

```powershell
& "$UE\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" $Project -unattended -RenderOffscreen -nosound -nop4 -NoSplash -NoLiveCoding -ExecCmds=CLOSE_SLATE_MAINFRAME -stdout
if ($LASTEXITCODE -ne 0) { throw 'Editor check failed' }
Select-String -Path RevA/Saved/Logs/RevA.log -Pattern 'Engine is initialized|Fatal error|LogExit: Exiting'
git diff --exit-code -- RevA/Config
```

Expect initialization and exit, no fatal errors and unchanged project config. The M001 check passed with offscreen rendering. A separate trial with `-nullrhi -NoShaderCompile` hit a fatal `TNotNull` error after initialization. Use the offscreen command above for this project.

## What belongs in Git

Keep the descriptor, shared configuration, source and authored content. The [yard map](../../RevA/Content/Maps/TestYard.umap) and ten prototype material instances use Git LFS. See [LFS patterns](../../.gitattributes) and [ignored outputs](../../.gitignore). Inspect new assets with `git lfs ls-files` after staging. Keep shared content outside `Content/Developers`.

Android File Server is disabled in the descriptor. Its editor plugin can write a generated token into shared engine config. Keep credentials and local paths out of Git. Review staged configuration before committing.
