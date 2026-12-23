# Working on Rev. A

Read [the handoff](docs/HANDOFF.md), [design principles](docs/design-principles.md) and the relevant pages in the [index](docs/README.md) before changing behavior. Check current files and Git history for newer decisions. The repository should stand on its own without chat history.

- Follow accepted decisions. Treat proposed models, scenarios, names of fictional products and numerical examples as experiments. Record changes to accepted decisions in [decisions](docs/decisions/README.md).
- Preserve the player's control over infrastructure, sourcing and automation. Delegate part development to specialists. Keep material flows auditable, including losses, waste and byproducts.
- When implementing mechanics, separate simulation from presentation where practical. Document units, timestep assumptions, random inputs and failure conditions. Prefer reproducible scenarios and test boundary cases. Measure scaling before optimizing.
- Scope edits to the task. Avoid incidental dependencies and never commit credentials, personal paths or private chat transcripts.
- Update affected docs and relative links with changes. Keep the handoff accurate when milestones, build commands or decisions change.
- See the [build guide](docs/technical/build.md) for the verified Unreal toolchain. For documentation changes check links, examples, issue forms and Git whitespace. For code changes run applicable tests and report what was actually verified.

Start with the [prototype criteria](docs/roadmap.md). Keep the empty-handed start viable on every test seed. Check stalled work and save/reload for lost or duplicated materials. Preserve placement and connection points when replacing models. Measure representative workloads before setting scale limits. Keep the verified toolchain and build steps current.
