# Rev. A developer handoff

**M006 complete** — [TestYard](technical/test-yard.md) now supports the full opening from empty hands through timed crafting to wood. The core owns the axe, tree yield and depletion. The [HUD](../RevA/Source/RevA/Private/RevAHUD.cpp) shows missing ingredients, reservations, elapsed work and equipment. The [first tool test](../RevA/Source/RevA/Private/Tests/RevACraftingTests.cpp) restores halfway, checks a stalled job, rejects bare hands and verifies a harvested tree stays depleted after restoration.

M006 verification on Windows covered both Win64 Development builds, three game client tests, two editor tests and six standalone tests in each of Debug and Release. The fixed 60 Hz client first observed a completed axe about six simulation seconds into the scripted run. The four-second recipe, two-metre reach and three wood per tree remain experimental. Saves are in memory only.

**M005 complete** — [TestYard](technical/test-yard.md) has a stone, two sticks and a plant yielding two units of fiber. Press E once per stack. The [HUD](../RevA/Source/RevA/Private/RevAHUD.cpp) shows the nearest eligible target, the action or distance and the three available quantities. Gathering and restoring a snapshot refresh [pickup visibility](../RevA/Source/RevA/Private/RevAPickup.cpp) from the shared simulation.

M005 verification passed on Windows with both Win64 Development builds, two game client tests, two editor tests and five standalone tests in each of Debug and Release. The client captures showed the gathering prompt, distance hint, receipt and final counts.

**M004 complete** — [TestYard](technical/test-yard.md) is the default editor and game map. The character starts empty-handed, walks, sprints, jumps and switches between third and first person. The Win64 Development editor and game targets built successfully. The client traversal test, both Unreal simulation tests and all five standalone tests in Debug and Release passed.

**M003 complete** — the [Unreal world subsystem](../RevA/Source/RevA/Private/RevASimulationSubsystem.h) owns a standalone simulation per game or Play In Editor world. The Win64 Development editor and game targets compiled and linked. Both offscreen automation tests passed with zero reported errors or warnings. All five standalone tests passed in Debug and Release.

**M002 complete** — the [standalone C++20 simulation](../Simulation/README.md) supports whole item counts, gathering, timed crafting, blocking, resuming and in-memory snapshots. All five CTest tests passed in Debug and Release on Windows, including a separate MSVC build with warnings treated as errors.

**M001 complete** — the [Unreal project](../RevA/RevA.uproject) uses Unreal Engine 5.9.0 on Windows. The map and material instances are tracked in Git LFS. There is no packaged build yet.

Read the [vision](vision.md), [principles](design-principles.md), [decisions](decisions/README.md) and [roadmap](roadmap.md). The empty-handed opening is accepted. The axe recipe and timing remain proposals. See [open questions](open-questions.md) and the [full index](README.md).

## Reproduce the prototype

Close the editor to release Live Coding. Follow the [Windows build and automation guide](technical/build.md) to fetch LFS assets, build both targets and run `RevA.Crafting`, `RevA.Gathering` and `RevA.Yard` in separate fresh game clients. The [gathering test](../RevA/Source/RevA/Private/Tests/RevAGatheringTests.cpp) checks blocked and out-of-range attempts, both camera modes, walking while holding E, retries and restoration before and after depletion.

For a manual check, press Play from the default Player Start. Open crafting with C and try F before gathering. Collect the stone with E, walk forward with W and gather each remaining stack. Expect one stone, two sticks and two fiber. Press F with the recipe open. After four seconds, approach the tree to the right and try E with bare hands. Press 1 to equip the axe, then E to harvest. Check for one spare stick, one axe, three wood and a stump. Switch views with V. Restart play to reset the yard.

Run `RevA.Simulation` separately in the editor. The [Unreal replay](../RevA/Source/RevA/Private/Tests/RevASimulationTests.cpp) compares the world subsystem against a separate core instance. The world time test checks isolation, pause and fractional milliseconds across snapshots. Both use temporary game worlds.

Run the [CMake and CTest commands](../Simulation/README.md) from the repository root. The [replay](../Simulation/tests/ReplayTests.cpp) starts empty, rejects a duplicate pickup and a craft without fiber, then reserves ingredients and restores a job halfway through. A one-second stall leaves progress intact. The fixed scenario produces one axe and one spare stick at 5,300 ms. All four update schedules agree. See the [state and timing contract](technical/simulation-architecture.md). Saves currently live only in memory.

## Next proposed milestone — M007

Add a versioned disk save and player-facing save and load controls. Exercise loading into a fresh session halfway through the job, while blocked and after harvest. Preserve the [simulation state and fractional frame time](technical/simulation-architecture.md), reconcile placed sources by ID and reject invalid data without changing live state. Check that reloading never duplicates an axe or wood. Run the [0.0.1 checks](roadmap.md) with a first-time player and record time to first tool and unclear prompts.

## Later industrial experiment — the slag yard

Start with a mill, an empty 40 t yard, a cement works and road construction. Assume compatible processed slag and zero processing losses for this test. The mill produces 10 t/h. Cement takes 6 t/h and roads take 2 t/h.

1. Confirm the initial forecast is 20 hours until full. After five hours the yard contains 10 t.
2. End road work. Net inflow rises to 4 t/h. The remaining 30 t lasts 7.5 hours. With no intervention the yard fills at hour 12.5.
3. In a separate run start a 4 t/h export at hour five. Check the yard holds 10 t while all routes work. Close the export route and inspect the revised forecast.
4. Add a failed pump at the cement works. Can the player trace reduced demand to a regulator revision, dispatch a technician and avoid a second work order from an automated service?

Check that each tonne has one destination. Compare normal speed, fast-forward and save/reload. Ask whether the player can explain a stoppage and choose between storage, freight and throttling. Use the results to decide facility granularity and time controls.
