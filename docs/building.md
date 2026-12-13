# Building Ashen Vow · The Descent

For the ready-to-play game, [download the Windows ZIP](https://github.com/xLillium/astrhades/releases/download/v0.2.0/AshenVow-Descent-Windows-x64.zip) and follow the [quick start](../README.md#play). To work on combat, room generation or saves, [run the simulation tests](../README.md#run-the-combat-tests) with a standalone C++17 compiler.

The game uses C++17, MSVC x64, CMake 3.20 or newer, Ninja, a Windows SDK and the static Release build of [Wicked Engine 0.72.157](https://github.com/turanszkij/WickedEngine/tree/42f03d3b89adf2afe6087555b8d96e6399a24dd2). The game repository includes its runtime artwork, textures and sound. You can build and play without Python.

## Hero assets

The 0.3 build loads [the native scene](../assets/characters/hero/AshenVow.wiscene) at startup. The [hero guide](../assets/characters/hero/README.md) explains how to inspect the skeleton and rebuild the archive with the matching Wicked Editor glTF importer. The 0.2.0 download predates these changes.

## Use an existing engine build

Open an **x64 Native Tools Command Prompt for Visual Studio** in the game repository. Set `WICKED_HOME` to the **parent** of the Wicked Engine checkout named `source`. The default is `%USERPROFILE%\tools\WickedEngine`.

```bat
set "WICKED_HOME=%USERPROFILE%\tools\WickedEngine"
.\Build.bat
.\build\CombatTests.exe
.\Play.bat
```

[Build.bat](../Build.bat) uses `%WICKED_HOME%\msvc_env.bat` when present. Otherwise it uses the developer prompt's compiler and tools. These paths are relative to `WICKED_HOME`.

```text
source/
  WickedEngine/
    WickedEngine.h
    shaders/
  build/WickedEngine/
    WickedEngine.lib
    Jolt.lib
    LUA/LUA.lib
    Utility/Utility.lib
    dxcompiler.dll
```

The [CMake project](../CMakeLists.txt) puts the executable in `bin` and copies any shader binaries already present in the engine's Windows template. On a clean build the first launch compiles the missing shaders. Give the loading screen time to finish. Later launches reuse the cache.

## Prepare Wicked Engine once

Skip this section if you already have the layout above. These commands use the same engine revision, compiler settings and Ninja folder layout as the release. Start in the game repository with Git, CMake, Ninja and `cl.exe` on your path. Choose an empty location for the engine checkout.

```bat
set "WICKED_HOME=%USERPROFILE%\tools\WickedEngine"
git clone https://github.com/turanszkij/WickedEngine.git "%WICKED_HOME%\source"
git -C "%WICKED_HOME%\source" checkout --detach 42f03d3b89adf2afe6087555b8d96e6399a24dd2
```

The release machine used MSVC 19.29 and Windows SDK 10.0.19041. With that older SDK, put Microsoft's [d3dcommon.h](https://github.com/microsoft/DirectX-Headers/blob/main/include/directx/d3dcommon.h) in `%WICKED_HOME%\sdk_overlay` so Wicked Engine's DirectX headers see the newer definitions. The next command uses the overlay only if it exists.

```bat
if exist "%WICKED_HOME%\sdk_overlay\d3dcommon.h" set "INCLUDE=%WICKED_HOME%\sdk_overlay;%INCLUDE%"
cmake -S "%WICKED_HOME%\source" -B "%WICKED_HOME%\source\build" -G Ninja ^
  -DCMAKE_BUILD_TYPE=Release -DCMAKE_C_COMPILER=cl -DCMAKE_CXX_COMPILER=cl ^
  -DWICKED_DYNAMIC_LIBRARY=OFF -DWICKED_EMBED_SHADERS=OFF ^
  -DWICKED_EDITOR=OFF -DWICKED_TESTS=OFF -DWICKED_IMGUI_EXAMPLE=OFF ^
  -DWICKED_WINDOWS_TEMPLATE=ON
cmake --build "%WICKED_HOME%\source\build" --target offlineshadercompiler --parallel 6
.\Build.bat
.\Play.bat
```

Building `offlineshadercompiler` pulls in the static engine and copies `dxcompiler.dll` next to it. The game uses a single-configuration Release build. A Visual Studio multi-configuration build places libraries in different directories.

## Reproduce a run

Rooms, enemies and card offers derive from a 32-bit seed. The map and results screen print it in hexadecimal. Pass either decimal or hexadecimal with `--seed` to fix the route for new runs in that session.

```bat
.\Play.bat --seed=37031
```

This is the seed used in the [recorded descent](field-guide.md#play-the-recorded-route). A different build, patron affinity, weapon choice or redraw can change what you see. **Continue** always uses the seed stored in the save. To return to random seeds, launch without the flag.

## Package and verify

After building, run these commands from the game repository in PowerShell. A scripted descent warms the shader cache. Wait for it to finish before packaging.

```powershell
$game = Start-Process .\bin\AshenVow.exe -WindowStyle Hidden -ArgumentList '--qa --tour' -Wait -PassThru
if ($game.ExitCode -ne 0) { throw 'See bin\run.txt' }
.\tools\package.ps1
.\tools\verify.ps1 -Soak -LaunchChecks 12
.\tools\session-check.ps1 -CloseDuringStartup
```

[Packaging](../tools/package.ps1) writes the following files under `release\v0.3.0`.

- `AshenVow-Descent-Windows-x64.zip` contains the game, launcher, controls, runtime assets, precompiled DX12 shaders, compiler DLL and notices. It leaves out personal saves, preferences, logs, test captures and shader dependency metadata.
- `SHA256SUMS.txt` covers the ZIP and any recorded videos in the same folder. Run the package script again after recording to update the checksums.

[Verification](../tools/verify.ps1) extracts the ZIP into a new directory under `build`, compares the executable hash and launches the game from outside the extracted folder. The test needs working DirectX 12 and audio devices. The optional `-LaunchChecks 12` starts twelve fresh processes before the playthrough, cycling through four resolutions. Each must produce a new, correctly sized image with **Begin** selected. Driver caches stay intact. Use `-Soak` for a full Ember III descent and six consecutive outcomes in one process. The [session check](../tools/session-check.ps1) runs the regular game twice in hidden windows. The optional `-CloseDuringStartup` first closes three newly created game windows at different points during startup. Each must exit cleanly without creating a run checkpoint. It sends keyboard messages to the two processes by window class and process ID and captures F12 frames for inspection. Its profile lives in the temporary extraction folder. It checks the captured first menu row for a selection before starting. On slower hardware, increase the initial wait with `-StartupSeconds 20`. See the [hero build verification](hero-verification.md) for measured results. The [v0.2.0 report](verification.md) covers the earlier public release.

### Inspect a build

The game’s `--qa` mode uses an isolated in-memory profile, a fixed simulation step and an uncapped render loop. It writes metrics to `bin\run.txt` and PNGs to `screenshots`. For example, run the following to inspect a playthrough with the twin blades.

```powershell
Start-Process .\bin\AshenVow.exe -ArgumentList '--qa --tour --talons --width=1440 --height=810' -WindowStyle Hidden -Wait
Get-Content .\bin\run.txt -TotalCount 8
```

| Mode | Coverage |
| :--- | :--- |
| `--tour` | Automated combat, powers, merchants, portals, travelers and all three guardians |
| `--tour --ember` | Ember III from an isolated profile, including warning and impact captures for the three rematches |
| `--rehearse` | The showcase route with menus and longer holds, captured as sample frames |
| `--title` | Load the engine, capture the title and exit |
| `--menus` | Title, Armory, Reliquary, settings, controls and pause |
| `--hero` | Preview all combos, check both Talons in profile, rotate a frozen spin, save a full-view PNG, enter a run and exercise Photo Mode |
| `--poses` | Render 720 frames and save 53 posed studies of the three weapons, hands, movement, dash, casts and combos |
| `--fast` or `--ultra` | Select a graphics preset during any renderer check. The default is Balanced. |
| `--inputs` | Keyboard, mouse, simulated controller, journal, resize, resume and oath selection |
| `--idle` | Death without player input |
| `--soak` | Consecutive runs with different weapons and input policies |
| `--gallery` | Staged snapshots for reviewing specific scenes, powers, UI and hazards |

Run one mode at a time. Each process resets the shared log on startup and writes the result at shutdown. The ZIP verifier keeps a separate log for each test in its extraction directory.

### Check combat balance

The optional [balance report](../tests/balance.hpp) runs 1,728 simulations on the CPU. It prints wins for each combination of weapon, difficulty and input policy. The report uses seeds 203 through 238, Sunfall and no permanent upgrades.

```bat
.\build\CombatTests.exe --balance
```

## Record gameplay

For a 24-second close look at the hero, run `python tools/record.py --hero --width=1920 --height=1080`. It records the three weapon combos, an opening battle and a Photo Mode orbit in one take on Ultra. The result is `release\v0.3.0\AshenVow-Hero.mp4` with a separate cue sheet in `bin\take-hero.tsv`.

Run `python tools/record.py --talons --width=1920 --height=1080` for the 18-second Rose Talons take. It turns the hero from the front to profile in full view, plays the combo at quarter speed and orbits the crossed finish in a real fight. It writes `AshenVow-Talons.mp4` in the same folder and `bin\take-talons.tsv`.

The [Armory loop](media/rose-talons.gif) uses frames 56 through 370 inclusive of the 60 fps Talons recording. To review the same 5.25 seconds with audio, run this from the repository root after recording at 1920 × 1080.

```powershell
ffmpeg.exe -i .\release\v0.3.0\AshenVow-Talons.mp4 `
  -vf "trim=start_frame=56:end_frame=371,setpts=PTS-STARTPTS,crop=1440:1080:240:0" `
  -af "atrim=start=0.93333333:end=6.18333333,asetpts=PTS-STARTPTS,afade=in:st=0:d=0.13,afade=out:st=4.96:d=0.29" `
  -c:v libx264 -preset slow -threads 5 -crf 15 -pix_fmt yuv420p -profile:v high -level 4.2 `
  -colorspace bt709 -color_trc bt709 -color_primaries bt709 `
  -c:a aac -ac 2 -ar 48000 -b:a 192k -movflags +faststart .\build\Rose-Talons.mp4
```

From the repository root on Windows with Python, NumPy and FFmpeg on the path, run the commands below in order. The first command captures the game’s swap chain and writes timing data to `bin\take.tsv`. The second command reads those cues and the full recording, so keep both from the same take.

```powershell
python tools/record.py --width=1920 --height=1080
python tools/showcase.py
.\tools\package.ps1
```

The output files are `AshenVow-Descent-gameplay.mp4` and `AshenVow-Descent-showcase.mp4` under `release\v0.3.0`. The [edit list](../tools/showcase.py) uses the game’s audio cues to find gates, guardian encounters and rewards on the Dawnfire route through seed 37031. Review the cuts after changing the pilot or combat timing.

## Optional production tools

The generators below overwrite their own assets. You can play and build the game without running them.

| Tool | Purpose | Dependencies |
| :--- | :--- | :--- |
| [forge_surfaces.py](../tools/forge_surfaces.py) | Mosaic, normal maps, stone and lava | Python, NumPy, SciPy, Pillow |
| [realm_materials.py](../tools/realm_materials.py) | Water, celestial river, inlaid floors and relief | Python, NumPy, SciPy, Pillow |
| [engrave.py](../tools/engrave.py) | Interface ornaments | Python, NumPy, Pillow |
| [score.py](../tools/score.py) | Original music, ambience and effects | Python, NumPy, SciPy, FFmpeg |
| [descent_score.py](../tools/descent_score.py) | New arrangements, ambiences and gameplay cues | Python, NumPy, SciPy, FFmpeg |
| [record.py](../tools/record.py) | Game capture and stereo mix | Windows, built game, Python, NumPy, FFmpeg |
| [showcase.py](../tools/showcase.py) | 48-second gameplay edit with synchronized sound | Full recording and cue sheet, Python, NumPy, FFmpeg |
