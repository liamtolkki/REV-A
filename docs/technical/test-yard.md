# Test yard

**Implemented through M008.** Build the [Win64 editor](build.md), open [RevA.uproject](../../RevA/RevA.uproject) and press Play with the default Player Start. Click the viewport if it lacks focus. [TestYard](../../RevA/Content/Maps/TestYard.umap) is the default map for the game and editor.

| Control | Action |
| --- | --- |
| W / S | Move forward / backward along the current facing direction |
| A / D | Strafe left / right |
| Mouse | Turn and look up or down |
| Left Shift | Hold to sprint |
| Space | Jump |
| V | Switch between the right-shoulder camera and eye level |
| E | Gather the marked stack or harvest the marked tree |
| C | Open or close the stone axe recipe while idle |
| F | Start the displayed recipe |
| 1 | Equip or stow a finished stone axe |
| K | Save the current simulation to disk |
| L | Load the saved simulation or recover the previous valid save |
| B | Open or close the building shell preview while idle |
| X / Y / H | Cycle width, depth and height in the preview |
| R | Rotate the entrance 90° |
| G | Place the previewed shell |

## Gather the starting materials

The inventory starts at zero. Press E at the starting stripe, then follow the arrows toward the orange barrier. A white marker and distance tell you to move closer. When the marker turns gold, the prompt shows E, the resource and the amount. Each successful press clears one stack and briefly shows the amount received. Release E before gathering again.

| Source ID | Pickup | Base centre in metres (X, Y, Z) | Inventory after gathering in order |
| --- | --- | --- | --- |
| 10 | One stone | (−8.12, 0.49, 0) | 1 stone |
| 20 | Two sticks | (−6.07, 0.06, 0) | 1 stone, 2 sticks |
| 30 | Two units of plant fiber | (−3.92, 0.85, 0) | 1 stone, 2 sticks, 2 fiber |

The [loose pickups](../../RevA/Source/RevA/Private/RevAPickup.cpp) use a ground-level origin, local +X forward and no blocking collision. The stone is approximately 0.48 m across, the longest stick is 0.82 m and the tallest leaf is 0.54 m long. Marker heights above the base are 0.35, 0.26 and 0.62 m respectively. The graphics are replaceable independently of the source IDs.

Face a pickup to select it. The nearest unobstructed source within 9 m and 60° either side of forward wins, with the lower ID breaking ties. Directly underfoot (within 0.4 m horizontally) facing does not matter. A visibility trace runs from the character's eyes to 0.1 m above the source base. Gathering requires the distance from the capsule bottom to the base to be at most 2 m. These rules apply in both views. If a prompt disappears, turn toward the resource and check for a wall.

## Make and use the axe

1. Open the recipe with **C**. The right panel shows how many units you have and need. Missing quantities appear in gold. Pressing **F** too early names the first missing material and consumes nothing. You can keep gathering with the panel open.
2. When ready, press **F** once. One stone, one stick and two plant fibers move into the reserved column. One spare stick remains in inventory. The progress bar measures four seconds of work. Movement continues. A blocked job holds its inputs and shows its last progress in gold. Blocking and snapshot restoration are exercised through automation.
3. On completion the panel closes and the inventory shows one axe. Turn toward the tree on the right of the lane by the plant. Walk within 2 m of its base. Try **E** with the axe stowed. The prompt tells you to equip it and the tree stays intact.
4. Press **1**. The inventory highlights the axe and offers to stow it. The character holds it in the right hand in third person. At eye level the HUD still shows the equipment state. Press **E** to take three wood. Expect a stump, one axe, one stick and three wood. Repeating E gives nothing more.

Tree 40 stands at (−3.90, 3.40, 0) m. Its marker is 1.30 m high. The 0.48 m diameter trunk blocks the player and visibility until harvest. The selection trace ignores only the player and the candidate itself. The canopy, branches and 0.28 m stump have no collision. The [simulation](simulation-architecture.md) owns the yield and equipment state.

The four-second recipe and three-unit harvest are experimental. The fixed 60 Hz [client test](build.md) first observed the axe about six simulation seconds after starting its scripted input sequence, including the missing-material check and walking. Restoring the halfway snapshot rewinds the simulated stall. Human time to first tool and prompt clarity still need a playtest.

## Place a shell

1. After harvesting, move into open space on the deck and press **B**. The outline previews the foundation and shell volume, centred 4.5 m ahead of the character and aligned to the nearest metre. The arrow marks the entrance. Walk and turn to change the centre.
2. Use **X** and **Y** to choose width and depth from 2, 3 or 4 m. Use **H** to choose a 2 or 3 m height. Press **R** to turn the entrance clockwise in 90° increments. The right panel displays the proposed dimensions, orientation and wood cost. The initial 3 × 2 × 2 m shell costs three wood.
3. Move the preview over an obstruction to see the red outline and site message. Amber indicates missing wood. A clear, affordable site uses teal. The deck must support the whole footprint at zero elevation. Keep clear of the player, Player Start, live sources, the tree stump, course geometry and other shells.
4. Press **G** at a clear site. The wood moves from inventory into the shell and the preview closes. Walk through the 1.2 m opening and check the solid floor, rear wall, side walls and roof. The empty interior remains usable for future equipment. Press K, restart Play and press L to restore the same building, orientation and material balance.

The [construction record](simulation-architecture.md#m008--construction) is independent of the visual model. This first experiment uses grid-only placement, primitive panels and an instant material charge. Larger combinations can require more than the starting tree's three wood. Move, demolish, recover materials, build on slopes and reuse inside layouts in later milestones.

## Save and resume

Press **K** during work, after harvesting or after construction. The HUD reports `Game saved` on success. Stop Play, start again, then press **L**. Inventory, equipment, sources, reservations, progress, stalls, elapsed simulation time and placed shells return to the saved point. Each new session starts empty until you load. The player starts at the default spawn in a new session. Loading within a session keeps the current character position and camera, closes the recipe and build panels and replaces the simulation state. If a restored shell intersects the character, the adapter attempts to move the character to Player Start.

There is one manual save per map in `RevA/Saved/SaveGames` with a previous-save backup. Editor Play and the uncooked game share the TestYard slot. If the primary save is invalid or missing, L attempts its backup and reports `Backup loaded` when successful. `No saved game` and `Invalid save` leave the current game running unchanged. The prototype has no autosave, slot picker or player-facing way to create or clear a crafting stall. A recovered backup may rewind to an earlier save. See the [persistence contract](simulation-architecture.md#m007--disk-persistence).

## Walk the course

1. Start on the white stripe facing the orange barrier. Follow the metre ticks to the gold line. The barrier face is two metres ahead. Compare the visibility of the markings in both views.
2. Walk into the barrier and turn around. The character stops against it and the follow camera retracts. The body hides when the camera is very close or at eye level.
3. From the start, take the teal steps on the left to the landing. On the right, walk through the gate and jump the orange rails. Check the perimeter stops outward movement.

The [character and game mode](../../RevA/Source/RevA/Private/RevACharacter.cpp) use Enhanced Input and Unreal character movement. The adapter remains the sole simulation clock and inventory owner. The hard hat and pack are visual parts with no equipment or storage effects.

## Prototype measurements

Unreal uses centimetres. The table uses metres. The deck surface is at Z = 0, forward is +X and right is +Y. Mesh pivots are at the centres of the engine primitives. Collision follows the solid shapes. Paint, trim and character visuals have no collision.

| Feature | Dimensions and placement |
| --- | --- |
| Deck | 40 × 32 × 0.5, centred at (0, 0, −0.25). Perimeter walls rise 2.4 above the deck. |
| Start | (−10, 0, 1) before settling. The capsule centre is about 0.92 above the deck when grounded. |
| Character | Capsule radius 0.36, height 1.80. Eye pivot 0.68 above the centre. Walk 4.25 m/s, sprint 6.8 m/s, maximum step 0.35, jump launch speed 4.5 m/s. |
| Follow camera | 3.55 arm length with 0.54 right and 0.32 up offset. Initial pitch −13°. The spring arm probes for obstructions. |
| Barrier | 1 × 4 × 2 at (0, 0, 1). Its near face is at X = −0.5. The gold line at X = −2.5 is a reach reference. |
| Steps | Four 0.25 rises with 1.15 treads, 3.5 wide. Landing height 1. |
| Gate and rails | Gate opening 2.2 wide and 2.7 high. Rails rise 0.64. |
| Bollards | Three cylinders, diameter 0.92 and height 1.7. |

All measurements, camera settings and movement speeds are experimental. The [automated traversal](build.md) checks the two-metre distance with a visibility trace. Gathering range and the preferred camera remain open for playtesting.
