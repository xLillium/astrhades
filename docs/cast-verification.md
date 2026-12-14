# Verifying Ashen Vow v0.4.0

These results cover the [Windows game and Studio](https://github.com/xLillium/astrhades/releases/tag/v0.4.0) on the release PC. All images on this page come from Wicked Engine. See the [art brief](../tools/atelier/BRIEF.md) for individual reference measurements, triangle counts and texture sizes, or the [Blender guide](../tools/atelier/README.md) to repeat the checks.

[![Bront, Thessa and Avar in the Bestiary](media/cast-guardians.webp)](media/cast-guardians.webp)

## From Blender to the renderer

Each character has one armature, a separate set of actions, named effect attachments and a single material with four embedded maps. The full cast has 930,968 triangles and 643 joints across eleven files. A fight draws a subset of those characters. Multiple independent actors can share the same source mesh.

| Check | Result |
|---|---|
| Blender 5.3.1 production exports | All eleven GLBs reopened in fresh scenes. Mesh counts, UVs, skins, bones and action lists matched. |
| Saved Blender projects | Eleven reopened with scripts disabled. All 44 packed reference drawings matched the originals. All geometry matched the source modules to 0.01 mm. |
| Installed models | All eleven files matched the SHA-256 hashes of the exported GLBs. |
| Every baked frame in Wicked | 243,178 joint and attachment samples across 61 clips. Maximum position error 0.0139 mm. Maximum axis error 0.00062°. |
| Movement and interruptions | 131,507 changes of pose across three simulated descents. No joint exceeded 25° of rotation or 25 cm of movement in a 1/120 s step. |
| Ground contact | 33,742 checks of the lowest skinned vertex at combat scale. The lowest sample reached 0.006 mm below the floor, within the 0.1 mm tolerance. |

The frame comparison uses two independent paths. The game reads the installed GLBs and writes joint positions and axes. The Blender check evaluates the authoring controls directly. Pure clip comparison happens before gameplay corrections. A separate simulation exercises movement, bracing, impacts and the support solver, including the Titan's kiln. Submillimetre results describe these sampled transforms. They do not measure artistic quality or rule out every possible costume overlap.

[![Six creatures rendered from the installed GLBs](media/cast-creatures.webp)](media/cast-creatures.webp)

## Through all three realms

The [package check](../tools/verify.ps1) unpacked the game into a fresh directory, checked the executable and all twelve runtime characters, then launched it from outside that directory. The archive contained 506 files including 394 compiled shaders. The title screen passed twelve fresh launches at four resolutions ranging from 1280 × 720 to 1920 × 1080. Driver caches stayed intact.

An input-only pilot played Dawnfire on seed `37031`. These are separate runs of the packaged executable. The [recorded descent](#recording) uses different choices and pauses at the menus.

| Run | Result | What was checked |
|---|---|---|
| Oathbound | Victory · 88 kills · 13 perfect dodges | 10,923 live checks, 58 gameplay captures, two havens and three guardians |
| Ember III | Victory · 94 kills · 15 perfect dodges | 12,228 live checks, including the warning and live attack of each rematch |

<p align="center">
  <a href="media/shattered-ground.webp"><img width="32.5%" src="media/shattered-ground.webp" alt="Bront’s three fault lines"></a>
  <a href="media/thessa-crosscurrent.webp"><img width="32.5%" src="media/thessa-crosscurrent.webp" alt="Thessa’s second tide crosses the first"></a>
  <a href="media/twin-ray.webp"><img width="32.5%" src="media/twin-ray.webp" alt="Avar’s two rays rotate together"></a>
</p>

The first run used Balanced on a GeForce RTX 2080 Ti with 1600 × 900 internal resolution, 2× MSAA and FSR output at 1920 × 1080. Median frame time was **6.20 ms**. The 95th percentile was **16.70 ms**. These measurements exclude warmup and the frames immediately following screenshot writes. They describe a single machine and route. The release checks emulate controller input. A physical controller and rumble were not tested.

A single process then played six runs over 32,986 frames. It recorded a defeat, two victories, two defeats and a final victory with Meridian. Private memory at those six endpoints ranged from 3,172 to 3,232 MiB. The shader directory remained free of new compilation metadata.

### Motion and combat visibility

The package check captured 53 posed studies of the hero and exercised walking, running, dodging, combos, interruptions and hit reactions. The scans include 7,344 strikes, 1,344 dodge landings, 12,960 upper-body samples and 528 cancellations. [Reproduce the scans](building.md#read-the-movement-traces).

A clean build with `ASHEN_TESTS_ONLY=ON` passed the combat, Studio and GIF suites. These exercise combat and save recovery, input sequences, deterministic playback, review data and loop encoding without opening a graphics device. [Test commands](../README.md#run-the-combat-tests).

The [visibility tests](../tests/clarity_checks.hpp) cover the projection of the hero and spacing of damage numbers. In-game checks included overlapping attacks in the Drowned Halls and the Eclipse Gardens. The floor warnings and projectile paths remain visible when a foreground effect fades around the hero.

[![Thessa’s moving wall, red floor ring and projectiles in a single frame of the packaged game](media/thessa-surge.webp)](media/thessa-surge.webp)

### Studio and the Bestiary

The launcher opened all twelve animated cards. The test reconstructed a paused combo after rewinding, compared the pixels, saved an annotated PNG and decoded all 26 frames of a GIF. A second pass sampled all **358 takes** at 23 points each, covering **8,234 frames**. The library includes 82 source clips. [Reopen two of the test exports in Studio](studio.md#try-two-saved-reviews).

The Bestiary test captured four angles or poses per character, 44 in total. The visitor test entered both havens, switched between live and painted portraits with the keyboard, mouse and emulated controller input, chose a keepsake and returned to the player. It also checked the initial reduced-motion view and a choice before the animation reached its hold.

[![Nema and Ione offering their gifts](media/cast-travelers.webp)](media/cast-travelers.webp)

## Saved games

The [upgrade check](building.md#check-a-saved-descent-from-v030) verified the v0.3.0 ZIP against its published SHA-256 and used an isolated Windows profile for both versions. The regular v0.3.0 game took Afterimage into Cinder Court, saved and exited. In v0.4.0, Studio opened Thessa’s Whirlpool, stepped one tick, saved a note with accented characters, restored the review and exported a loop. The profile and checkpoint hashes stayed unchanged.

The next launch opened the Bestiary, froze Thessa, saved a photo and tried a diagonal backstep and a slow dodge in Practice. The checkpoint still matched. **Continue** reopened Cinder Court with Afterimage equipped. Defeat and a new run with **R** both worked.

A separate upgrade from the [published v0.2.0 build](building.md#check-a-saved-descent-from-v020) also retained Afterimage and passed the same resume and restart sequence. In a fresh v0.4.0 installation, normal windows closed cleanly at 120, 1,250 and 3,200 ms after window creation.

In disposable copies, the game closed cleanly during decoding and named the missing or incompatible file after a valid model was placed in the wrong slot. The original ZIP remained unchanged.

## Recording

The [full descent](https://github.com/xLillium/astrhades/releases/download/v0.4.0/AshenVow-Descent-gameplay.mp4) is a continuous 14,353-frame capture. A scripted player takes Dawnfire through both havens to a victory with 89 kills. [Follow the choices](field-guide.md#play-the-recorded-route) on the same seed. The [cast reel](https://github.com/xLillium/astrhades/releases/download/v0.4.0/AshenVow-Cast.mp4) uses the Bestiary camera. The other close-ups use the Armory, staged combat and Photo Mode.

[The recorder](../tools/record.py) reads the DirectX 12 swap chain at a fixed simulation interval on Ultra. It mixes the game’s sounds from the frame-by-frame cue sheet. The [48-second trailer](https://github.com/xLillium/astrhades/releases/download/v0.4.0/AshenVow-Descent-showcase.mp4) combines 21 shots and a closing title card over a continuous arrangement of the score. All six MP4s were decoded end to end and checked for 1920 × 1080 video at 60 fps, stereo audio and matching durations. The encoded frame rate is independent of real-time performance.

[Player controls](field-guide.md#meet-the-cast) · [Test commands](building.md#package-and-verify) · [Blender comparison](../tools/atelier/README.md#check-in-motion) · [Recording commands](building.md#recreate-the-release-videos)
