# Scene

The camera follows the player horizontally and keeps the sprite centered on screen.
The background moves opposite the player's direction and repeats seamlessly in both directions.

Draw the background, ground, ball, and current player pose in that order.
The ground strip fills the bottom 10% of the screen.
It has a thin top edge and evenly spaced vertical marks.
The marks scroll with the camera at the same speed as the world.

Center the [shared ground anchor](../Assets/spec.md#ground-anchor) on the ground's top edge.
Draw every player frame at the same scale and preserve its transparent padding.

Draw the ball as a circle outline with the radius of its physics shape.
Use the [physics scale](../Physics/spec.md#world-coordinates) for its position and radius.
Subtract the camera's left edge from its world X.
Measure its world height upward from the visible ground line.

Use vertical sync where supported, with a 60 FPS fallback.
Apply the [shared timing rules](../spec.md#shared-timing) regardless of the display frame rate.
