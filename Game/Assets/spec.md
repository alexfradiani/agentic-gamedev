# Assets

## Pre-Build Asset Preparation

The idle PNG contains one player frame.
The run sheet contains eight equal-sized frames in one row, in playback order from left to right.
The sheet has no gaps or outer margins.
Every player frame has the same dimensions, transparency, and character scale, and faces right.

### Ground Anchor

Every player frame, idle or running, uses the midpoint of its bottom edge as the ground anchor.
The idle soles and the planted foot in each ground-contact pose meet the bottom edge.
Each pose fits entirely within its frame.

The executable’s `Assets/` directory must contain the three PNGs listed below.
In this project, that directory is `Output/Assets/`.

## Runtime Loading

At startup, load these paths relative to the executable's directory.
The game can launch from any working directory.

| Asset | Path from the executable's directory |
|---|---|
| Idle sprite | `Assets/player.png` |
| Run sheet | `Assets/player-run.png` |
| Background tile | `Assets/background.png` |

Reuse the loaded textures across render updates.
If a required image fails to load, exit with an error that includes the resolved path.
