# Test yard

**Implemented for M004.** Build the [Win64 editor](build.md), open [RevA.uproject](../../RevA/RevA.uproject) and press Play with the default Player Start. Click the viewport if it lacks focus. [TestYard](../../RevA/Content/Maps/TestYard.umap) is the default map for the game and editor.

| Control | Action |
| --- | --- |
| W / S | Move forward / backward along the current facing direction |
| A / D | Strafe left / right |
| Mouse | Turn and look up or down |
| Left Shift | Hold to sprint |
| Space | Jump |
| V | Switch between the right-shoulder camera and eye level |

## Walk the course

1. Start on the white stripe facing the orange barrier. Follow the metre ticks to the gold line. The barrier face is two metres ahead. Compare the visibility of the markings in both views.
2. Walk into the barrier and turn around. The character stops against it and the follow camera retracts. The body hides when the camera is very close or at eye level.
3. From the start, take the teal steps on the left to the landing. On the right, walk through the gate and jump the orange rails. Check the perimeter stops outward movement.

The [character and game mode](../../RevA/Source/RevA/Private/RevACharacter.cpp) use Enhanced Input and Unreal character movement. The adapter remains the sole simulation clock and inventory owner. The hard hat and pack are visual parts with no equipment or storage effects. There are no pickups or interaction prompts in M004.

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
