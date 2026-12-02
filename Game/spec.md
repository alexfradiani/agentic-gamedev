# Game

The game starts fullscreen and displays a side-view scene with a player standing on the ground.
Holding Left or Right moves the player through the world.
The running animation plays and the scene scrolls while the player moves.
The player returns to the standing pose when movement stops.
The player stays at a fixed ground height.

Pressing Esc closes the game.

- [Assets](Assets/spec.md)
- [Physics](Physics/spec.md)
- [Player](Player/spec.md)
- [Scene](Scene/spec.md)

## Shared Timing

Measure elapsed time with a monotonic clock.
For each update, pass the same elapsed seconds to movement, animation, and physics.
Movement speed and animation playback rate stay consistent across display refresh rates.

## Acceptance Test

Verify that the macOS build links Box2D.
Verify that startup creates the static ground body and dynamic ball body with their shapes.
Verify that the top edge of the box shape aligns with the visible ground line.
Verify that the world is destroyed when the game exits on Esc.

1. Launch the game and verify that it opens fullscreen.
   The player should stand on the ground at the horizontal center.
   With no input, watch the ball fall into view, bounce off the ground line, and settle.
   Each bounce should be lower than the last.
2. Hold Right through several run cycles and until the background wraps.
   Verify that the animation loops smoothly.
   The background should scroll left without a visible gap or jump.
   The settled ball should scroll left with the ground.
3. Switch directly to Left without an intermediate stationary update.
   Verify that the player mirrors without resetting the animation cycle.
   The background should wrap cleanly in the other direction.
4. Release Left and verify that scrolling stops.
   The standing pose should return immediately, facing left.
   Verify that holding both arrows also produces the standing pose.
5. Verify that the player stays centered throughout the test.
   The switch between standing and running should cause no visible shift.
   The feet should meet the ground line in contact poses.
6. Press Esc and verify that the game closes.
