# Cipher Cove · The Last Watch

This first-person chapter takes place during the storm that stranded the Marlin. Walk up the pier, search the keeper's desk, follow the spiral stair, investigate the cellar and guide the ship home. Inspect the wireless after the rescue for a lead into the next mystery.

The tower has a chart room, two stair flights, the keeper's berth, a concealed dynamo room and an operating signal lamp. The entire location stays loaded. The earlier browser investigation remains in the parent repository, with independent saves.

## Play

The packaged standalone edition runs on Windows x64 or Linux x64 with OpenGL 3.3. Extract the entire folder, launch the executable and press Enter. Read [PLAY.txt](PLAY.txt) for controls and save locations. There is intermittent lightning. The game includes synthesized rain, bells and thunder. Radio dialogue is subtitled.

Walk with WASD and look with the mouse. The small reticle turns gold within reach of an object. Use E to operate it. Look down into drawers. F toggles the flashlight. Tab shows your notes, discoveries and next lead. At the wheel, turn with A and D and tilt with W and S. Hold the ship in the beam for two seconds. The last signal leaves the world open for exploration.

## What the two builds share

Both use the same C++ scene generator in `Source/CipherCove/Island.cpp` and simulation in `Cove.h` and `Cove.cpp`. These define the geometry, walking surfaces, target selection, prop movement, inventory, radio messages, breaker sequence, rescue and checkpoint format. All geometry is built at runtime. The engine integrations draw this data independently.

- The **standalone build** uses raylib 5.5, OpenGL and custom shaders. It includes a title screen, pause menu, animated waves, clouds, moon, rain, glow and lightning. The screenshots and walkthrough are from this version.
- The **Unreal Engine 5.5 project** uses the Procedural Mesh Component plugin, a generated material, engine lighting, fog, a camera pawn and a native HUD. It opens directly in the investigation when Play begins. The Unreal sky and sea use simpler surfaces. Its presentation differs from the standalone renderer. The Unreal integration has not been compiled or run in the development environment.

## Unreal Engine on Windows

Install Unreal Engine 5.5 and Visual Studio 2022 with Game development with C++, the Windows SDK and the engine prerequisites. Run the following from this folder in PowerShell.

```powershell
.\Tools\Build-Unreal.ps1 -UE "C:\Program Files\Epic Games\UE_5.5"
```

Alternatively, generate Visual Studio project files from `CipherCove.uproject`, build the Development Editor target for Win64 and open the project in Unreal Editor. Leave the Python Editor Script and Editor Scripting Utilities plugins enabled. The startup script `Content/Python/init_unreal.py` imports the grain texture and builds `/Game/Generated/M_Watch` once. If necessary, run that script from the editor's Python script menu. Wait for shader compilation.

The editor starts on the empty engine Entry map. Press **Play**. The configured game mode creates the player, who assembles the whole island at runtime. The Unreal checkpoint is `Saved/Watch.sav`. Stop Play and move that file aside to reset it.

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

This test walks from the pier to the lamp and back through ordinary movement and interaction commands. It checks the journal, open drawer, key, fuse, shelf, breaker failure and recovery, restoring a partial checkpoint and missing the ship with an incorrectly elevated beam.

Download the [raylib 5.5 release](https://github.com/raysan5/raylib/releases/tag/5.5) for the target, and extract it. Set RAYLIB to the directory containing include and lib. The Windows cross-build also uses the [LLVM MinGW UCRT toolchain](https://github.com/mstorsjo/llvm-mingw/releases/tag/20250114) with its bin directory on PATH.

```sh
RAYLIB=/path/to/raylib-5.5_linux_amd64 ./Tools/build.sh linux
RAYLIB=/path/to/raylib-5.5_win64_mingw-w64 ./Tools/build.sh win64
```

The self-contained application folders appear under `build/linux` and `build/win64`. Each executable needs the two asset folders next to it. For development, compiling with `-DCOVE_SURVEY` also enables the `--survey` screenshot fixture.

The original material samples and mono sound bank are included. Regenerate them with `python Tools/field.py` using NumPy, SciPy and Pillow. EB Garamond and DM Sans are distributed under the SIL Open Font License. The notices for both fonts, raylib and LLVM are included in `Standalone/`.
