# Game

The game starts fullscreen and displays a side-view scene with a player standing on the ground. Holding Left or Right moves the player through the world and scrolls the scene. The player has a single pose and stands at a fixed ground height.

Pressing Esc closes the game.

- [Assets](Assets/spec.md)
- [Player](Player/spec.md)
- [Scene](Scene/spec.md)

## Acceptance test

1. Launch the game and verify that it opens fullscreen with the player centered horizontally and standing on the ground.
2. Hold Right until the background wraps. Verify that it scrolls left without a visible gap or jump.
3. Release Right and verify that scrolling stops.
4. Hold Left until the background wraps in the other direction. Verify that it scrolls right without a visible gap or jump and that the player remains centered and grounded throughout.
5. Press Esc and verify that the game closes.
