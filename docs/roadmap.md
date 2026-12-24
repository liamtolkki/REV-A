# Prototype roadmap

**Proposed** — Versions describe playable checkpoints. No release dates or scale limits are set.

## Development milestones toward 0.0.1

- **M001 complete** — [Unreal C++ project and build](technical/build.md), Git LFS and source control hygiene.
- **M002 complete** — [standalone C++20 simulation](../Simulation/README.md) with [gathering, timed crafting, in-memory snapshots and repeatable replay](technical/simulation-architecture.md).
- **M003 complete** — the [Unreal world subsystem](technical/simulation-architecture.md) runs the shared core. [Editor automation](technical/build.md) checks timing, world isolation and the M002 replay.
- **M004 complete** — the [test yard](technical/test-yard.md) supports walking, sprinting, jumping, collision and switching camera perspectives. The gold line marks a measured two-metre approach to the barrier.
- **M005 complete** — [interactive gathering](technical/test-yard.md) in both views, with reach and obstruction checks, a pickup prompt and live material counts. The [game client test](technical/build.md) checks retries and snapshot restoration.
- **M006 complete** — [craft and equip a stone axe](technical/test-yard.md), then harvest wood from a tree. The [client test](technical/build.md) checks missing inputs, blocked work, in-memory restoration, equipment and single-use harvesting.
- **M007 complete** — [versioned persistent saves](technical/simulation-architecture.md#m007--disk-persistence), backup recovery and K/L controls. The 0.0.1 material loop is covered by standalone, editor and separate game client tests. First-time human playtest feedback remains open.
- **M008 proposed** — begin the 0.0.2 construction checkpoint with a placeable building shell and persistent placement identity. Record first-time feedback on the 0.0.1 opening.

## 0.0.1 — From empty hands to a tool

1. Spawn a controllable character on a flat map with an empty inventory. Place loose stones, sticks, plant fiber and a tree within walking distance.
2. Show what can be gathered and how much is held. A depleted pickup cannot be collected twice.
3. Craft a stone axe over time. Test a missing ingredient, a successful craft and a save halfway through. Reloading must preserve progress and consume exactly one recipe.
4. Equip the axe and harvest wood from the tree. Verify that bare hands cannot produce the same result. Save and reload to confirm the inventory and harvested state persist.

Record time to first tool and any point where the player cannot tell what to do next. Keep the recipe and timing adjustable.

## Later checkpoints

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
