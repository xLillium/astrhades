# Ashen Vow · The Descent · v0.2.0

[Download v0.2.0](https://github.com/xLillium/astrhades/releases/tag/v0.2.0) · [Play](../README.md#play) · [Build and verify](building.md#package-and-verify) · [Player guide](field-guide.md)

The Windows x64 build was tested with Wicked Engine 0.72.157, DirectX 12, an NVIDIA GeForce RTX 2080 Ti and an AMD Ryzen 7 3800X.

## Packaged game

The [verifier](../tools/verify.ps1) extracted `AshenVow-Descent-Windows-x64.zip` into a fresh path with spaces. It compared the executable against the Release build and launched from outside the game directory. The gameplay checks covered both the original fights and the hardest rematches. A separate launch through the packaged `Play.bat` produced the title, opening draft and input captures after 360 frames.

| Test | Result |
| :--- | :--- |
| Descent at 1920×1080 | Cleared all 12 chambers on seed 37031 with Dawnfire. The pilot defeated 88 enemies, chose 15 powers, completed six feats, invoked 11 times and made 13 perfect dodges. |
| Ember III at 1600×900 | Cleared all 12 chambers with 94 kills, 15 powers and 15 perfect dodges. The pilot earned 38 Cinders, including six for the rematches. The [three attacks](field-guide.md#ember-oaths) and their warnings were captured in this run. |
| Visual checks | The verifier sampled the floor in 58 combat captures across all three realms and checked the three guardian finishes. Manual inspection included the gate previews, reward cards, guardians, travelers, combat telegraphs, outcome screens, the 4∶3 journal and the collection. |
| Menus at 1600×900 | Captured the title, Armory, Reliquary, settings, controls, draft, build and pause screens. |
| Idle at 1280×720 | Reached Game Over in 12.03 seconds of combat with zero kills. |
| [Input checks](../src/diagnostics.cpp) | Passed 71 checks in the running game, including mouse aim, both keyboard layouts, queued actions, controller navigation, focus loss, restart, redraw, saving, resuming, the map, locked and unlocked oaths and a resize to 1024×768. XInput states were simulated. No physical gamepad was tested. |
| Repeated play at 1440×810 | Six outcomes in one process over 32,986 frames. Three victories, three defeats and all three weapons. Private memory at each result measured 1,884 / 1,898 / 1,899 / 1,899 / 1,899 / 1,857 MiB. |
| Sound and shaders | All 55 clips loaded. The engine reported matching playback positions for five music parts. All 394 precompiled shaders were present. The packaged game created no shader dependency files. |

A [second test](../tools/session-check.ps1) ran the **regular game** with an isolated save folder and no QA flag. Window messages went only to the game window. F12 screenshots confirmed the title, blessing choice, combat and pause. After **Save & Leave** the game exited with code 0. A new process used **Continue** to return to the first fight with Afterimage equipped. The test inspected the build and collection, reached Game Over, started a fresh run with **R** and exited with code 0.

## Graphics startup

One earlier build crashed during DirectX startup on this PC. Windows reported a failure in `nvwgf2umx.dll` on a Wicked Engine worker. The dump showed all 14 low-priority workers in the driver at the same time. It did not establish the underlying driver fault. The [game](../src/main.cpp) now caps each job pool at six workers, yields during the loading screen, and waits for engine initialization when closing early. The tests use the installed graphics driver and prebuilt engine. They do not clear the driver cache.

The rebuilt ZIP passed **12 consecutive fresh launches** at 1280×720, 1440×810, 1600×900 and 1920×1080. Each started a new process and wrote a screenshot with the first menu option selected at the requested resolution. The entire cycle took 8.27 to 13.48 seconds per launch, including rendering 80 frames, saving the PNG and shutting down. All 12 processes exited with code 0.

Three more runs closed the regular game 120, 1,250 and 3,200 ms after the window appeared. All three exited cleanly and left the test profile without a checkpoint.

The packaged game repeated the 71 input checks with the Direct3D 12 debug layer enabled. No D3D12 or DXGI errors were reported. The layer listed live objects at process termination. The repeated-play memory samples above cover restarts within the running game.

## Frame timing

The packaged 1080p run rendered 10,918 frames. The median was **8.05 ms**, the 95th percentile **9.87 ms** and the 99th percentile **11.21 ms**. The 12,222-frame Ember III run at 1600×900 measured **5.57 ms**, **6.69 ms** and **7.85 ms**. The repeated-play test at 1440×810 measured **5.18 ms**, **6.13 ms** and **6.95 ms** respectively.

These are frame intervals in an uncapped hidden window with fixed simulation steps. The samples exclude startup and screenshot stalls. Regular play uses elapsed time and vertical sync. These figures describe the test machine and mode.

## Simulation

[Combat tests](../tests/combat_tests.cpp), [descent checks](../tests/descent_checks.hpp) and [oath checks](../tests/oath_checks.hpp) passed with MSVC 19.29 and GCC 13.2. A clean MSVC build with `ASHEN_TESTS_ONLY=ON` passed **2,282,764 assertions** through CTest.

- The generator tests cover 768 seeds, both route candidates at each of 12 depths, enemy placements, clearance at the entrance, reachable exits, stable rewards and distinct room layouts.
- Combat tests cover timing, attack buffering through hit stops, dash protection, counterattacks, wall and pillar collisions, armor, piercing and reflection, weapon masteries, keepsakes, guardian hazards and summoning wards. The suite includes 42 randomized sequences, all weapon and difficulty combinations, and direct checks of every rematch attack. Each line is tested for clipping, damage, dodge timing and overlap with other lines.
- Archive tests resume six descents from disk at each room, draft, purchase and exit. They cover all three weapons and all four difficulties. They upgrade synthetic files from versions 1, 2 and 3, exercise backup recovery after corrupting both types of save, retire finished checkpoints and leave unknown future versions read-only.

### Balance sample

The [balance report](../tests/balance.hpp) played 1,728 simulated descents using 36 seeds, three weapons, four difficulties and four input policies. Each cell below shows victories in 108 attempts. The pilot has automatic aim and reads attack timing. Human play sessions will vary.

| Difficulty | Full controls | Fewer chances to dash | No dash | Movement and melee only |
| :--- | ---: | ---: | ---: | ---: |
| Oathbound | 108 | 108 | 60 | 2 |
| Ember I | 108 | 108 | 35 | 1 |
| Ember II | 108 | 108 | 14 | 2 |
| Ember III | 108 | 93 | 6 | 0 |

All attempts used the starting invocation without permanent upgrades. The first three policies used both Sunlance and invocation. [Reproduce the sample](building.md#check-combat-balance) for a breakdown by weapon.

## Source build

A fresh export of the staged source compiled and linked the Windows game against the prebuilt engine. The first launch filled the shader cache from 172 to 394 files. An automated run with the Rose Talons cleared all 12 chambers with 88 kills and 14 powers. A separate check fed the [documented gate and card choices](field-guide.md#play-the-recorded-route) through the room and reward code. All 12 room names and 15 powers matched the recorded run.

## Recording

The continuous gameplay recording follows a [different route through seed 37031](field-guide.md#play-the-recorded-route) from the packaged test. The [scripted player](../tests/pilot.hpp) sends movement, aim, attack, dash, cast and invocation input into the combat simulation. It chose 15 powers, defeated 89 enemies, took 96 damage, earned 31 Cinders and reached Victory. The run clock counts combat time. The video also includes the title, Armory, decisions, traversal and journal.

| Release download | Format | Length |
| :--- | :--- | :--- |
| [Full run · 329.1 MiB](https://github.com/xLillium/astrhades/releases/download/v0.2.0/AshenVow-Descent-gameplay.mp4) | H.264, 1920×1080, 60 fps, stereo AAC | 14,353 frames · 3 min 59 s |
| [Trailer · 42.7 MiB](https://github.com/xLillium/astrhades/releases/download/v0.2.0/AshenVow-Descent-showcase.mp4) | H.264, 1600×900, 60 fps, stereo AAC | 2,880 frames · 48 s |

The [recorder](../tools/record.py) reads the DirectX swap chain and mixes the score, ambience and 2,032 sound cues offline from the game’s audio files. The [showcase](../tools/showcase.py) combines 17 excerpts with 411 synchronized cues. Both files decoded end to end with continuous 60 fps timestamps. The full recording has 11 fades lasting 0.27 to 0.30 seconds, each matched to a gate crossing in the cue sheet. The showcase includes one of those crossings. Both stereo tracks peak at −0.6 dBFS after encoding.

The [v0.2.0 README](https://github.com/xLillium/astrhades/blob/v0.2.0/README.md) embedded a six-second [gameplay GIF](media/descent.gif) directly below the banner and download links. Its 108 frames cover all three realms. You can also view the [higher-resolution animated WebP](media/descent.webp) or a [still frame](media/undertow.webp).

## Archive integrity

The ZIP passed CRC checks on every entry. Its runtime files matched the built game byte for byte. It contains 492 files and weighs 94,558,600 bytes. The SHA-256 digest of the tested package is below. The [checksum file](https://github.com/xLillium/astrhades/releases/download/v0.2.0/SHA256SUMS.txt) also contains the two recording digests.

```text
1e48e1dd188f4bb63d80aa4ff725a618b48537c6b7c5d0966f47f69f155721b8  AshenVow-Descent-Windows-x64.zip
```

[Reproduce these tests and recordings](building.md#package-and-verify)
