# Physics

## Build Dependency

Build and link the macOS executable against Box2D 3.x.

## Runtime Initialization

Create one Box2D world at startup.
If world creation fails, exit with an error that identifies the failure.
Destroy the world during shutdown.

## Ground

Represent the ground with a static body carrying a box shape.
Align the top edge of the box shape with the visible ground line.

## Ball

Create one dynamic body with a circle shape at startup.
The ball starts at rest above the top of the view, to the right of the starting player.
Downward gravity makes the ball fall and contact the ground.
The circle's restitution makes each bounce lower than the last until the ball settles.

## Simulation Timing

Use the [shared elapsed time](../Game.md#shared-timing) to advance physics in fixed 60 Hz steps.
Advance the ball while it is awake, even when the player is idle.

## World Coordinates

Box2D uses meters, with positive Y up and the ground surface at Y = 0.
One meter maps to 100 game world units.
