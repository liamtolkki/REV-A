# Rev. A developer handoff

**M004 complete** — [TestYard](technical/test-yard.md) is the default editor and game map. The character starts empty-handed, walks, sprints, jumps and switches between third and first person. The Win64 Development editor and game targets built successfully. The client traversal test, both Unreal simulation tests and all five standalone tests in Debug and Release passed.

**M003 complete** — the [Unreal world subsystem](../RevA/Source/RevA/Private/RevASimulationSubsystem.h) owns a standalone simulation per game or Play In Editor world. The Win64 Development editor and game targets compiled and linked. Both offscreen automation tests passed with zero reported errors or warnings. All five standalone tests passed in Debug and Release.

**M002 complete** — the [standalone C++20 simulation](../Simulation/README.md) supports whole item counts, gathering, timed crafting, blocking, resuming and in-memory snapshots. All five CTest tests passed in Debug and Release on Windows, including a separate MSVC build with warnings treated as errors.

**M001 complete** — the [Unreal project](../RevA/RevA.uproject) uses Unreal Engine 5.9.0 on Windows. The map and material instances are tracked in Git LFS. There is no packaged build yet.

Read the [vision](vision.md), [principles](design-principles.md), [decisions](decisions/README.md) and [roadmap](roadmap.md). The empty-handed opening is accepted. The axe recipe and timing remain proposals. See [open questions](open-questions.md) and the [full index](README.md).

## Reproduce the prototype

Close the editor to release Live Coding. Follow the [Windows build and automation guide](technical/build.md) to fetch LFS assets, build both targets and run `RevA.Yard` in a fresh game client. In the editor, press Play from the default Player Start. Walk with WASD, look with the mouse, hold Left Shift to sprint, jump with Space and press V to change views.

Run `RevA.Simulation` separately in the editor. The [Unreal replay](../RevA/Source/RevA/Private/Tests/RevASimulationTests.cpp) compares the world subsystem against a separate core instance. The world time test checks isolation, pause and fractional milliseconds across snapshots. Both use temporary game worlds.

Run the [CMake and CTest commands](../Simulation/README.md) from the repository root. The [replay](../Simulation/tests/ReplayTests.cpp) starts empty, rejects a duplicate pickup and a craft without fiber, then reserves ingredients and restores a job halfway through. A one-second stall leaves progress intact. The fixed scenario produces one axe and one spare stick at 5,300 ms. All four update schedules agree. See the [state and timing contract](technical/simulation-architecture.md). Saves currently live only in memory.

## Next proposed milestone — M005

Place loose stones, sticks and fiber within walking distance. Register stable IDs with the [world subsystem](technical/simulation-architecture.md) and show the player available actions and held quantities. Check range and obstruction in both views, then verify a depleted pickup cannot be gathered twice. The yard's two-metre mark is a test reference. Interaction range and camera preference remain open. The character has no inventory of its own.

## Later industrial experiment — the slag yard

Start with a mill, an empty 40 t yard, a cement works and road construction. Assume compatible processed slag and zero processing losses for this test. The mill produces 10 t/h. Cement takes 6 t/h and roads take 2 t/h.

1. Confirm the initial forecast is 20 hours until full. After five hours the yard contains 10 t.
2. End road work. Net inflow rises to 4 t/h. The remaining 30 t lasts 7.5 hours. With no intervention the yard fills at hour 12.5.
3. In a separate run start a 4 t/h export at hour five. Check the yard holds 10 t while all routes work. Close the export route and inspect the revised forecast.
4. Add a failed pump at the cement works. Can the player trace reduced demand to a regulator revision, dispatch a technician and avoid a second work order from an automated service?

Check that each tonne has one destination. Compare normal speed, fast-forward and save/reload. Ask whether the player can explain a stoppage and choose between storage, freight and throttling. Use the results to decide facility granularity and time controls.
