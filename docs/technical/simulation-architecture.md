# Simulation architecture

**Proposed**

Share immutable specifications by manufacturer, part and revision. Store location, load, wear, controller memory and faults on individual units. Represent shipments and jobs with identities so transfers and retries can be reconciled.

Keep simulation independent of camera detail. Compare aggregated and detailed runs for mass, energy, outage order and pending jobs. Preserve random state and scheduled events through saves. No engine or storage format is selected.

## First technical trial

Evaluate Unreal Engine 5 and C++ with a small simulation that can run without rendering. Send gather and craft commands from the client. Keep inventory, elapsed work and resource quantities in the simulation. Let the client display those values and animate accepted actions.

Run one scripted sequence with different render rates and compare final inventories and work. Increase active machine counts in measured steps later. Record hardware, memory and update times before choosing limits. Multiplayer is outside the prototype.
