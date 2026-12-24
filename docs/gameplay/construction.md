# Construction and machine placement

**Accepted** — Choose building dimensions and place individual machines. Templates save repeated work. The contents determine the use of the space. Support hybrid placement and leveling land for construction.

**Proposed** — Drag a footprint, set height and preview the foundation. Offer free placement, grid alignment and snapping to machine connections. Show blocked clearance before consuming materials. Keep structural templates usable without their original equipment.

## First layout test

Build a workshop and install two machines. Move one to clear an access path, then remove both and reuse the shell for storage. Reload and check positions and orientations. Later, repeat on a slope and preview the area that needs leveling. Underground excavation remains open.

## M008 yard experiment

**Implemented** — the [building shell controls](../technical/test-yard.md#place-a-shell) allow choosing dimensions, rotating the entrance, previewing a flat foundation and confirming placement when the site and wood are available. Shell identity, material cost and dimensions persist as a [simulation record](../technical/simulation-architecture.md#m008--construction). The interior is accessible and the collision bounds are independent of its visual model. Equipment placement and reuse of the interior are the next parts of the layout test.

## M009 layout experiment

**Implemented** — [configure the shell's interior](../technical/test-yard.md#install-and-reuse-equipment) using a workbench, hand press and storage rack. The core checks physical clearance, service space and a route from the entrance before installation or movement. Paid wood and unit identity survive changes and reloading. Units can be recovered and the same shell reused for storage. These are inert prototypes for placement, with no production recipes or stored-item transfers. Development [free construction](../technical/test-yard.md#free-construction-debug-mode) allows testing more layouts without spending resources.
