# Rev. A

*Engineer a civilization.*

Start empty-handed on Earth. Gather loose materials, make your first tools and eventually build an industrial settlement. Survey a deposit, build a mine, route its output through a refinery and put the finished material to work. Eventually the transformer feeding a new neighborhood might carry your company's name and part number.

A steel mill can supply a nearby cement works with processed slag. Finish a major construction project and demand drops. Now the slag yard is filling up, and steel production could stop. Find a buyer, change the freight schedule or write a service that responds before storage runs out.

## Design direction

- Build power, water and transport networks with measurable capacity and operating costs.
- Hire engineers to develop products against a budget and competing requirements. Sell successful designs or deploy them yourself.
- Train workers, stock spares and dispatch crews. Trace failures back to specific parts and revisions.
- Automate equipment with logic and local controllers, then coordinate facilities through scripts.

**Prototype development.** The [standalone C++20 simulation](Simulation/README.md) can gather loose materials, craft a stone axe over time and restore work from an in-memory snapshot. Run its tests without installing Unreal.

The [Unreal Engine 5.9 project](RevA/RevA.uproject) opens on the [test yard](docs/technical/test-yard.md). Follow the [Windows build guide](docs/technical/build.md), then press **Play** in the editor. Press **E** to collect the marked stone. Walk up the lane and press **E** again at the sticks and the green plant. The inventory in the upper left shows what you hold.

Open crafting with **C** and press **F** to make a stone axe. After four seconds, press **1** to equip it. Turn right at the plant, walk up to the tree and press **E** to harvest three wood. Press **K** to save your simulation and **L** to reload it, even after restarting Play.

Press **B** to preview a building shell. Move and turn to position it on the flat yard. Use **X**, **Y**, **H** and **R** to change width, depth, height and orientation. Press **G** on a clear site with enough wood to build. The shell and its paid materials persist in the save.

Collect three additional wood units on the raised teal landing. Press **N** to preview equipment inside a shell, **T** to choose a workbench, press or rack, **R** to rotate and **G** to install it. Face nearby equipment and press **M** to move it or **U** to recover its paid materials. In Development builds, **J** toggles free construction for layout debugging. It keeps all placement and access checks active.

Use **WASD** to move, the **mouse** to look, **Left Shift** to sprint, **Space** to jump and **V** to switch between third and first person.

[Start with the handoff](docs/HANDOFF.md) · [Prototype roadmap](docs/roadmap.md) · [Design index](docs/README.md) · [Contributing](CONTRIBUTING.md)
