# Rev. A developer handoff

**Current state** — design only. No engine, executable, dependencies, license, build commands or test harness. Read [vision](vision.md), [principles](design-principles.md), [decision 0001](decisions/0001-abstracted-engineering.md) and [open questions](open-questions.md). Browse the [full index](README.md) by system.

Read [decision 0002](decisions/0002-player-and-world.md) and the [roadmap](roadmap.md) next. The empty-handed opening is accepted. The axe recipe and milestone sequence are proposals.

## Next development session

Confirm the installed tools and evaluate Unreal Engine 5 with C++. Record versions and reproducible build steps here. Start with a flat map, character movement and one collectible. Verify a pickup changes inventory exactly once, then complete the 0.0.1 checks. Use [simple assets](technical/asset-standards.md). Camera mode and engine remain open.

## Later industrial experiment — the slag yard

Start with a mill, an empty 40 t yard, a cement works and road construction. Assume compatible processed slag and zero processing losses for this test. The mill produces 10 t/h. Cement takes 6 t/h and roads take 2 t/h.

1. Confirm the initial forecast is 20 hours until full. After five hours the yard contains 10 t.
2. End road work. Net inflow rises to 4 t/h. The remaining 30 t lasts 7.5 hours. With no intervention the yard fills at hour 12.5.
3. In a separate run start a 4 t/h export at hour five. Check the yard holds 10 t while all routes work. Close the export route and inspect the revised forecast.
4. Add a failed pump at the cement works. Can the player trace reduced demand to a regulator revision, dispatch a technician and avoid a second work order from an automated service?

Check that each tonne has one destination. Compare normal speed, fast-forward and save/reload. Ask whether the player can explain a stoppage and choose between storage, freight and throttling. Use the results to decide facility granularity and time controls.
