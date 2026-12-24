# Prototype assets

**Proposed**

Use simple models first. Record dimensions in meters, local origin, forward direction, collision bounds and interaction points for each asset. For machines, include named connections, their orientation and required service space.

Use a base-center origin for ground placement unless documented otherwise. Keep gameplay identity independent of mesh names. Test a replacement in an existing save beside a wall and verify floor contact, interaction reach, collisions and connections without moving the object.

**Implemented M008 example** — the [yard shell](simulation-architecture.md#m008--construction) stores its base centre, dimensions and quarter-turn orientation in the core. Its local +X entrance, 8 cm floor and roof, 10 cm walls and 120 cm opening define the physical bounds. The client creates independent collision boxes, and can rebuild the visual panels into a three-board model at the same origin. No service connections are present on this shell yet.

**Implemented M009 example** — [equipment](simulation-architecture.md#m009--equipment-layouts-and-debug-funding) uses shell-local base coordinates, local +X service face, fixed physical bounds, a service rectangle and two named connection poses per kind. The client uses separate visual parts and collision. Model replacement is tested against the original base transform, connection transforms, physical collision and paid material record.
