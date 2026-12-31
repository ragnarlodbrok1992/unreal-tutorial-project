# Unreal Tutorial Project

A minimal Unreal Engine 5.9 C++ project. It opens an empty map, then spawns a cube and two directional lights from code.

## Requirements

- Windows 64-bit
- Unreal Engine 5.9
- Visual Studio 2022 with the **Game development with C++** workload

## Setup

`run.bat` contains a hardcoded engine path. Change this line to match your Unreal Engine installation:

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

## Build only

```bat
set "ENGINE=C:\Path\To\UE_5.9\Engine"
"%ENGINE%\Build\BatchFiles\Build.bat" TutorialGameEditor Win64 Development -Project="%CD%\TutorialGame.uproject" -WaitMutex
```

## Open in the editor

Build the project first, then:

```bat
"%ENGINE%\Binaries\Win64\UnrealEditor.exe" "%CD%\TutorialGame.uproject"
```

The map looks empty in the editor because the cube and lights are only spawned when the game starts. Press **Play** to see them.

## Project layout

| Path | Purpose |
| --- | --- |
| `Source/Main/CubeGameMode.*` | Game mode that spawns the cube and lights and places the player |
| `Source/Main/Main.Build.cs` | Build rules for the `Main` module |
| `Source/TutorialGameEditor.Target.cs` | Editor build target |
| `Content/Maps/MyMap.umap` | Default map (empty level) |
| `Config/DefaultEngine.ini` | Default map, default game mode and renderer settings |
| `run.bat` | Builds and runs the game |
| `vcvars.bat` | Optional: sets up the Visual Studio x64 command-line environment |

Logs are written to `Saved/Logs/TutorialGame.log`.
