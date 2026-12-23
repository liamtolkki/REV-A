# Timescales

**Accepted** — At normal speed one elapsed second advances the world one second. Construction, research and production can take minutes or hours. Tune their work requirements independently of the clock. Recalculate completion estimates when resources change.

**Proposed** — Track completed work per stage. Advance by the effective rate times elapsed seconds, capped at the next material or payment requirement. Preserve partial work when blocked. Report the missing input and allow independent stages to continue.

## Warehouse test

A stage needs 900 work units at 1 unit/s. After five minutes, 300 units are complete. Withhold the next delivery for two minutes, then resume at half capacity. The remaining 600 units take 20 minutes, so completion occurs at minute 27. Repeat across save/reload and verify each delivery is charged once.

## Scheduling

Local control, vehicle trips, annual budgets and graduating classes span different timescales. Evaluate a common simulation clock with scheduled events and bounded steps only for active dynamics.

Compare normal speed and fast-forward on the same seed. A full yard, a departing truck and a controller update at one timestamp need a documented tie order. Fast-forward and pause controls remain open.
