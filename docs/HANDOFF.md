# Rev. A developer handoff

**M009 complete** — [the 0.0.2 layout experiment](technical/test-yard.md#install-and-reuse-equipment) supports the workbench and hand press inside a player-built shell, moving and rotating a unit to clear service access, recovering both for the wood paid, and reusing the same shell with a storage rack. The core owns stable IDs, shell-relative plans, paid materials and access validation. Named connections, base transform and physical collision survive a visual model swap. The original 0.0.1 route remains viable, with three additional salvageable wood units on the raised teal landing for normal construction.

In Development, **J** toggles [free construction](technical/test-yard.md#free-construction-debug-mode). It starts off in every new session and keeps all geometry and access checks active. Schema 3 preserves paid and zero-paid structures, positions and the equipment ID counter. Schemas 1 and 2 remain readable. Debug-built equipment yields zero wood when recovered, including after reloading with debug off.

M009 verification on Windows passed both Win64 Development builds, eight fresh game client tests, three editor tests and all nine standalone tests in each of Debug and Release. Unreal test reports contain zero errors or warnings. The existing Fab dependency declaration warning remains in the editor build. Visual captures confirmed blocked and cleared access, a rotated unit, the debug funding indicator and storage in a restored shell. The automated opening first observed the axe at 6,000 simulation ms.

The layout prototypes use 25 cm positioning and quarter turns inside flat shells, with conservative service access checks. The workbench, press and rack are physical layout pieces. They have no production, utility or item-storage behavior yet. Shell demolition, free placement and sloped foundations remain open. The first-time human playtest of the opening remains outstanding.

**M008 complete** — [TestYard](technical/test-yard.md#place-a-shell) now lets the player design and place a flat-ground shell. B opens the preview, X/Y/H cycle dimensions, R rotates the entrance and G confirms. The core owns the plan, stable identity and paid wood. Failed placements leave materials intact. The [shell actor](../RevA/Source/RevA/Private/RevAShell.cpp) maintains independent collision and visual geometry. The [construction test](../RevA/Source/RevA/Private/Tests/RevAConstructionTests.cpp) places a custom 2 × 4 × 3 m shell at 90°, charges all three harvested wood, replaces the model, walks into the interior and reloads the same shell in another client. Schema 2 appends the shell ledger and reads existing schema 1 saves.

M008 verification on Windows passed both Win64 Development builds, six fresh game client tests, three editor tests and all eight standalone tests in each of Debug and Release. Unreal test reports contain zero errors and warnings. The existing Fab dependency declaration warning remains in the editor build. Captures confirmed missing-material and obstructed-site warnings, adjustable preview and entrance, model replacement, accessible interior and a fresh-session restored shell. Recovery tests rejected an unsupported saved shell location and retained a valid backup. The automated first tool time remains 6,000 simulation ms.

Grid-only placement, 90° turns, instantaneous experimental material costs, flat support and primitive panels define this prototype. The interior uses cosmetic daylight fill. Only the original tree provides wood for now, so some dimension combinations exceed available stock. Equipment placement, demolition, material recovery, sloped terrain and free placement remain open. The first-time human playtest of 0.0.1 remains outstanding. M008 preserves the automated empty-handed-to-axe loop.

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

Close the editor to release Live Coding. Follow the [Windows build and automation guide](technical/build.md) to fetch LFS assets, build both targets and run `RevA.Crafting`, `RevA.Equipment`, `RevA.LayoutResume`, `RevA.Construction`, `RevA.BuildResume`, `RevA.Persistence`, `RevA.Gathering` and `RevA.Yard` in separate fresh game clients. Run crafting before equipment, construction and persistence. Run layout resume after equipment and build resume after construction. Pass the same isolated test save path to all clients. The [gathering test](../RevA/Source/RevA/Private/Tests/RevAGatheringTests.cpp) checks blocked and out-of-range attempts, both camera modes, walking while holding E, retries and restoration before and after depletion.

For a manual check, press Play from the default Player Start. Open crafting with C and try F before gathering. Collect the stone with E, walk forward with W and gather each remaining stack. Expect one stone, two sticks and two fiber. Press F with the recipe open. Press K midway, stop Play, restart and press L. Watch the remaining work complete. Approach the tree to the right and try E with bare hands. Press 1 to equip the axe, then E to harvest. Check for one spare stick, one axe, three wood and a stump. Switch views with V. Save, restart Play and load again to verify the stump and inventory. A new session starts empty until loaded.

Continue with B in an open part of the yard. The preview follows the character's forward position on the grid. Try G against the barrier to check rejection. Choose affordable dimensions with X/Y/H, rotate the doorway with R and place the shell on flat ground with G. Walk through the entrance. Save, restart Play and load to check that dimensions, rotation, identity, collision and paid wood return together.

For the layout experiment gather the additional timber from the raised landing, build a 4 × 4 × 3 m shell and enter it. Use N/T/R/G to install a bench and press. Try a layout with obstructed service clearance, then face a unit and press M to reposition it. U recovers paid units. Replace both with a rack inside the same shell and reload. For rapid layout checks, use J to toggle free construction and verify recovery of any free unit returns zero wood.

Run `RevA.Simulation` separately in the editor. The [Unreal replay](../RevA/Source/RevA/Private/Tests/RevASimulationTests.cpp) compares the world subsystem against a separate core instance. The world time test checks isolation, pause and fractional milliseconds across snapshots. The persistence test checks complete state and failure recovery. All three use temporary game worlds.

Run the [CMake and CTest commands](../Simulation/README.md) from the repository root. The [replay](../Simulation/tests/ReplayTests.cpp) starts empty, rejects a duplicate pickup and a craft without fiber, then reserves ingredients and restores a job halfway through. A one-second stall leaves progress intact. The fixed scenario produces one axe and one spare stick at 5,300 ms. All four update schedules agree. See the [state and timing contract](technical/simulation-architecture.md).

## Next proposed milestone — M010

Begin 0.0.3 with an accessible, finite ore deposit and a deterministic manual extraction workflow. Follow [resource extraction](industry/resource-extraction.md) and [material processing](industry/material-processing.md). Keep grade, remaining reserve, extracted stock and residual material auditable in the standalone core. Prototype a small batch process with explicitly measured inputs, usable metal and a residual stream, using an existing equipment connection or a dedicated processor if the layout warrants it. Check missing inputs, blocked output, save/reload during work and exhausted deposits. Preserve existing layout saves and the empty-handed route. Defer powered operation and automated logistics to their later checkpoints.

## Later industrial experiment — the slag yard

Start with a mill, an empty 40 t yard, a cement works and road construction. Assume compatible processed slag and zero processing losses for this test. The mill produces 10 t/h. Cement takes 6 t/h and roads take 2 t/h.

1. Confirm the initial forecast is 20 hours until full. After five hours the yard contains 10 t.
2. End road work. Net inflow rises to 4 t/h. The remaining 30 t lasts 7.5 hours. With no intervention the yard fills at hour 12.5.
3. In a separate run start a 4 t/h export at hour five. Check the yard holds 10 t while all routes work. Close the export route and inspect the revised forecast.
4. Add a failed pump at the cement works. Can the player trace reduced demand to a regulator revision, dispatch a technician and avoid a second work order from an automated service?

Check that each tonne has one destination. Compare normal speed, fast-forward and save/reload. Ask whether the player can explain a stoppage and choose between storage, freight and throttling. Use the results to decide facility granularity and time controls.
