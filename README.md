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

The [Unreal Engine 5.9 project](RevA/RevA.uproject) now runs the same simulation in each game world. Follow the [Windows build and test guide](docs/technical/build.md) to verify it. The editor still opens an engine template. A playable map, character and interactions are planned.

[Start with the handoff](docs/HANDOFF.md) · [Prototype roadmap](docs/roadmap.md) · [Design index](docs/README.md) · [Contributing](CONTRIBUTING.md)
