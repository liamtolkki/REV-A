# Simulation architecture

**Accepted boundary** — [Decision 0003](../decisions/0003-unreal-and-simulation.md) separates the Unreal client from the standalone C++ simulation.

**Proposed internals**

Share immutable specifications by manufacturer, part and revision. Store location, load, wear, controller memory and faults on individual units. Represent shipments and jobs with identities so transfers and retries can be reconciled.

Keep simulation independent of camera detail. Compare aggregated and detailed runs for mass, energy, outage order and pending jobs. Preserve random state and scheduled events through saves. The storage format remains open.

## M002 — standalone simulation core

**Implemented so far** — the [C++20 library and clock test](../../Simulation/README.md) run without Unreal. The host controls elapsed time.

**Proposed acceptance checks** — use a fixed fixture with whole item counts and no random inputs. Keep recipes and durations adjustable. Start without equipment, money or items.

1. Give a loose stone a stable ID and a count of one. Gathering transfers one stone to inventory and leaves zero at the source. Retrying that ID or using an unknown ID returns a reason and changes nothing. Repeat after restoring a snapshot.
2. Try crafting with one ingredient missing. Verify the reason, zero progress and unchanged counts. Supply the ingredient, start work and account for each input exactly once across available stock, reservations and consumption.
3. Save halfway through work. Restore into a fresh simulation, stall it and then resume. Compare against an uninterrupted run with the same stall. Elapsed world time advances while blocked, completed work stays fixed and exactly one output appears on completion. Advancing again cannot repeat the output.
4. Replay the same commands at the same simulated times with different update intervals. Compare source counts, inventory, reservations, job progress and outputs. Split advances at command boundaries and define the order of simultaneous events before introducing them.

An in-memory snapshot is enough for this trial. Keep the disk format, Unreal adapter and actor presentation separate. Later, send the same commands from the client and animate accepted actions. Increase active machine counts in measured steps and record hardware, memory and update times before choosing limits. Multiplayer is outside the prototype.
