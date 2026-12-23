# Rev. A developer handoff

**M001 complete** — the [blank project](../RevA/RevA.uproject) builds with Unreal Engine 5.9.0 on Windows. Both Win64 Development targets compiled and the editor opened and closed offscreen. See the [build guide](technical/build.md) for commands and limitations. No custom map, character, gameplay or packaged build yet.

Read the [vision](vision.md), [principles](design-principles.md), [decisions](decisions/README.md) and [roadmap](roadmap.md). The empty-handed opening is accepted. The axe recipe and timing remain proposals. See [open questions](open-questions.md) and the [full index](README.md).

## M002 in preparation

The [standalone C++20 library](../Simulation/README.md) builds independently with CMake. The first clock test passed in Debug and Release. No Unreal integration or gameplay rules exist yet.

Next, implement the [single-pickup test](technical/simulation-architecture.md) with an empty inventory, a stable resource ID and one item. Then test blocked work and save/reload against the same material totals. Later connect the rules to a flat map and a controllable character using [simple assets](technical/asset-standards.md). Camera mode remains open.

## Later industrial experiment — the slag yard

Start with a mill, an empty 40 t yard, a cement works and road construction. Assume compatible processed slag and zero processing losses for this test. The mill produces 10 t/h. Cement takes 6 t/h and roads take 2 t/h.

1. Confirm the initial forecast is 20 hours until full. After five hours the yard contains 10 t.
2. End road work. Net inflow rises to 4 t/h. The remaining 30 t lasts 7.5 hours. With no intervention the yard fills at hour 12.5.
3. In a separate run start a 4 t/h export at hour five. Check the yard holds 10 t while all routes work. Close the export route and inspect the revised forecast.
4. Add a failed pump at the cement works. Can the player trace reduced demand to a regulator revision, dispatch a technician and avoid a second work order from an automated service?

Check that each tonne has one destination. Compare normal speed, fast-forward and save/reload. Ask whether the player can explain a stoppage and choose between storage, freight and throttling. Use the results to decide facility granularity and time controls.
