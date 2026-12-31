# Unreal Tutorial Project

A small Unreal Engine 5.9 C++ project. It opens an empty map, then builds a floor of hexagonal tiles with different heights from code. An animated character stands on the floor as a unit that you can select and move from tile to tile.

## Requirements

- Windows 64-bit
- Unreal Engine 5.9
- Visual Studio 2022 with the **Game development with C++** workload

## Setup

`run.bat` and `package.bat` each contain a hardcoded engine path. Change this line in both files to match your Unreal Engine installation:

```bat
set "ENGINE=C:\Path\To\UE_5.9\Engine"
```

## Build and run

From a command prompt in the project folder:

```bat
run.bat
```

This builds the `TutorialGameEditor` target (Win64, Development). If the build succeeds, it starts the game in a 1280x720 window with a separate log window.

Close the Unreal Editor before building, otherwise the build can fail because the game module is in use.

## Controls

| Input | Action |
| --- | --- |
| Left-click | Select a tile and the unit on it. Click outside the floor to deselect. |
| Right-click | Move the selected unit to a tile |
| W A S D | Move the camera |
| Q / E | Rotate the camera |
| Mouse wheel | Zoom |
| Esc | Quit |

With a unit selected, small orange markers show the route to the tile under the cursor. A unit can go up or down one height level per step, so the route can lead around steeper edges.

## Build only

```bat
set "ENGINE=C:\Path\To\UE_5.9\Engine"
"%ENGINE%\Build\BatchFiles\Build.bat" TutorialGameEditor Win64 Development -Project="%CD%\TutorialGame.uproject" -WaitMutex
```

## Package a standalone build

```bat
package.bat
```

This builds the `TutorialGame` target (Win64, Development), cooks the content and packages everything into `Saved/Packaged/Windows`. Start the game with:

```bat
Saved\Packaged\Windows\TutorialGame.exe
```

To share the game, copy the whole `Windows` folder, not just the `.exe`. For a release build, change `-clientconfig=Development` to `-clientconfig=Shipping` in `package.bat`.

Assets that are only loaded by a text path in C++, such as the tile material, are not found by the cooker automatically. Add their folder to `DirectoriesToAlwaysCook` in `Config/DefaultGame.ini`, otherwise they can be missing from the packaged game.

## Open in the editor

Build the project first, then:

```bat
"%ENGINE%\Binaries\Win64\UnrealEditor.exe" "%CD%\TutorialGame.uproject"
```

The map looks empty in the editor because the floor, unit and lights are only spawned when the game starts. Press **Play** to see them.

## Change the floor

The floor size, tile size, heights and random seed are the `UPROPERTY` values in `Source/Main/HexFloor.h`. Tile colors and the number of levels a unit can climb are constants at the top of `Source/Main/HexFloor.cpp`.

## Change the character

The character is made from the files in `Art/Character/Source`: the mesh (`.obj`), the skeleton (`.skel`), the texture and the animations (`.anim`). To rebuild it you need Blender 5.1. Set the `ENGINE` and `BLENDER` paths in `Art/Character/build_character.bat`, close the Unreal Editor, then run:

```bat
Art\Character\build_character.bat
```

This makes FBX files in `Saved/CharacterExport` and imports them into `Content/Character`, replacing the assets there. Changes made to those assets in the editor are lost.

If you change the walk, copy the walking speed that the script prints to `WalkAnimationSpeed` in `Source/Main/HexUnitAnimInstance.cpp`, otherwise the feet slide. The time per tile is `StepTime` in `Source/Main/HexUnit.cpp`.

## Project layout

| Path | Purpose |
| --- | --- |
| `Source/Main/CubeGameMode.*` | Game mode that spawns the floor, unit and lights and places the camera |
| `Source/Main/HexCoord.h` | Tile coordinate: neighbours, distance, conversion to and from positions |
| `Source/Main/HexFloor.*` | The floor: tile data, meshes, highlights, movement rules and pathfinding |
| `Source/Main/HexUnit.*` | Unit that stands on a tile and follows a path |
| `Source/Main/HexUnitAnimInstance.*` | Blends the unit between its idle and walk animations |
| `Source/Main/HexPlayerController.*` | Mouse cursor, selection, move orders and Esc |
| `Source/Main/HexCameraPawn.*` | Overhead camera |
| `Source/Main/Main.Build.cs` | Build rules for the `Main` module |
| `Source/TutorialGameEditor.Target.cs` | Editor build target, used by `run.bat` |
| `Source/TutorialGame.Target.cs` | Standalone game build target, used by `package.bat` |
| `Content/Maps/MyMap.umap` | Default map (empty level) |
| `Content/Character/` | Character mesh, skeleton, animations, material and texture |
| `Art/Character/` | Character source files and the scripts that build and import it |
| `Config/DefaultEngine.ini` | Default map, default game mode and renderer settings |
| `Config/DefaultGame.ini` | Packaging settings: extra content to cook |
| `run.bat` | Builds and runs the game |
| `package.bat` | Packages a standalone build |
| `vcvars.bat` | Optional: sets up the Visual Studio x64 command-line environment |

Logs are written to `Saved/Logs/TutorialGame.log`. The packaged game writes its own log to `Saved/Packaged/Windows/TutorialGame/Saved/Logs/TutorialGame.log`.
