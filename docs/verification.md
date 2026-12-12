# Release verification · v0.1.0

[Windows build](https://github.com/xLillium/astrhades/releases/download/v0.1.0/AshenVow-Windows-x64.zip) · [SHA-256 checksums](https://github.com/xLillium/astrhades/releases/download/v0.1.0/SHA256SUMS.txt) · [Reproduce the build](building.md)

Ashen Vow was tested on Windows with Wicked Engine 0.72.157, DirectX 12, an NVIDIA GeForce RTX 2080 Ti and a Ryzen 7 3800X.

## Coverage

| Check | Result |
| --- | --- |
| [Combat tests](../tests/combat_tests.cpp) | Passed with MSVC 19.29 and GCC 13.2. The tests cover the three swings, one hit per swing, cooldowns, buffered actions during hit stops, dash protection, bolt destruction, piercing, warning timing, arena boundaries and reset behavior. They include 42 randomized sequences and four scripted play styles. |
| Source build | Built from a clean copy of the Git index using the prebuilt engine libraries, without the local build helper or template shader cache in the SDK directory. The first run compiled all 394 shaders and reached Victory. |
| [Packaged game](../tools/verify.ps1) | Extracted the release ZIP into a new path containing spaces, verified the executable hash and launched from outside the game directory. All 394 shader binaries were present. The run produced no shader dependency files or engine warnings. |
| Combat and menus | The 1920×1080 player completed four waves with 19 kills. The game captured 24 gameplay frames and the result. Visual inspection covered the opening, sword arcs, Sunlance, enemy tells, dash, Avar and Victory. An idle run at 1280×720 reached Game Over. |
| [Input](../src/diagnostics.cpp) | Passed 27 checks, including mouse aim, both keyboard layouts, queued attacks, pause on focus loss, restart, controller navigation and a change to 1024×768 mid-fight. Controller data came from simulated XInput states. A physical gamepad was not tested. |
| Repeated play | One process finished three victories and three defeats over 11,580 rendered frames. Private memory settled at 1,713 MiB after the first win. |
| Real-time play | An additional run of the regular game without the test flag used window messages directed only at its own window. F12 captures confirmed the title, movement, combat, pause, Game Over and an R restart at full health. Closing the window returned exit code 0. |

## Frame timing

The packaged 1080p run measured **5.44 ms median**, **6.54 ms at the 95th percentile** and **7.26 ms at the 99th percentile**. The test ran 2,700 frames in an uncapped hidden window with fixed simulation steps. The timing sample omits startup and screenshot stalls. Normal play uses wall-clock updates and vertical sync, so these results describe the test machine and mode.

An early cold start allowed fire and HUD elements to draw before the 3D geometry. The loading screen now waits for Wicked Engine’s graphics pipeline jobs to finish. Both the cold source build and the packaged build showed the complete arena on the first sampled gameplay frame.

## Recording

The [46.6-second video](https://github.com/xLillium/astrhades/releases/download/v0.1.0/AshenVow-gameplay.mp4) is a continuous 1920×1080 run at 60 fps. A [scripted player](../tests/pilot.hpp) sends movement, aim, attack, dash and special inputs through the same simulation as a normal run. The game captured all 2,797 frames from the DirectX back buffer. The README animation is a short excerpt from the second wave.

The [recorder](../tools/record.py) mixes the stereo soundtrack offline from the game’s sound files and frame-by-frame cues and volume data. All 33 clips loaded in Wicked Engine and the three music parts reported synchronized playback. The recording contains only game video and audio.

For the commands to capture another run or test another package, see [Building Ashen Vow](building.md#package-and-verify).
