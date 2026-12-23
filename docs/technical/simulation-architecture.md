# Simulation architecture

**Accepted boundary** — [Decision 0003](../decisions/0003-unreal-and-simulation.md) separates the Unreal client from the standalone C++ simulation.

**Proposed internals**

Share immutable specifications by manufacturer, part and revision. Store location, load, wear, controller memory and faults on individual units. Represent shipments and jobs with identities so transfers and retries can be reconciled.

Keep simulation independent of camera detail. Compare aggregated and detailed runs for mass, energy, outage order and pending jobs. Preserve random state and scheduled events through saves. The storage format remains open.

## First technical trial

Run the first gather and craft commands in a standalone test. Keep inventory, elapsed work and resource quantities in the simulation. Later, let the client send the same commands, display those values and animate accepted actions.

Run one scripted sequence with different render rates and compare final inventories and work. Increase active machine counts in measured steps later. Record hardware, memory and update times before choosing limits. Multiplayer is outside the prototype.
