# Simulation architecture

**Accepted boundary** — [Decision 0003](../decisions/0003-unreal-and-simulation.md) separates the Unreal client from the standalone C++ simulation.

**Proposed internals**

Share immutable specifications by manufacturer, part and revision. Store location, load, wear, controller memory and faults on individual units. Represent shipments and jobs with identities so transfers and retries can be reconciled.

Keep simulation independent of camera detail. Compare aggregated and detailed runs for mass, energy, outage order and pending jobs. Preserve random state and scheduled events through saves. The long-term storage format remains open. M007 establishes a versioned prototype format.

## M002 — standalone simulation core

**Implemented** — the [standalone library and tests](../../Simulation/README.md) cover an empty inventory, loose pickups, one timed job, an externally controlled stall and in-memory snapshots. The [public API](../../Simulation/include/reva/Simulation.h) uses no engine types. The host owns the command sequence. The simulation owns the resulting state.

### Material accounting

- [Inventory](../../Simulation/include/reva/Inventory.h) counts whole units per item. Transfers require positive signed 64-bit quantities. Unknown items, overdraws and overflow fail without changing stock. There is no gameplay weight or slot limit.
- Each pickup has a host-assigned unsigned 64-bit ID. Registration rejects duplicate IDs and invalid stacks. Gathering an unknown or depleted pickup returns a distinct reason. A successful gather leaves the source at zero, including after restoration.
- Starting a job checks the recipe, available ingredients and space for its output before changing inventory. Invalid recipes, busy jobs, missing ingredients and insufficient output space leave state unchanged. Repeated input lines reserve their sum. Editing the recipe later cannot change an active job.
- Reserved units leave available stock at start. A blocked job keeps its reservation and progress. Gathering must leave room for the pending output. Completion consumes the reservation and deposits one output stack exactly once. The prototype recipe has no additional waste or byproducts.

### Time and replay

The host advances whole milliseconds, retaining any fractional remainder between frames. Split updates at command times. Advance to the timestamp first, including any completion at that instant, then apply commands in call order. A long step advances the entire world interval and caps progress at the job duration. Stalls affect only job progress. No random inputs or wall clock are used.

The [replay test](../../Simulation/tests/ReplayTests.cpp) uses a provisional recipe of one stone, one stick and two plant fibers for one axe in four seconds. Quantities and duration are adjustable.

| World time | Action and expected result |
| --- | --- |
| 0 ms | Start empty. Gather one stone. A retry reports depletion. |
| 100 ms | Gather two sticks. A craft attempt reports missing plant fiber and reserves nothing. |
| 300 ms | Gather two fibers and start work. One spare stick remains available. |
| 2,300 ms | Save halfway through. Block the job for one second. |
| 2,800 ms | Restore a blocked snapshot in the reload run. Progress remains at two seconds until unblocked at 3,300 ms. |
| 5,299 ms | No axe yet. One millisecond of work remains. |
| 5,300 ms | The job finishes with one axe and one spare stick. All three sources are depleted. |
| 10,000 ms | Further advances and restoration produce no extra output. |

The test compares the full clock, source map, available stock and job state at six checkpoints against a run without reloads. Update intervals are capped at 1, 17, 333 or 10,000 ms. Snapshots own independent copies.

## M003 — Unreal integration

**Implemented** — Unreal Build Tool compiles the core directly into the RevA runtime module. Each Game or Play In Editor world owns one [URevASimulationSubsystem](../../RevA/Source/RevA/Private/RevASimulationSubsystem.h). Editor and preview worlds do not create one. New worlds start empty. Level changes require explicit state transfer if progress should survive.

From C++ in the RevA module, obtain the subsystem with `World->GetSubsystem<URevASimulationSubsystem>()` and check for null. Call `AddPickup`, `Gather`, `StartCraft` and `SetBlocked` on the game thread. Commands execute immediately at the most recent simulation time, in call order. Read the core through `GetSimulation()` for presentation. Actors should keep a stable pickup ID and query the core for the remaining count.

The [tick implementation](../../RevA/Source/RevA/Private/RevASimulationSubsystem.cpp) converts Unreal game seconds to whole milliseconds and carries the fractional remainder into the next frame. A paused world stops ticking. A blocked craft still advances world time. Negative, non-finite or unrepresentable deltas leave state unchanged. The adapter does not sample wall time or generate random values.

Use `SaveSnapshot` and `RestoreSnapshot` at the Unreal boundary. They capture the core and the fractional millisecond together. Restore rejects a non-finite remainder or a value outside [0, 1) ms. Disk persistence uses the same snapshot boundary.

The [automation tests](../../RevA/Source/RevA/Private/Tests/RevASimulationTests.cpp) check tick dispatch, pause, isolated worlds and fractional saves. The replay drives the adapter with half-millisecond frames and compares full core snapshots against a separate simulation taking one integer step per interval. It restores halfway, while blocked and after completion. See the [test commands](build.md).

## M005 — gathering in the test yard

Each [placed pickup](../../RevA/Source/RevA/Private/RevAPickup.h) supplies a positive, unique source ID and an initial stack at world start. Invalid or duplicate registrations log an error and hide the rejected actor. The [yard guide](test-yard.md) lists the fixture and the physical selection rules. Placement is fixed, with no random inputs.

The [HUD](../../RevA/Source/RevA/Private/RevAHUD.cpp) reads available counts from the core and queries the nearest eligible source for its prompt. The character reruns the same query on the E press before calling `Gather`. Holding the key cannot repeat the action. The subsystem notifies the actors after successful transfers and snapshot restores. They reread the source quantities, so depleted props disappear and an earlier snapshot can bring them back. The HUD receipt is temporary presentation state.

## M006 — crafting, equipment and trees

The character sends the subsystem's `GetAxeRecipe()` to `StartCraft` on F while the recipe is open. The HUD reads reserved inputs, elapsed work, duration and the blocked flag from the active job. Opening the recipe, walking and switching camera do not pause game time. The job survives an in-memory restore independently of the panel.

`SetAxeEquipped(true)` requires a completed axe in inventory. The equipment flag refers to one counted axe. A recipe cannot reserve the last equipped axe. Stowing releases that restriction. The character reads equipment on tick and the HUD reads it at draw time.

`AddTree` registers a positive whole wood yield and an axe requirement under a unique pickup ID. `Gather` checks the source and equipment in the core, so even a direct request with a stowed axe returns `RequiresAxe`. A successful harvest transfers the entire yield immediately, leaves the tool intact and sets the source to zero. There is no random yield, wear, regrowth or secondary output. The stump is cosmetic. Failed transfers leave all stock and pending job capacity intact.

Snapshots include equipment, source requirements and remaining quantities. Restoring the source refreshes the trunk's collision and visibility together. Position, camera, recipe panel and transient messages are client state outside the snapshot. The [client test](../../RevA/Source/RevA/Private/Tests/RevACraftingTests.cpp) exercises the input path and the [core test](../../Simulation/tests/HarvestingTests.cpp) compares snapshots before and after harvest.

The yard query scans four source actors. Measure representative workloads before choosing a spatial index for larger worlds.

## M007 — disk persistence

**Implemented.** [The save file adapter](../../RevA/Source/RevA/Private/RevASaveFile.cpp) writes the current snapshot synchronously on the game thread. Each map has a single manual save under `Saved/SaveGames`, using the map name with the Play In Editor prefix removed. K saves and L loads. No wall-clock time accrues between sessions.

Schema 1 introduced a little-endian binary format on Win64. The 12-byte header contains the four bytes `REVA`, a 32-bit version and a 32-bit CRC of the payload. The payload contains elapsed signed 64-bit milliseconds, a double fractional remainder in [0, 1), five signed 64-bit inventory counts in item-enum order, equipment and active-job flags, then any job's reserved counts, output item and quantity, duration, progress and blocked flag. A 32-bit source count precedes records in ascending ID order. Each record contains a 64-bit ID, 8-bit item, signed 64-bit remaining and original quantities and an 8-bit axe requirement. Flags use one byte, either zero or one. Versions 1 through 3 fix the current five item identifiers.

Reads are bounded to 1 MiB and 10,000 sources as defensive parser limits for this small format. They reject unknown versions, checksum errors, missing or trailing bytes, invalid item/count fields, repeated IDs and invalid flags or timing. The standalone `validateSnapshot` checks full-or-depleted sources, equipment ownership, nonempty reservations, progress below duration and available capacity for job output. The disk adapter requires the saved source definitions to match the live registered IDs, original quantities, items and tool requirements exactly. A changed source definition or malformed record is rejected before presentation or simulation state changes. CRC detects accidental corruption. Save files are local and unauthenticated, and the generic core cannot establish the provenance of an arbitrary edited inventory with a recomputed checksum.

Saving writes and flushes a temporary file, reads it back and compares the entire snapshot. A readable primary is moved to the backup before the temporary file is promoted. A corrupt primary can be replaced without overwriting the readable backup. Loading tries the primary first, then the backup. Failed reads leave live state unchanged and successful reads replace the entire snapshot once, broadcasting pickup changes so actors refresh visibility and collision. Interrupted promotion can leave the previous save in the backup. An uncommitted temporary file is ignored. Concurrent writes from separate sessions to the same slot and power-loss guarantees are outside this prototype.

Position, camera and transient UI remain outside the save. Fresh sessions start at Player Start. Loading an older standing tree while the player occupies its former footprint can require walking away. The simulation's blocked flag is persisted, but only automation currently changes it. See the [persistence tests](../../RevA/Source/RevA/Private/Tests/RevAPersistenceTests.cpp) for fresh-world reload, fractional time, stalled jobs, corruption and backup recovery.

## M008 — construction

**Implemented.** The [standalone placement API](../../Simulation/include/reva/Construction.h) owns shell geometry, material cost and mechanical identity. A plan uses integer centimetres, a base-centred origin at Z = 0, local +X entrance, local Y width and local X depth. Coordinates align to a one-metre grid. Width and depth cycle through 200, 300 and 400 cm, height through 200 and 300 cm, and orientation through four quarter turns around Z. Odd quarter turns exchange the world X and Y extents. Footprints may touch at an edge and may not intersect. The experimental cost is the ceiling of the summed width, depth and height in metres divided by three. The default 3 × 2 × 2 m shell charges three whole wood units.

`checkShell` checks plan validity, the host's site-clearance observation, other shell footprints and available wood. `placeShell` repeats those checks, takes wood from available inventory and records the paid wood in a single new shell. IDs begin at 1 and increase with each shell in a run. With no demolition in this experiment, the next identity is derived from the greatest existing ID. A failure leaves all stock, job reservations and shell records intact. Placement is instantaneous at the current simulation timestamp. There are no random inputs or unaccounted waste streams.

The [world adapter](../../RevA/Source/RevA/Private/RevASimulationSubsystem.cpp) checks an inset volume against blocking yard geometry and the player, and traces the centre and four inset corners to the horizontal deck at Z = 0. It reserves a metre around Player Start and half a metre around live pickups and the tree or stump. It ignores shell actors during clearance and instead uses the core's canonical footprints. The [player preview](../../RevA/Source/RevA/Private/RevACharacter.cpp) snaps its centre 4.5 m ahead of the pawn and presents foundation, volume, entrance and clearance in development builds. The player may adjust dimensions and orientation, then confirm with G. The command recalculates clearance from current state.

The [shell actor](../../RevA/Source/RevA/Private/RevAShell.cpp) is regenerated from the ID and plan. Foundation and roof are 8 cm thick, side and rear walls are 10 cm thick, and the front has a 120 cm wide opening. Independent box collision components define permanent bounds. A replacement board model uses the same physical parts and base transform. A cosmetic daylight fill makes the interior legible while the prototype has no simulated lighting or power. On restore the adapter removes obsolete actors and spawns or retains one presentation actor per shell ID. The saved plan is checked against the authored yard and sources before state replacement, with backup fallback. The player, a transient obstacle, is ignored during load validation and relocated to Player Start if a restored wall intersects the capsule.

Schema 2 appended a 32-bit shell count and ascending-ID records to the schema 1 payload. A record contains a 64-bit ID, five signed 32-bit values for centre X/Y, width, depth and height, an 8-bit quarter turn, and a signed 64-bit paid wood quantity. The parser rejects repeated IDs and bounds the count to 10,000 as a defensive limit. Core validation rejects nonconsecutive IDs, invalid plans, incorrect paid wood and overlapping footprints. Schema 1 is accepted with an empty shell map. The file size limit remains 1 MiB.

The core checks current shells by a linear scan and compares all footprint pairs on import. The adapter queries the small yard directly. These are prototype algorithms. Measure representative construction workloads before selecting larger-world limits or a spatial index.

## M009 — equipment layouts and debug funding

**Implemented.** [Equipment specifications and plans](../../Simulation/include/reva/Construction.h) define three inert prototype units. All use a base centre on the shell floor at Z = 8 cm, local +X for the service face, local Y for width, and named connections in centimetres relative to the base. The equipment plan stores its shell ID, kind, local X/Y on a 25 cm grid and local quarter turn. World pose combines the shell's transform and the equipment's relative plan. Costs are one whole wood per unit in this experiment.

| Unit | Width × depth × height (cm) | Connection names |
| --- | --- | --- |
| Workbench | 100 × 60 × 100 | Input, Output |
| Hand press | 80 × 80 × 140 | Input, Output |
| Storage rack | 100 × 50 × 160 | Load, Unload |

The [layout check](../../Simulation/src/Equipment.cpp) keeps physical and one-metre-deep service rectangles inside the shell's 10 cm wall inset and below its roof. The service zone is at least 100 cm wide. Physical bodies cannot intersect another body or another service rectangle, or the 1 m entrance apron. Service zones may share clear floor. A four-neighbour search of 25 cm grid centres from the entrance checks reach to every service area with 36 cm capsule radius clearance from walls and inflated physical footprints. This finite conservative grid uses the existing 2–4 m shell dimensions. The host checks the current pawn against the target volume. Preview status and commit share the core validation. A move excludes only its own original footprint and rechecks the proposed layout while retaining identity and the paid material record.

Placement and removal take effect synchronously at the current simulation time. A successful paid installation withdraws one wood and records the paid amount against an increasing equipment ID. Removal returns exactly that amount once, preserving capacity for pending craft output. Missing units, invalid plans, unavailable materials, obstructed access and insufficient refund capacity leave state unchanged. Debug funding explicitly charges zero; the free unit records zero for later recovery. Moving is free regardless of funding. There is no randomness, wear, production or simulated utility connection yet.

The [equipment actor](../../RevA/Source/RevA/Private/RevAEquipment.cpp) uses one canonical blocking physical box, lightweight visual parts and named connection markers. Rebuilding its model preserves collision, origin and connection transforms. The subsystem reconciles actors by ID after moves, removal and restoration, and ignores old equipment visuals during saved shell site validation. Candidate equipment geometry is revalidated in the core. The player is transient, so a load can restore a formerly occupied spot and move the character to Player Start if necessary.

Schema 3 retains the schema 1 and 2 prefixes and appends the last allocated 64-bit equipment ID, a 32-bit count and records in ascending ID order. Each record contains a 64-bit equipment ID, 64-bit shell ID, 8-bit kind, two signed 32-bit local coordinates, an 8-bit quarter turn and signed 64-bit paid wood. The reader limits records to 10,000 for defensive parsing inside the existing 1 MiB limit, rejects duplicated, unknown or invalid equipment records, and checks every saved layout. The last ID is retained after removal so a new unit cannot reuse a deleted identity in the same timeline. Shell and unit paid quantities can be zero only in schema 3 records (debug funding), or equal the corresponding material cost. Schema 1 and 2 load with no equipment and start with ID zero. The known supplemental TestYard source 50 is introduced at its full source quantity for older saves that lack it. It registers on the existing raised landing, whose geometry already excludes shell placement. Existing source definitions must match and their saved quantities are restored. New saves always use schema 3.

J toggles construction funding in the Development client and defaults off in a new world. It bypasses only the material charge for shell and equipment placement, retaining placement validation. The toggle is temporary. Saved free buildings and equipment retain the zero-paid record so loading or removing them cannot produce materials. The [layout tests](../../RevA/Source/RevA/Private/Tests/RevAEquipmentTests.cpp) exercise normal and free construction, equipment move and recovery, workshop-to-storage reuse and fresh-client reload. The [standalone tests](../../Simulation/tests/EquipmentTests.cpp) also exercise refund capacity while a job is stalled. No equipment is producing goods or storing items yet.

## Later experiments

Measure memory and update times with increasing active machine counts before choosing limits. Multiplayer remains outside the prototype.
