# Building Ashen Vow · The Reforged Armory

For the ready-to-play game, [download the Windows ZIP](https://github.com/xLillium/astrhades/releases/download/v0.5.0/AshenVow-Descent-Windows-x64.zip) and follow the [quick start](../README.md#play). To work on combat, room generation or saves, [run the simulation tests](../README.md#run-the-combat-tests) with a standalone C++17 compiler.

The game uses C++17, MSVC x64, CMake 3.20 or newer, Ninja, a Windows SDK and the static Release build of [Wicked Engine 0.72.157](https://github.com/turanszkij/WickedEngine/tree/42f03d3b89adf2afe6087555b8d96e6399a24dd2). The game repository includes its runtime artwork, textures and sound. You can build and play without Python.

## Creatures, guardians and travelers

[Studio](studio.md), the [Bestiary](field-guide.md#meet-the-cast) and all three realms load the same eleven GLBs from [assets/characters](../assets/characters). Keep their filenames and the [portrait atlas](../assets/art/bestiary.png) together. The game reads embedded textures and animation tracks directly. Two worker jobs decode the assets during startup. The row on the loading screen fills as the renderer registers each character.

To regenerate a character or compare the runtime skeleton to its Blender counterpart, see [Building the cast](../tools/atelier/README.md). Playing and compiling require neither Blender nor network access once the prerequisites and assets are present.

## Hero assets

The game loads the [Pass 2 Baku scene](../assets/characters/hero/AshenVow.wiscene) at startup. Keep `dawnfire.glb`, `rose_talon.glb` and `meridian.glb` in [assets/weapons](../assets/weapons). The hero carries four 4K maps and each weapon carries four 2K maps. The same dagger mesh attaches to both gloves. The [scarf](../src/scarf.cpp) adds the two moving tails to the cowl in the scene. The [hero guide](../assets/characters/hero/README.md) explains how to inspect the skeleton and rebuild the archive with the matching Wicked Editor glTF importer.

### Regenerate the directional clips

This step is optional. The repository includes all 21 takes in both the editable GLB and the native scene. The [sixteen movement recipes](../art/steps.json) describe a walk and a run in each of eight directions. [The offline packer](../tools/bake_footwork.py) uses the MotionBricks environment and the external `motionbricks_bake.py` helper from the `motionbricks-anim-baker` skill. Neither tool is bundled with the game.

From the project root in PowerShell, point the two paths at your local installations. The baker needs NumPy and SciPy in its Python environment.

```powershell
$root = (Get-Location).Path
$baker = "$env:USERPROFILE\.codex\skills\motionbricks-anim-baker\scripts"
$motion = "$env:USERPROFILE\tools\motionbricks"
uv --directory $motion run python "$root\tools\bake_footwork.py" --scripts $baker --work "$root\build\steps"
```

The packer synthesizes four cycles of each gait, checks both retargeted variants, aligns the foot contacts and removes horizontal travel. The game supplies that travel after resolving collisions. Each loop has a duplicate endpoint and uses a 30 Hz clock. Inspect `build\steps\character_all_anims.glb` before replacing the source under `assets\characters\hero`. Use `--reuse` to repack matching cached takes. Follow [Rebuild the runtime scene](../assets/characters/hero/README.md#rebuild-the-runtime-scene) to bake and check the archive.

## Use an existing engine build

Open an **x64 Native Tools Command Prompt for Visual Studio** in the game repository. Set `WICKED_HOME` to the **parent** of the Wicked Engine checkout named `source`. The default is `%USERPROFILE%\tools\WickedEngine`.

```bat
set "WICKED_HOME=%USERPROFILE%\tools\WickedEngine"
.\Build.bat
ctest --test-dir build --output-on-failure
.\Play.bat
```

[Build.bat](../Build.bat) uses `%WICKED_HOME%\msvc_env.bat` when present. Otherwise it uses the developer prompt's compiler and tools. These paths are relative to `WICKED_HOME`.

```text
source/
  Editor/
    tiny_gltf.h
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

[Packaging](../tools/package.ps1) writes the following files under `release\v0.5.0`.

- `AshenVow-Descent-Windows-x64.zip` contains the game, `Play.bat`, `Studio.bat`, controls, runtime assets, precompiled DX12 shaders, compiler DLL and notices. It leaves out personal saves, preferences, logs, test captures and shader dependency metadata.
- `SHA256SUMS.txt` covers the ZIP and any recorded videos in the same folder. After recording, run `.\tools\package.ps1 -ChecksumsOnly` to refresh the list while preserving the verified ZIP.

For a local test that preserves existing release files, use `-OutputDirectory build\candidate` with the packaging script and `-Package "build\candidate\AshenVow-Descent-Windows-x64.zip"` with the verification and session check scripts.

[Verification](../tools/verify.ps1) extracts the ZIP into a new directory under `build`, compares the hashes of the executable, all twelve runtime characters and the three weapon files, and launches the game from outside the extracted folder. The Armory check requires a successful load message for each GLB and a full-view image for each weapon. This catches a silent switch to procedural geometry. The checks include a shutdown during decoding, a deliberate role mismatch in a disposable copy, pose and foot contact tests, four captures per Bestiary entry, and the two live visitor encounters. The test needs working DirectX 12 and audio devices. The optional `-LaunchChecks 12` starts twelve fresh processes before the playthrough, cycling through four resolutions. Each must produce a new, correctly sized image with **Begin** selected. Driver caches stay intact. Use `-Soak` for a full Ember III descent, denser sampling in Studio and six consecutive outcomes in one process.

The Studio check launches `Studio.bat`, examines all twelve lineup cards, rewinds a combo, saves an annotated still and decodes the resulting 26-frame GIF. The second pass opens every indexed take. Use `.\tools\verify.ps1 -OnlyStudio` to run these checks alone. Add `-Soak` to sample 23 points per take instead of four.

The [session check](../tools/session-check.ps1) drives the normal Windows game and Studio with keyboard messages and a private profile in the extraction folder. The optional `-CloseDuringStartup` closes three fresh windows at different points during startup. Each must exit cleanly without creating a run checkpoint. On slower hardware, increase the initial wait with `-StartupSeconds 20`. See the [earlier save upgrade tests](cast-verification.md#saved-games) for the v0.4.0 results.

### v0.5.0 results

The [Windows ZIP](https://github.com/xLillium/astrhades/releases/download/v0.5.0/AshenVow-Descent-Windows-x64.zip) contains **509 files** including **394 compiled shaders**. It measures **416,645,329 bytes** (397.34 MiB). The extracted executable and player guide both identify v0.5.0.

**ZIP SHA-256** `e30c1b4644d89b2c79843c54c971fb747e80f37037d2bd7c1646e05b25cb7baf`

| Check | Result |
|---|---|
| Release build | `Build.bat` completed with MSVC x64. The packaged executable matched the local build byte for byte. |
| CPU tests | 3,179,784 combat checks, 666,056 Studio checks and 5,793 GIF checks passed. |
| Hero | The native scene matched the Pass 2 bake. The editable GLB contains 68,048 triangles, 66 joints, 21 clips and four 4096 × 4096 maps. |
| Weapon attachments | All three packaged GLBs matched their source hashes. The game logged 31,750 triangles for Dawnfire, 28,860 per Rose Talon and 31,252 for Meridian. Each GLB contains four 2048 × 2048 maps. |

The extracted package passed four title launches from 1280 × 720 through 1920 × 1080. The Balanced Oathbound tour finished with 88 kills, 13 perfect dodges and 158 health. It passed 10,923 live checks and the verifier inspected 58 gameplay captures across all three realms.

The Ember III tour verified all three rematch warnings and attacks. It finished with 94 kills, 15 perfect dodges and 158 health, passing 12,228 live checks.

The Armory passed 1,260 live checks and the pose study captured 53 views. Six movement tests passed 75,302 checks. Studio verified all twelve cast cards, reversed a combo and exported an annotated PNG and a 26-frame GIF. The library sweep covered all 358 takes at four points each. The Bestiary check inspected 44 captures. Controller input was simulated.

Testing used one Windows PC with a GeForce RTX 2080 Ti and Wicked Engine 0.72.157. The [v0.4.0 cast report](cast-verification.md) covers the earlier Blender comparisons and save upgrades.

### Check a saved descent from v0.3.0

Place the [published v0.3.0 ZIP](https://github.com/xLillium/astrhades/releases/download/v0.3.0/AshenVow-Descent-Windows-x64.zip) in `release\v0.3.0` and package the current game. Run this from the repository root in PowerShell.

```powershell
.\tools\session-check.ps1 -UpgradeFrom030 -StartupSeconds 12
```

The script checks the earlier ZIP against its [published hash](https://github.com/xLillium/astrhades/releases/download/v0.3.0/SHA256SUMS.txt), extracts both versions separately and saves an Afterimage run in v0.3.0. With that checkpoint present it opens Studio, searches for Thessa, writes a note, reopens the review and exports a loop. The current game visits the Bestiary and Practice before using Continue. The test compares checkpoint hashes, waits for defeat and starts a fresh descent. Inspect `continued.png`, `hero.png` and `build.png` in the printed directory to see the room, hero and blessing.

### Check a saved descent from v0.2.0

For the older [v0.2.0 game](https://github.com/xLillium/astrhades/releases/tag/v0.2.0), put its archive in `release\v0.2.0` and substitute `-UpgradeFrom020`.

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
| `--bestiary` | Render the eleven entries in four views each. Add `--subject=1` to inspect just the first one. |
| `--visitors` | Enter both havens, switch presentations, choose a keepsake and return to the player |
| `--verify-cast --cast-stress --frames=135` | Check clips, planted feet and pose changes across three simulated descents |
| `--studio --studio-check` | Exercise the lineup, search, preview, timeline, annotations and exports |
| `--studio --studio-sweep --framing --more-samples` | Open the complete library and check framing at 23 points per take |
| `--rehearse --bestiary --ultra` | Inspect the cast reel with sample frames |
| `--title` | Load the engine, capture the title and exit |
| `--menus` | Title, Armory, Reliquary, settings, controls and pause |
| `--hero` | Preview all combos, check both Talons in profile, rotate a frozen spin, save a full-view PNG, enter a run and exercise Photo Mode |
| `--strike --ultra` | Orbit Dawnfire's first live swing in Photo Mode. Use `--talons` or `--meridian` for the other attachments. |
| `--practice` | Enter from the Armory with a saved run, try keyboard, mouse and simulated XInput controls, then resume the saved chamber |
| `--footwork` | Sixteen movement studies with two boot samples per frame in `bin\footwork.csv`. Add `--walk` or `--side` to change speed or camera. |
| `--footwork --scan` | Test 768 steady gaits, 768 starts and stops and 408 turns, including sustained rotation. Writes `footwork-scan.csv`, `start-scan.csv` and `pivot-scan.csv` in `bin`. |
| `--footwork --combos --scan` | Test 7,344 strikes with eight different entry points in the stride. The last two shots interrupt the spin with a dash. Add `--trace-only` to any footwork check to skip PNG output. |
| `--footwork --dashes --scan` | Check eight dodges with a fixed heading and sweep 1,344 landing cases. Add `--meridian` or `--talons` to change the rendered loadout. |
| `--footwork --body --scan` | Sample 12,960 upper-body poses across three loadouts, including twelve seconds at rest, all travel directions, reversals and combat transitions. `cancel-scan.csv` records 528 interruptions at 60 and 120 Hz. |
| `--footwork --reactions --scan` | Check hit-stop, recovery, cancellation and the full mesh during an interrupted defeat |
| `--breakage` | Inspect urn fragments, reduced motion, isolation in Photo Mode, pursuit, launch and landing |
| `--poses` | Render 720 frames and save 53 posed studies of the three weapons, hands, movement, dash, casts and combos |
| `--fast` or `--ultra` | Select a graphics preset during any renderer check. The default is Balanced. |
| `--inputs` | Keyboard, mouse, simulated controller, journal, resize, resume and oath selection |
| `--idle` | Death without player input |
| `--soak` | Consecutive runs with different weapons and input policies |
| `--gallery` | Staged snapshots for reviewing specific scenes, powers, UI and hazards |

Run one mode at a time. Each process resets the shared log on startup and writes the result at shutdown. The ZIP verifier keeps a separate log for each test in its extraction directory.

### Read the movement traces

Use the directory printed after **Testing** at the start of verification. Pass its parent, the folder containing the logs and CSV files, to [the motion report](../tools/footwork_report.py). This uses only the Python standard library.

```powershell
$check = Get-ChildItem .\build -Directory -Filter 'Release check *' |
    Sort-Object LastWriteTime -Descending | Select-Object -First 1
python tools/footwork_report.py $check.FullName
```

You can also pass a `footwork.csv` from a full 1,920-frame walk or run. The same tool reads `footwork-scan.csv` from the body and combo scans and `cancel-scan.csv` from the body scan. The report measures how far a boot moves during contact at 60 Hz. It includes the roll from heel to forefoot. The body table shows how far the shoulders turn, the number of directions in which they turn against the hips, and the mean trunk pitch when moving straight back. The reversal table measures movement relative to the hero, excluding travel through the room. For interruptions the report prints the largest angular changes in the hips, shoulders and gaze at each display rate. For combos it reports the largest contact shifts at two sole heights, 15 mm through a roll and 6 mm under load. [See the method and results](hero-verification.md).

### Check combat balance

The optional [balance report](../tests/balance.hpp) runs 1,728 simulations on the CPU. It prints wins for each combination of weapon, difficulty and input policy. The report uses seeds 203 through 238, Sunfall and no permanent upgrades.

```bat
.\build\CombatTests.exe --balance
```

## Record gameplay

For v0.5.0, the five source takes and the trailer all decoded end to end as 1920 × 1080 H.264 at 60 fps with stereo AAC. The scan found no frames with 98% or more of their pixels below luma 32. The 48-second trailer uses 21 shots, 360 sound cues and a closing title card.

| Recording | Video frames | Time |
|---|---:|---:|
| [Full descent](https://github.com/xLillium/astrhades/releases/download/v0.5.0/AshenVow-Descent-gameplay.mp4) | 14,353 | 3:59.22 |
| [Bestiary](https://github.com/xLillium/astrhades/releases/download/v0.5.0/AshenVow-Cast.mp4) | 1,320 | 0:22 |
| [Hero](https://github.com/xLillium/astrhades/releases/download/v0.5.0/AshenVow-Hero.mp4) | 1,440 | 0:24 |
| [Rose Talons](https://github.com/xLillium/astrhades/releases/download/v0.5.0/AshenVow-Talons.mp4) | 1,080 | 0:18 |
| [Footwork](https://github.com/xLillium/astrhades/releases/download/v0.5.0/AshenVow-Footwork.mp4) | 1,200 | 0:20 |
| [Trailer](https://github.com/xLillium/astrhades/releases/download/v0.5.0/AshenVow-Descent-showcase.mp4) | 2,880 | 0:48 |

The recorded pilot took Dawnfire through both havens on seed `37031`, chose 15 gifts and finished with 89 kills and 158 health. It pauses for the menus and makes different choices from the verification tour. The encoder uses a fixed simulation step, so playback speed does not measure real-time performance.

For the 22-second [cast reel](https://github.com/xLillium/astrhades/releases/download/v0.5.0/AshenVow-Cast.mp4), use `python tools/record.py --cast --width=1920 --height=1080`. The Bestiary camera moves around each actor for two seconds. The game writes `bin\take-cast.tsv` and the recorder saves `AshenVow-Cast.mp4`.

For the 20-second movement reel, run `python tools/record.py --footwork --width=1920 --height=1080`. The 1,200-frame take follows all three loadouts through the Cinderworks, Drowned Halls and Eclipse Gardens, then shows two staged encounters using the regular combat simulation. The camera, inputs and timing are scripted. The lateral dodge and parts of the fights run at half speed. The MP4 goes to `release\v0.5.0\AshenVow-Footwork.mp4` and its audio cues to `bin\take-motion.tsv`. Use `--qa --rehearse --movement-reel --ultra` on the game executable for stills without video encoding.

The [movement loop](media/underworld-footwork.gif) uses zero-based frames 61–183 and 260–424 of that recording. This PowerShell command produces 96 frames at 544 × 306 and 20 fps.

```powershell
$edit = '[0:v]trim=start_frame=61:end_frame=184,setpts=PTS-STARTPTS[v0];' +
        '[0:v]trim=start_frame=260:end_frame=425,setpts=PTS-STARTPTS[v1];' +
        '[v0][v1]concat=n=2:v=1:a=0,fps=20,scale=544:-2:flags=lanczos,split[a][b];' +
        '[a]palettegen=stats_mode=diff:reserve_transparent=0[p];' +
        '[b][p]paletteuse=dither=bayer:bayer_scale=3:diff_mode=rectangle'
ffmpeg.exe -y -i .\release\v0.5.0\AshenVow-Footwork.mp4 -an -filter_complex $edit -loop 0 .\docs\media\underworld-footwork.gif
```

For a 24-second close look at the hero, run `python tools/record.py --hero --width=1920 --height=1080`. It records the three weapon combos, an opening battle and a Photo Mode orbit in one take on Ultra. The result is `release\v0.5.0\AshenVow-Hero.mp4` with a separate cue sheet in `bin\take-hero.tsv`.

Run `python tools/record.py --talons --width=1920 --height=1080` for the 18-second Rose Talons take. It turns the hero from the front to profile in full view, plays the combo at quarter speed and orbits the crossed finish in a real fight. It writes `AshenVow-Talons.mp4` in the same folder and `bin\take-talons.tsv`.

The [Armory loop](media/rose-talons.gif) uses frames 56 through 370 inclusive of the 60 fps Talons recording. Crop the middle of the full-view shot and make a 560 × 420 loop at 25 fps.

```powershell
$rose = '[0:v]trim=start_frame=56:end_frame=371,setpts=PTS-STARTPTS,crop=1440:1080:240:0,' +
        'fps=25,scale=560:-2:flags=lanczos,split[a][b];' +
        '[a]palettegen=stats_mode=diff:reserve_transparent=1[p];' +
        '[b][p]paletteuse=dither=bayer:bayer_scale=4:diff_mode=rectangle'
ffmpeg.exe -y -i .\release\v0.5.0\AshenVow-Talons.mp4 -an -filter_complex $rose -loop 0 .\docs\media\rose-talons.gif
```

To review the same 5.25 seconds with audio, run this from the repository root after recording at 1920 × 1080.

```powershell
ffmpeg.exe -i .\release\v0.5.0\AshenVow-Talons.mp4 `
  -vf "trim=start_frame=56:end_frame=371,setpts=PTS-STARTPTS,crop=1440:1080:240:0" `
  -af "atrim=start=0.93333333:end=6.18333333,asetpts=PTS-STARTPTS,afade=in:st=0:d=0.13,afade=out:st=4.96:d=0.29" `
  -c:v libx264 -preset slow -threads 5 -crf 15 -pix_fmt yuv420p -profile:v high -level 4.2 `
  -colorspace bt709 -color_trc bt709 -color_primaries bt709 `
  -c:a aac -ac 2 -ar 48000 -b:a 192k -movflags +faststart .\build\Rose-Talons.mp4
```

### Recreate the release videos

On Windows, start in the repository root with a built game, Python, NumPy, FFmpeg and ffprobe on the path. Package the game first. Each recording writes an MP4 to the release folder and a matching cue sheet under `bin`. Keep each pair together and let each command finish before starting the next one.

```powershell
python tools/record.py --ultra --width=1920 --height=1080
python tools/record.py --cast --width=1920 --height=1080
python tools/record.py --hero --width=1920 --height=1080
python tools/record.py --talons --width=1920 --height=1080
python tools/record.py --footwork --width=1920 --height=1080
python tools/showcase.py
python tools/showcase.py --readme-loop
.\tools\package.ps1 -ChecksumsOnly
```

The first command streams the entire descent from the DX12 swap chain. Recording and rehearsal use half-strength fades at gates and arrivals so the room stays visible. Normal play keeps the original fades. The [edit list](../tools/showcase.py) intercuts it with the cast, Armory and movement reels and remixes the game's sound cues over a continuous score. All six videos go to `release\v0.5.0`. The editor checks the frame rate and frame count of each source against its cue sheet. Pass `--cues <directory>` to read archived cue sheets from another folder.

The [README loop](media/living-underworld.gif) pairs each weapon with a guardian battle. Each shot gets its own palette. Review the cut points after changing combat or pilot timing. The [movement](media/underworld-footwork.gif) and [Talons](media/rose-talons.gif) loops use the two FFmpeg commands above.

## Optional production tools

The generators below overwrite their own assets. You can play and build the game without running them.

| Tool | Purpose | Dependencies |
| :--- | :--- | :--- |
| [forge_surfaces.py](../tools/forge_surfaces.py) | Mosaic, normal maps, stone and lava | Python, NumPy, SciPy, Pillow |
| [realm_materials.py](../tools/realm_materials.py) | Water, celestial river, inlaid floors and relief | Python, NumPy, SciPy, Pillow |
| [engrave.py](../tools/engrave.py) | Interface ornaments | Python, NumPy, Pillow |
| [score.py](../tools/score.py) | Original music, ambience and effects | Python, NumPy, SciPy, FFmpeg |
| [descent_score.py](../tools/descent_score.py) | New arrangements, ambiences and gameplay cues | Python, NumPy, SciPy, FFmpeg |
| [Atelier](../tools/atelier/README.md) | Build and inspect the eleven cast GLBs and Bestiary portraits | Blender 5.3.1 with bundled NumPy |
| [bake_footwork.py](../tools/bake_footwork.py) | Retarget, align and pack the directional cycles | MotionBricks environment and baker, Python, NumPy, SciPy |
| [footwork_report.py](../tools/footwork_report.py) | Summarize boot contacts, posture, combos and interruptions | Python standard library |
| [record.py](../tools/record.py) | Game capture and stereo mix | Windows, built game, Python, NumPy, FFmpeg |
| [showcase.py](../tools/showcase.py) | 48-second trailer and gameplay GIF | Five recordings with cue sheets, Python, NumPy, FFmpeg and ffprobe |
