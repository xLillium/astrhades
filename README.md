<p align="center">
  <a href="https://github.com/xLillium/astrhades/releases/tag/v0.1.0"><img width="100%" src="docs/media/cover.webp" alt="Ashen Vow — an ivory-armored warrior beneath a burning eclipse"></a>
</p>

<p align="center">
  <strong>Ashen Vow</strong> is a single-player isometric arena fighter built with <a href="https://github.com/turanszkij/WickedEngine">Wicked Engine</a>.<br>
  Three waves guard a temple above a river of fire. <strong>Avar, the Sun Eater</strong> guards the last seal.
</p>

<p align="center">
  <a href="https://github.com/xLillium/astrhades/releases/download/v0.1.0/AshenVow-Windows-x64.zip"><img src="docs/media/windows.svg" width="262" alt="Download Ashen Vow for Windows x64, ZIP"></a>
  &nbsp;
  <a href="https://github.com/xLillium/astrhades/releases/download/v0.1.0/AshenVow-gameplay.mp4"><img src="docs/media/video.svg" width="214" alt="Download the complete 47-second gameplay recording, 1080p60 MP4"></a>
</p>

<p align="center">
  <a href="https://github.com/xLillium/astrhades/releases/tag/v0.1.0">v0.1.0</a> &nbsp;·&nbsp;
  Windows x64 &nbsp;·&nbsp; DirectX 12 &nbsp;·&nbsp; 42.6 MiB &nbsp;·&nbsp;
  <a href="#controls">Controls</a> &nbsp;·&nbsp;
  <a href="docs/building.md">Build from source</a>
</p>

<p align="center">
  <picture>
    <source media="(prefers-reduced-motion: reduce)" srcset="docs/media/melee.webp">
    <img width="100%" src="docs/media/iron-and-ash.webp" alt="Wave II gameplay. The warrior swings through a Titan’s warning circle, dashes past a Hound and fires Sunlance.">
  </picture>
  <br>
  <sub>Wave II &nbsp;◆&nbsp; Iron and Ash &nbsp; · &nbsp; <a href="https://github.com/xLillium/astrhades/releases/download/v0.1.0/AshenVow-gameplay.mp4">Full run with sound · 1080p60</a> &nbsp; · &nbsp; <a href="docs/verification.md#recording">How it was recorded</a></sub>
</p>

## Play

1. Download the [Windows build](https://github.com/xLillium/astrhades/releases/download/v0.1.0/AshenVow-Windows-x64.zip) and **extract the whole ZIP**.
2. Open **Ashen Vow**, double-click **`Play.bat`**, then choose **Begin**. You can also launch `bin\AshenVow.exe` directly.

The game runs offline. Keep `assets` and `bin` together. The release includes the game, score and precompiled shaders. GitHub’s **Source code** archives are for developers.

<details>
<summary>System requirements and troubleshooting</summary>

- Windows 10 or 11 x64, a DirectX 12 GPU and a CPU with AVX, F16C and FMA3.
- If Windows reports a missing Visual C++ runtime, install the [Microsoft x64 Redistributable](https://aka.ms/vs/17/release/vc_redist.x64.exe).
- On the first launch, let the illustrated loading screen finish while the graphics driver prepares the arena.
- To reset options, close the game and rename `bin\preferences.txt`. For launch problems, check `bin\log.txt`.
- This prototype is unsigned. Compare the [SHA-256 checksums](https://github.com/xLillium/astrhades/releases/download/v0.1.0/SHA256SUMS.txt) with the output of `Get-FileHash .\AshenVow-Windows-x64.zip` in PowerShell.

</details>

## Controls

| Action | Keyboard and mouse | Xbox / XInput |
| :--- | :--- | :--- |
| Move | WASD, ZQSD or arrows | Left stick |
| Aim | Mouse | Right stick, release for auto-aim |
| Blade combo | Hold left click | Hold X or RB |
| Dash | Space or Shift | A or LB |
| Sunlance | Right click or E | Y or RT |
| Pause | Esc | Start |
| Restart after a win or loss | R | Y |

Use the **scroll wheel** to zoom, **F11** for fullscreen, **H** to hide hints and **F12** to save a screenshot. Options include separate music and effects levels, camera shake, reduced motion and reduced flashes.

## Break the four seals

The third swing of your sword **cuts through incoming bolts**. When a Seer draws three violet lines across the floor, step between them or time the last swing to meet the volley.

| | Move | Timing |
| :---: | :--- | :--- |
| <img src="assets/art/dash.png" width="48" alt=""> | **Dash** | Two charges. Dash through a hit to take **1.42 seconds** off Sunlance’s cooldown. Stand still to dash toward your aim. |
| <img src="assets/art/lance.png" width="48" alt=""> | **Sunlance** | Line up several targets. The lance deals **71 damage** to each enemy it pierces and recharges in **2.85 seconds**. |

<p align="center">
  <a href="docs/media/arena.webp"><img width="49%" src="docs/media/arena.webp" alt="Sunlance pierces the third wave beside a fan of violet bolts"></a>
  <a href="docs/media/avar.webp"><img width="49%" src="docs/media/avar.webp" alt="Avar spreads his wings above a ring of violet impact zones"></a>
</p>

| Seal | Encounter | What to watch |
| :--- | :--- | :--- |
| I | **The Hunt** | Three Hounds charge in straight lines. Sidestep the red lanes and close on the Seer. |
| II | **Iron and Ash** | A Titan raises its hammer. Leave the shrinking circle before the slam. |
| III | **The Unbound** | Two Titans share the floor with Seers and Hounds. Draw them into a line for Sunlance. |
| IV | **The Last Seal** | Avar alternates charges, shockwaves and volleys. At half health he calls in two Hounds. Save a dash. |

Clearing a wave lights another quarter of the mosaic, refills both abilities and restores up to 16 health, or 27 before Avar.

## Inside the game

**The sword’s arc determines what it hits.** The [combat simulation](src/combat.cpp), [character animation](src/actors.cpp) and [sword trail](src/effects.cpp) share the same [swing curve](src/combat.hpp). Combat advances at 120 Hz and buffers inputs through the brief freeze on impact.

- **World.** The [temple](src/temple.cpp) and [characters](src/models.cpp) are built from meshes at launch. [Wicked Engine’s 3D render path](src/presentation.cpp) adds volumetric light, shadows, ambient occlusion, reflections, bloom and 4× MSAA.
- **Sound.** The [mixer](src/audio.cpp) brings percussion into combat and adds a third layer for Avar. The [score generator](tools/score.py) synthesizes all 33 music and effects clips.
- **Art.** The [stone and lava textures](tools/forge_surfaces.py) and [HUD ornaments](tools/engrave.py) are procedural. The [illustration notes](art/illustration.md) cover the generated title painting, logo and portrait.

### Run the combat tests

The simulation needs a C++17 compiler and CMake 3.20 or newer. These tests run without the engine, graphics hardware or game assets.

```sh
cmake -S . -B build/tests -DASHEN_TESTS_ONLY=ON -DCMAKE_BUILD_TYPE=Release
cmake --build build/tests --config Release
ctest --test-dir build/tests -C Release --output-on-failure
```

[Build the Windows game](docs/building.md) · [Read the verification report](docs/verification.md) · [View the title screen](docs/media/title.webp) · [Report a bug](https://github.com/xLillium/astrhades/issues/new)

<p align="center">
  <sub>Created in <a href="https://t3.codes">T3 Code</a> &nbsp;◆&nbsp; Powered by <a href="https://github.com/turanszkij/WickedEngine">Wicked Engine</a></sub>
</p>
