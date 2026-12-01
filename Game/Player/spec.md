# Player

Holding Left or Right moves the player horizontally at a constant speed.
Measure speed in world units per second.
Releasing both keys or holding both together stops movement.

The player stays at a fixed ground height.
Mirror the right-facing artwork for leftward movement.
Retain the last facing direction while stationary.
The player initially faces right.

Use the [shared timing rules](../spec.md#shared-timing) for movement and animation.
Start the run animation at its first frame when movement begins.
Loop the animation at 12 frames per second.
Preserve the current animation phase when the direction reverses without a stationary update.
Show the idle sprite immediately whenever the movement direction is zero.
