# Assets

Load one player sprite and one horizontally tileable background image at startup. The player sprite supports transparency. Reuse the loaded textures each frame.

Place the PNG files in the `Assets` directory beside the game executable:

| Asset | Path from the executable's directory | Path in the project |
|---|---|---|
| Player sprite | `Assets/player.png` | `Output/Assets/player.png` |
| Background tile | `Assets/background.png` | `Output/Assets/background.png` |

Resolve these paths relative to the executable's directory so the game can launch from any working directory.

If a required image fails to load, exit with an error that includes the resolved path.
