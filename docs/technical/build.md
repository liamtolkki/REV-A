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

Both targets compiled and linked. The editor build warned about the bundled Fab plugin's missing ToolsetRegistry dependency declaration. Building the game target does not cook or package content. To work interactively, open [RevA.uproject](../../RevA/RevA.uproject) after building the editor target. Generated Visual Studio solutions are optional.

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

Keep the descriptor, shared configuration, source and authored content. The blank project uses the engine's OpenWorld template and has no project assets yet. See [LFS patterns](../../.gitattributes) and [ignored outputs](../../.gitignore). Inspect new assets with `git lfs ls-files` after staging. Keep shared content outside `Content/Developers`.

Android File Server is disabled in the descriptor. Its editor plugin can write a generated token into shared engine config. Keep credentials and local paths out of Git. Review staged configuration before committing.
