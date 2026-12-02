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
