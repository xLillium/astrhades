# Ashen Vow · Movement and hero verification · 0.3.0

[Practice controls](field-guide.md#try-the-practice-floor) · [Character and source clips](../assets/characters/hero/README.md) · [Reproduce the checks](building.md#package-and-verify) · [Public v0.2.0 report](verification.md)

The [v0.3.0 Windows game](https://github.com/xLillium/astrhades/releases/download/v0.3.0/AshenVow-Descent-Windows-x64.zip) was built from [842a07f](https://github.com/xLillium/astrhades/commit/842a07f6f66512e01c811704a9dac8b5b5e4bf7d) on December 13, 2026. Later commits updated documentation, capture tools and verification scripts. Tests ran on a Ryzen 7 3800X and a GeForce RTX 2080 Ti using Wicked Engine 0.72.157 and DirectX 12.

## Try it in a minute

Open **Armory**, highlight **Rose Talons** and press **F3**. Point the cursor toward the bottom edge of the screen and press **F**. Hold **Ctrl + W**, then add **A** or **D**. Release **Ctrl** halfway across the room. Watch how one foot takes the weight while the shoulders turn the other way.

Press **1** to recenter with Dawnfire. Hold **Tab** for quarter speed, start a combo and dash out of the third strike. **F2** freezes the pose. Drag to orbit and press **F12** for a clean PNG. Try **3** for Meridian. **Esc** returns to the Armory after you leave Photo Mode. Entering Practice preserves an existing checkpoint.

![A retreat with Dawnfire and a change of direction with the Rose Talons](media/footwork.gif)

## Boot contact

The earlier build adapted forward movement to retreats and sidesteps. The new [mixer](../src/locomotion.cpp) blends eight directions at two speeds. The step advances with travel after collisions. The [rig](../src/hero.cpp) samples the deformed boot soles and adjusts the pelvis, knees and ankles to meet the chamber floor.

The table reports how far the heel or forefoot moved horizontally, in millimetres, between consecutive frames at 60 Hz. Each value is the mean over the sampled contacts. Smaller values indicate less movement against the floor.

| Travel relative to aim | Walk before | Walk now | Run before | Run now |
| --- | ---: | ---: | ---: | ---: |
| Forward | 3.52 | 0.55 | 12.29 | 1.29 |
| Forward right | 5.02 | 0.48 | 13.10 | 1.54 |
| Right | 9.97 | 1.20 | 30.24 | 2.21 |
| Back right | 5.31 | 0.52 | 15.83 | 1.77 |
| Backward | 3.27 | 0.39 | 11.90 | 1.42 |
| Back left | 4.44 | 0.44 | 13.11 | 1.65 |
| Left | 23.72 | 1.36 | 91.78 | 2.16 |
| Forward left | 5.43 | 0.47 | 17.44 | 1.58 |

**Method.** Each comparison used the same movement input and aim direction. The logged positions and velocities match frame for frame across all eight directions. The reference build uses the animation code from `b7d47da` with the measurement harness added. Walk uses 29% stick input (1.96 m/s) and run uses full input (6.75 m/s). Right and left are relative to the hero. The [report script](../tools/footwork_report.py) considers frames 22–92 in each 120-frame take. It includes a foot if the lowest sampled tread is within 15 mm of the floor on both frames, then tracks the lower of the heel and forefoot across the pair. The number of qualifying pairs varies with the gait.

This measure includes a boot rolling off the floor. It excludes time in the air, starts, stops and attacks. The chamber floor is level. Some motion remains, especially when redirecting during a strike.

## Shoulders, gaze and recovery

The first directional pass held the shoulders close to the aim line and let the hips pull the chest back during a retreat. The [posture layer](../src/posture.cpp) turns the spine against the hips and lets the elbows and hands settle later. The head follows changes of aim on its own timing. The [rig](../src/hero.cpp) preserves angular momentum when a dash or cast interrupts the spin. The next action still starts on its normal simulation tick.

The comparison here starts at `8ee550e`, which already had the directional clips. The [pose probe](../src/footwork_check.cpp) measures the joints after animation, inverse kinematics and attachments. It removes travel through the room.

| Reading at 60 Hz | Before | Now |
| --- | ---: | ---: |
| Walk and run directions with shoulders turning against hips, three loadouts | 39 of 48 | 48 of 48 |
| Shoulder turn, rear-left walk with Rose Talons, peak to peak | 2.90° | 10.95° |
| Mean backward lean on a straight retreat at walking speed with Dawnfire | 9.88° | 0.14° |
| Largest head movement relative to hips in a sudden reversal, any loadout | 6.32 cm | 2.10 cm |
| Largest movement of the primary attachment on that reversal with Rose Talons | 15.58 cm | 7.85 cm |

The shoulder check uses negative covariance between the hip and shoulder angles over frames 42–120. The reversal check takes the largest change between adjacent frames over the entire 180-frame sequence. These are animation measurements. They cannot tell whether a gesture feels convincing in play.

## Stress tests

The game simulation advances at 120 Hz. The [renderer checks](../tools/verify.ps1) use the packaged scene and sample the rig at different display rates. The tables count test cases or individual poses as marked.

| Test | Coverage | What it checks |
| --- | ---: | --- |
| Steady travel | 768 cases | 32 headings at eight speeds, tested at 30, 60 and 120 Hz. Boot spacing, knee extension and contact through the stride. |
| Starting and stopping | 768 cases | Acceleration and braking across the same range of headings and speeds. Both soles settle on release. |
| Turns | 408 cases | Aim snaps, quick reversals, smooth turns and continuous rotation at six rates from 30 to 240 Hz. |
| Dash landings | 1,344 cases | 32 headings, six exits and seven offsets across three display rates. Includes stopping, turning and reversing on landing. |
| Upper body | 12,960 poses | Three loadouts at rest and in all eight walk and run directions, plus turns, reversals, attacks and dodges. |
| Combo steps | 7,344 strikes | Three loadouts, two tempos, standing and sixteen moving starts, eight entry times, three strikes and three rates. |
| Interrupted spins | 528 cases | Ten dash timings and a cast across four movement states, two tempos and all three loadouts at 60 and 120 Hz. Includes the first frame of the handoff. |
| Defeat | 1,152 cases | Interrupt the current action and check the skinned knee, boot soles, wrist and attachments as the hero settles. |

The steady gait check sampled 92,868 poses. Across the 80,640 start and stop poses, the largest one-frame shift with the tread within 6 mm of the floor during braking at 60 Hz was 5.79 mm. The lead sole stayed within 1.50 mm of the floor over the first eight simulation ticks after a dash landed.

The combo test measured 154,462 poses during strikes. At 60 Hz, mean movement through rolling contact was 1.22 mm. The largest single-frame shift was 26.26 mm at the 15 mm cutoff, or 14.22 mm when the tread stayed within 6 mm of the floor. A mean alone can hide a one-frame hitch. The [trace report](building.md#read-the-movement-traces) includes both peaks.

In a spin interruption, the largest one-frame turn of the visor during the dash or cast was 51.96° at 60 Hz and 27.26° at 120 Hz. These include the intentional rotation of the finisher. The test tracks the hips, shoulders and head independently.

## Source and rig

The [editable GLB](../assets/characters/hero/character_all_anims.glb) passed Khronos validation with zero errors and zero warnings. [BakeHero](../tools/bake_hero.cpp) reproduced the native scene byte for byte. It holds a single skinned body, 48,218 triangles, 66 joints, 21 clips and three embedded 4096 × 4096 textures. The five original clips remain available in the editor. [MotionBricks generated the sixteen directional cycles](building.md#regenerate-the-directional-clips) offline. No new motion capture was recorded.

The combat suite passed in both the game and standalone C++17 builds, with **3,170,230 checks** in each. The [motion tests](../tests/motion_checks.hpp) sampled 55,045 arm poses and transitions. The largest measured wrist deflection was 28.35°. Two [balance runs](building.md#check-combat-balance) of 1,728 descents each gave identical results across 36 seeds, four difficulties, three weapons and four input policies.

### Rose Talons

The table measures the angle from the hero's forward axis to the bright rim of each model in the authored arm poses. The rim lies along local −X. A reading of 0° faces forward and 90° faces sideways. These samples cover 120 points in each base cycle, before applying inertial movement to the full character. [Watch the crossed finish](media/rose-talons.gif).

| Pose | Right hand | Left hand |
| --- | ---: | ---: |
| Early neutral pose (`1e41a4e`) | 87.06° | 95.98° |
| Current neutral pose | 16.50° | 24.50° |
| Breathing cycle | 15.37°–17.62° | 23.38°–25.64° |
| Forward running cycle | 22.12°–31.92° | 15.97°–23.87° |

The smallest measured distance between a jewel and the opposite glove centre was 181 mm. The visible surfaces extend beyond those attachment points. The Armory uses the same rig and geometry as combat. **H** opens full view, **Space** plays the combo and holding **Shift** slows the preview.

## Packaged game

The [verifier](../tools/verify.ps1) ran with `-Soak -LaunchChecks 12`. The ZIP contained 493 files, including 394 compiled shaders and all 55 audio clips. The 491 files shared with the working build matched by SHA-256. The remaining two files are engine and third-party notices. The game used the native hero scene. It needed no source GLB, Python, editor or shader compilation in its folder.

| Test | Result |
| --- | --- |
| Startup | Twelve launches passed at 1280 × 720, 1440 × 810, 1600 × 900 and 1920 × 1080. Times ranged from 10.39 to 15.83 s including 80 frames, PNG export and shutdown. |
| Input and camera | 91 checks covered input, resizing, menus and the journal. 1,258 covered the Armory, preview controls, frozen rotation, trail endpoints, capture and return to combat. XInput was simulated. Physical rumble was not evaluated. |
| Practice | 1,186 checks including mouse aim, locked facing, walking, quarter speed, weapon changes, Photo Mode, focus loss and return to chamber six of a saved descent. |
| Impact | 495 checks. Urns emitted 10 fragments with normal settings and four with Reduced Motion. The test recorded 56 contacts and 11 pieces settled before fading. Photo Mode hid and restored debris. |
| Twelve chambers | Dawnfire cleared all three realms. The verifier checked 58 combat captures for missing geometry. The Ember III run captured each guardian's warning and attack, then finished in victory. |
| Repeated play | Three wins and three defeats across all three loadouts in one process. Private memory at the six result screens measured 2,094 / 2,035 / 2,003 / 2,003 / 2,003 / 2,003 MiB. |
| Launcher | Two fresh extractions into directories with spaces opened through `Play.bat`. Rose Talons on Ultra and Meridian on Performance each defeated all three guardians with 88 kills. |

The Ultra pass recorded 53 detailed studies of the three loadouts. The six-run test sampled 32,986 poses, with a peak wrist deflection of 30.84° and a minimum tread height of 1 mm in model space. The support socket on Meridian stayed within 0.004 mm of the shaft centreline. These readings track the skeleton and attachment points. They do not measure glove surface contact.

### Save and resume

The [session check](../tools/session-check.ps1) ran with `-CloseDuringStartup -StartupSeconds 15` in a private profile. It closed the new game window at 120, 1,250 and 3,200 ms after creation. All three exits returned zero and left no checkpoint.

Two more launches used normal keyboard input through a hidden game window. The first visited the Armory, sampled the idle motion, froze the preview, captured the same pose twice, entered combat and saved a descent. The second tried the Rose Talons and Meridian in Practice, then returned to the menu. The checkpoint hash was unchanged. Continue restored Dawnfire and Afterimage. The journal, Game Over and a restart with **R** all worked.

### Upgrading from v0.2.0

The [upgrade check](building.md#check-a-saved-descent-from-v020) started a descent in the published v0.2.0 Windows game, chose Afterimage and saved in Cinder Court. A separate extraction of v0.3.0 opened the same private profile. Startup and a visit to Practice left the checkpoint hash unchanged.

Continue restored the room, Dawnfire and Afterimage. Photo Mode showed the new hero, the journal showed the saved blessing, and the session reached Game Over and restarted successfully. This test covers one first-chamber save on seed 37031.

## Frame intervals

These routes used seed 37031, hidden windows, a fixed simulation step, no vertical sync and the driver's existing cache. The timing code excludes startup and screenshot stalls. Another workload shared the GPU during the six-run test, and video encoding shared the CPU for part of it. These are measurements on one machine. Normal play uses elapsed time and vertical sync.

| Run | Output | Scene resolution | Median | 95th percentile | 99th percentile |
| --- | --- | --- | ---: | ---: | ---: |
| Dawnfire · Balanced | 1920 × 1080 | 1600 × 900 | 5.00 ms | 5.87 ms | 8.70 ms |
| Rose Talons · Ultra | 1920 × 1080 | 1920 × 1080 | 7.51 ms | 8.62 ms | 9.98 ms |
| Meridian · Performance | 1920 × 1080 | 1280 × 720 | 3.04 ms | 4.68 ms | 7.10 ms |
| Ember III · Balanced | 1600 × 900 | 1600 × 900 | 4.94 ms | 6.87 ms | 14.02 ms |
| Six runs · Balanced, shared GPU | 1440 × 810 | 1440 × 810 | 12.34 ms | 16.81 ms | 18.03 ms |

Changing graphics quality or resizing the window can still cause a short hitch. The 99th percentile was 78.11 ms during menu testing with live graphics changes and 40.81 ms in the input test with a resize.

**ZIP SHA-256** `35fc7dda641a79534b1be3348e80052a769836ecd987b3c0ac5b8a434894214c`

## Recording

The [complete descent](https://github.com/xLillium/astrhades/releases/download/v0.3.0/AshenVow-Descent-gameplay.mp4) ran from a fresh extraction of this ZIP at 1920 × 1080 on Ultra. The scripted pilot used Dawnfire on seed 37031, collected 15 gifts and finished chamber 12 with 89 kills and 158 health. [Play the recorded route](field-guide.md#play-the-recorded-route) lists each choice.

The game exported the DX12 swap chain and a cue sheet from the same simulation. The recorder skipped 18 startup frames and mixed 1,988 sound events with the score and environmental audio offline. The video plays back at 60 fps. Encoding ran alongside the game, so the capture is excluded from the frame interval table.

| MP4 | Video frames | Duration | Contents |
| --- | ---: | ---: | --- |
| [Trailer](https://github.com/xLillium/astrhades/releases/download/v0.3.0/AshenVow-Descent-showcase.mp4) | 2,880 | 0:48 | Nineteen shots from the other four recordings and a closing illustration |
| [Full run](https://github.com/xLillium/astrhades/releases/download/v0.3.0/AshenVow-Descent-gameplay.mp4) | 14,353 | 3:59 | Title through victory, including gates, blessings and both travelers |
| [Armory](https://github.com/xLillium/astrhades/releases/download/v0.3.0/AshenVow-Hero.mp4) | 1,440 | 0:24 | Three combo previews, a fight and a Photo Mode orbit |
| [Footwork](https://github.com/xLillium/astrhades/releases/download/v0.3.0/AshenVow-Footwork.mp4) | 1,200 | 0:20 | Directional movement and two staged encounters, with selected moments at half speed |
| [Rose Talons](https://github.com/xLillium/astrhades/releases/download/v0.3.0/AshenVow-Talons.mp4) | 1,080 | 0:18 | A turn, a quarter-speed combo and a look at the crossed finish |

All five MP4s decoded end to end as 1080p60 H.264 with stereo AAC. The [README loop](media/living-armory.gif) contains 102 frames at 20 fps. [Recreate the videos and GIF](building.md#recreate-the-release-videos) · [SHA-256 checksums](https://github.com/xLillium/astrhades/releases/download/v0.3.0/SHA256SUMS.txt)
