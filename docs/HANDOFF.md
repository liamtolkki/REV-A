# Rev. A developer handoff

**M007 complete** — [versioned disk persistence](technical/simulation-architecture.md#m007--disk-persistence) restores the core and the fractional millisecond across sessions. Use K to save and L to load. The manual slot keeps a previous valid backup. Loading reconciles sources by ID and refreshes their visibility and collision. Invalid data without a readable backup leaves live state unchanged.

M007 verification on Windows passed both Win64 Development builds, all four game client tests, all three editor tests and all seven standalone tests in both Debug and Release. The Unreal test reports contain zero errors or warnings. The existing Fab plugin dependency declaration warning remains in the editor build.

The [persistence tests](../RevA/Source/RevA/Private/Tests/RevAPersistenceTests.cpp) exercise halfway, stalled and harvested saves in fresh worlds and a separate game process. The full 0.0.1 scripted run checks missing ingredients, reservations, one axe, one spare stick, three wood and depleted sources. The fixed 60 Hz input sequence first observes the axe at 6,000 simulation ms. Visual review confirmed the saved and loaded receipts, reserved counts, blocked progress, equipped axe and stump. K and L avoid Unreal's default function-key debug bindings. A first-time human playtest remains open, including prompt clarity and time to first tool. Position, camera, multiple slots, automatic saving, schema migration and simultaneous writers remain outside this prototype.

**M006 complete** — [TestYard](technical/test-yard.md) now supports the full opening from empty hands through timed crafting to wood. The core owns the axe, tree yield and depletion. The [HUD](../RevA/Source/RevA/Private/RevAHUD.cpp) shows missing ingredients, reservations, elapsed work and equipment. The [first tool test](../RevA/Source/RevA/Private/Tests/RevACraftingTests.cpp) restores halfway, checks a stalled job, rejects bare hands and verifies a harvested tree stays depleted after restoration.

M006 verification on Windows covered both Win64 Development builds, three game client tests, two editor tests and six standalone tests in each of Debug and Release. The fixed 60 Hz client first observed a completed axe about six simulation seconds into the scripted run. The four-second recipe, two-metre reach and three wood per tree remain experimental. M006 used in-memory snapshots.

**M005 complete** — [TestYard](technical/test-yard.md) has a stone, two sticks and a plant yielding two units of fiber. Press E once per stack. The [HUD](../RevA/Source/RevA/Private/RevAHUD.cpp) shows the nearest eligible target, the action or distance and the three available quantities. Gathering and restoring a snapshot refresh [pickup visibility](../RevA/Source/RevA/Private/RevAPickup.cpp) from the shared simulation.

M005 verification passed on Windows with both Win64 Development builds, two game client tests, two editor tests and five standalone tests in each of Debug and Release. The client captures showed the gathering prompt, distance hint, receipt and final counts.

**M004 complete** — [TestYard](technical/test-yard.md) is the default editor and game map. The character starts empty-handed, walks, sprints, jumps and switches between third and first person. The Win64 Development editor and game targets built successfully. The client traversal test, both Unreal simulation tests and all five standalone tests in Debug and Release passed.

**M003 complete** — the [Unreal world subsystem](../RevA/Source/RevA/Private/RevASimulationSubsystem.h) owns a standalone simulation per game or Play In Editor world. The Win64 Development editor and game targets compiled and linked. Both offscreen automation tests passed with zero reported errors or warnings. All five standalone tests passed in Debug and Release.

**M002 complete** — the [standalone C++20 simulation](../Simulation/README.md) supports whole item counts, gathering, timed crafting, blocking, resuming and in-memory snapshots. All five CTest tests passed in Debug and Release on Windows, including a separate MSVC build with warnings treated as errors.

**M001 complete** — the [Unreal project](../RevA/RevA.uproject) uses Unreal Engine 5.9.0 on Windows. The map and material instances are tracked in Git LFS. There is no packaged build yet.

Read the [vision](vision.md), [principles](design-principles.md), [decisions](decisions/README.md) and [roadmap](roadmap.md). The empty-handed opening is accepted. The axe recipe and timing remain proposals. See [open questions](open-questions.md) and the [full index](README.md).

## Reproduce the prototype

Close the editor to release Live Coding. Follow the [Windows build and automation guide](technical/build.md) to fetch LFS assets, build both targets and run `RevA.Crafting`, `RevA.Persistence`, `RevA.Gathering` and `RevA.Yard` in separate fresh game clients. Run crafting before persistence and pass the same isolated test save path. The [gathering test](../RevA/Source/RevA/Private/Tests/RevAGatheringTests.cpp) checks blocked and out-of-range attempts, both camera modes, walking while holding E, retries and restoration before and after depletion.

For a manual check, press Play from the default Player Start. Open crafting with C and try F before gathering. Collect the stone with E, walk forward with W and gather each remaining stack. Expect one stone, two sticks and two fiber. Press F with the recipe open. Press K midway, stop Play, restart and press L. Watch the remaining work complete. Approach the tree to the right and try E with bare hands. Press 1 to equip the axe, then E to harvest. Check for one spare stick, one axe, three wood and a stump. Switch views with V. Save, restart Play and load again to verify the stump and inventory. A new session starts empty until loaded.

Run `RevA.Simulation` separately in the editor. The [Unreal replay](../RevA/Source/RevA/Private/Tests/RevASimulationTests.cpp) compares the world subsystem against a separate core instance. The world time test checks isolation, pause and fractional milliseconds across snapshots. The persistence test checks complete state and failure recovery. All three use temporary game worlds.

Run the [CMake and CTest commands](../Simulation/README.md) from the repository root. The [replay](../Simulation/tests/ReplayTests.cpp) starts empty, rejects a duplicate pickup and a craft without fiber, then reserves ingredients and restores a job halfway through. A one-second stall leaves progress intact. The fixed scenario produces one axe and one spare stick at 5,300 ms. All four update schedules agree. See the [state and timing contract](technical/simulation-architecture.md).

## Next proposed milestone — M008

Begin 0.0.2 with a player-placeable shell on the flat yard. Follow [construction](gameplay/construction.md) and the [asset standards](technical/asset-standards.md). Preview dimensions, orientation, foundation and obstructed placement. Keep placement identity and material costs authoritative in the core, and extend the save schema to persist placement. Verify an invalid placement consumes no materials, successful placement survives fresh-session reload and replacing its model preserves its footprint and origin. Keep the empty-handed start viable and record first-time player feedback on 0.0.1 before tuning its prompts or recipe.

## Later industrial experiment — the slag yard

Start with a mill, an empty 40 t yard, a cement works and road construction. Assume compatible processed slag and zero processing losses for this test. The mill produces 10 t/h. Cement takes 6 t/h and roads take 2 t/h.

1. Confirm the initial forecast is 20 hours until full. After five hours the yard contains 10 t.
2. End road work. Net inflow rises to 4 t/h. The remaining 30 t lasts 7.5 hours. With no intervention the yard fills at hour 12.5.
3. In a separate run start a 4 t/h export at hour five. Check the yard holds 10 t while all routes work. Close the export route and inspect the revised forecast.
4. Add a failed pump at the cement works. Can the player trace reduced demand to a regulator revision, dispatch a technician and avoid a second work order from an automated service?

Check that each tonne has one destination. Compare normal speed, fast-forward and save/reload. Ask whether the player can explain a stoppage and choose between storage, freight and throttling. Use the results to decide facility granularity and time controls.
