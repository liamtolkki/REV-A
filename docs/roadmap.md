# Prototype roadmap

**Proposed** — Versions describe playable checkpoints. No release dates or scale limits are set.

## Development milestones

- **M001 complete** — [Unreal C++ project and build](technical/build.md), Git LFS and source control hygiene.
- **M002 complete** — [standalone C++20 simulation](../Simulation/README.md) with [gathering, timed crafting, in-memory snapshots and repeatable replay](technical/simulation-architecture.md).
- **M003 complete** — the [Unreal world subsystem](technical/simulation-architecture.md) runs the shared core. [Editor automation](technical/build.md) checks timing, world isolation and the M002 replay.
- **M004 complete** — the [test yard](technical/test-yard.md) supports walking, sprinting, jumping, collision and switching camera perspectives. The gold line marks a measured two-metre approach to the barrier.
- **M005 complete** — [interactive gathering](technical/test-yard.md) in both views, with reach and obstruction checks, a pickup prompt and live material counts. The [game client test](technical/build.md) checks retries and snapshot restoration.
- **M006 complete** — [craft and equip a stone axe](technical/test-yard.md), then harvest wood from a tree. The [client test](technical/build.md) checks missing inputs, blocked work, in-memory restoration, equipment and single-use harvesting.
- **M007 complete** — [versioned persistent saves](technical/simulation-architecture.md#m007--disk-persistence), backup recovery and K/L controls. The 0.0.1 material loop is covered by standalone, editor and separate game client tests. First-time human playtest feedback remains open.
- **M008 complete** — [player-placeable building shell](technical/test-yard.md#place-a-shell), configurable dimensions and orientation, authoritative material costs and persistent identity. Schema 2 preserves shells and reads schema 1 saves. The first-time human playtest remains open.
- **M009 complete** — [equipment layout and building reuse](technical/test-yard.md#install-and-reuse-equipment), stable unit identity, clearance, movement, paid material recovery and schema 3 persistence. [Free construction debug mode](technical/test-yard.md#free-construction-debug-mode) supports testing without material spending.
- **M010 proposed** — begin 0.0.3 with a reachable ore deposit and deterministic manual extraction, then establish the first material processing experiment with auditable input and output.

## 0.0.1 — From empty hands to a tool

1. Spawn a controllable character on a flat map with an empty inventory. Place loose stones, sticks, plant fiber and a tree within walking distance.
2. Show what can be gathered and how much is held. A depleted pickup cannot be collected twice.
3. Craft a stone axe over time. Test a missing ingredient, a successful craft and a save halfway through. Reloading must preserve progress and consume exactly one recipe.
4. Equip the axe and harvest wood from the tree. Verify that bare hands cannot produce the same result. Save and reload to confirm the inventory and harvested state persist.

Record time to first tool and any point where the player cannot tell what to do next. Keep the recipe and timing adjustable.

## 0.0.2 — Layout and reuse

Build a shell with room for a workbench and hand press. Verify the preview catches a service access conflict, move the bench and place the press. Save each stage, then recover both units and install storage in the same shell. Reload in a new session and check the shell ID, equipment transforms and paid wood. These checks run in the [M009 client suites](technical/build.md#m009-equipment-construction-and-opening-loop).

## Construction and industrial checkpoints

| Version | Playable check |
| --- | --- |
| 0.0.2 | Place and reuse a custom building shell. |
| 0.0.3 | Extract ore and process it into usable metal. |
| 0.0.4 | Place a machine and diagnose a blocked output. |
| 0.0.5 | Supply power and recover from an interruption. |
| 0.0.6 | Connect machines with automated transport. |
| 0.0.7 | Route byproducts through the [slag yard experiment](HANDOFF.md). |
| 0.1.0 | Operate the integrated chain, resolve a stoppage and resume from a save. |

Defer procedural landscapes, detailed graphics and PvE until the basic loop works. Revisit multiplayer separately.
