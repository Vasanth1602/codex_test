# Cipher Cove · The Last Watch

A first-person mystery set on a stormy night. Relight the lighthouse to guide the Marlin home, then follow the pier south to find out why two names vanished from the village memorial. You can walk the whole route in one continuous 3D world.

![The shore, the Marlin, its helm, the clocktower, the bell chamber, the flooded archive, the glasshouse, the observatory and the vault](Harbour.jpg)

## Play

Extract the entire standalone package and launch `CipherCove.exe` on Windows x64 or `./CipherCove` on Linux x64 with OpenGL 3.3. The game includes intermittent lightning, thunder and subtitled radio dialogue.

- Press **Enter** to begin at Sundial Pier or continue your investigation. Completed lighthouse saves from the previous version resume at the harbour.
- On a fresh title screen press **H** to skip the rescue and start with the Marlin moored at the west quay.
- Walk with **WASD**, look with the mouse and use **E** when the reticle turns gold. **F** toggles the flashlight. **Tab** opens the watch journal with local clues, evidence and the next lead. See [PLAY.txt](PLAY.txt) for the full controls and save locations.

## Explore the cove

| Place | What to try |
| --- | --- |
| Lighthouse | Search the chart room, climb the spiral stair, restore the dynamo and steer the lamp. Use A/D to turn and W/S to tilt. Keep the ship in the beam for two seconds. |
| Shore and village | Trace the marks near the tide pool, read the signpost, sound the harbour horn and look for the memorial by Keepers Hall. |
| The Marlin | Wind down the gangplank, board the ship and search the navigator's cabin. At the helm, turn with A/D, set a bearing with E and step away with S. |
| Clocktower | Repair the movement and use the pendulum and music roll to play the bells. |
| Tunnel and flooded archive | Open the sluice, set the pump, drain the stacks and release the vault door. Bring the logbook back to the memorial. |
| Salt glasshouse and tide observatory | Water the linked plants, aim the telescope and send a signal. Return to the memorial with both discoveries for the second ending. |

The shore, square, glasshouse and observatory can be explored before the rescue. The ship must dock before you can board it. Both endings leave the world open for exploration.

## What the two builds share

Both builds use the same C++ code under `Source/CipherCove/`. The scene builders in `Island.cpp` and `District.cpp` use `Geometry.h` to create the world at runtime. `Cove.cpp` and `Voyage.cpp` manage walkable surfaces, interactions, animated mechanisms, journal entries, inventory and endings. The COVE3 checkpoint stores partial puzzles and accepts COVE2 lighthouse saves. The browser game in the parent directory has independent progress.

- The **standalone build** uses raylib 5.5, OpenGL and custom shaders. It includes a title screen, pause menu, animated waves, clouds, moon, rain, glow and lightning. The screenshots above are from this version.
- The **Unreal Engine 5.5 project** uses the Procedural Mesh Component plugin, a generated material, engine lighting, fog, a camera pawn and a native HUD. It opens directly in the investigation when Play begins. The Unreal sky and sea use simpler surfaces. Its presentation differs from the standalone renderer. The Unreal integration has not been compiled or run in the development environment.

## Unreal Engine on Windows

Install Unreal Engine 5.5 and Visual Studio 2022 with Game development with C++, the Windows SDK and the engine prerequisites. Run the following from this folder in PowerShell.

```powershell
.\Tools\Build-Unreal.ps1 -UE "C:\Program Files\Epic Games\UE_5.5"
```

Alternatively, generate Visual Studio project files from `CipherCove.uproject`, build the Development Editor target for Win64 and open the project in Unreal Editor. Leave the Python Editor Script and Editor Scripting Utilities plugins enabled. The startup script `Content/Python/init_unreal.py` imports the grain texture and builds `/Game/Generated/M_Watch` once. If necessary, run that script from the editor's Python script menu. Wait for shader compilation.

The editor starts on the empty engine Entry map. Press **Play**. The configured game mode creates the player and assembles the island. On a fresh investigation press **H** before your first discovery to start at the harbour. The Unreal checkpoint is `Saved/Watch.sav`. Stop Play and move that file aside to reset it.

To build a Windows Development package, close the editor, then run the following command.

```powershell
.\Tools\Build-Unreal.ps1 -UE "C:\Program Files\Epic Games\UE_5.5" -Package
```

The package target is `build/Unreal`. Validate the material, default game mode, controls, lighting and save reload on a real Unreal installation before distribution.

## Rebuild the standalone edition

From this folder on Linux, run the route test with a C++17 compiler.

```sh
./Tools/build.sh test
```

The test walks from the pier to the lamp and back, boards the Marlin, opens the vault and returns to the village using movement, camera and interaction commands. It exercises all 46 interactions beyond the lighthouse, both endings, wrong puzzle inputs, physical barriers, older saves and partial checkpoints.

Download the [raylib 5.5 release](https://github.com/raysan5/raylib/releases/tag/5.5) for the target, and extract it. Set RAYLIB to the directory containing include and lib. The Windows cross-build also uses the [LLVM MinGW UCRT toolchain](https://github.com/mstorsjo/llvm-mingw/releases/tag/20250114) with its bin directory on PATH.

```sh
RAYLIB=/path/to/raylib-5.5_linux_amd64 ./Tools/build.sh linux
RAYLIB=/path/to/raylib-5.5_win64_mingw-w64 ./Tools/build.sh win64
```

The self-contained application folders appear under `build/linux` and `build/win64`. Each executable needs the two asset folders next to it. For development, compiling with `-DCOVE_SURVEY` also enables the `--survey` screenshot fixture.

The original material samples and mono sound bank are included. Regenerate them with `python Tools/field.py` using NumPy, SciPy and Pillow. EB Garamond and DM Sans are distributed under the SIL Open Font License. The notices for both fonts, raylib and LLVM are included in `Standalone/`.
