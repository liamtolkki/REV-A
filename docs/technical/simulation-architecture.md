# Simulation architecture

**Accepted boundary** — [Decision 0003](../decisions/0003-unreal-and-simulation.md) separates the Unreal client from the standalone C++ simulation.

**Proposed internals**

Share immutable specifications by manufacturer, part and revision. Store location, load, wear, controller memory and faults on individual units. Represent shipments and jobs with identities so transfers and retries can be reconciled.

Keep simulation independent of camera detail. Compare aggregated and detailed runs for mass, energy, outage order and pending jobs. Preserve random state and scheduled events through saves. The storage format remains open.

## M002 — standalone simulation core

**Implemented** — the [standalone library and five tests](../../Simulation/README.md) cover an empty inventory, loose pickups, one timed job, an externally controlled stall and in-memory snapshots. The [public API](../../Simulation/include/reva/Simulation.h) uses no engine types. The host owns the command sequence. The simulation owns the resulting state.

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

The test compares the full clock, source map, available stock and job state at six checkpoints against a run without reloads. Update intervals are capped at 1, 17, 333 or 10,000 ms. Snapshots own independent copies. Disk persistence and an Unreal adapter remain separate work.

## Later experiments

Measure memory and update times with increasing active machine counts before choosing limits. Multiplayer remains outside the prototype.
