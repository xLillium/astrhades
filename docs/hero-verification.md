# Ashen Vow · Hero verification · 0.3.0

[Inspect the character](../assets/characters/hero/README.md) · [Try the Armory and Photo Mode](field-guide.md#inspect-your-hero) · [Reproduce the checks](building.md#package-and-verify)

This report covers the local Windows x64 build tested on December 13, 2026 with Wicked Engine 0.72.157, DirectX 12, an RTX 2080 Ti and a Ryzen 7 3800X. The [v0.2.0 report](verification.md) describes the earlier public release.

## What to look for

- In the Armory, hover over **Rose Talons** and press **H**. One glove frames the visor and the other sits across the chest. The bright edges face forward while the points flare down and out. Turn the hero in profile to see the distance between the two curves.
- Press **Space** and hold **Shift**. Freeze the third strike with **F2**, then drag to check the two trails from behind. Resume to see the crossed finish and how the hands separate. [Watch the loop](media/rose-talons.gif).
- **Dawnfire** rests diagonally across the torso and lowers when the hero runs. **Meridian** keeps both hands on the same shaft as the shoulders move.
- To inspect the transition from a strike into a dash, freeze a fight with **F2**. Press **I** to hide enemies and spell effects, then use the wheel to check the gloves up close. Press **F12** for a clean PNG.

## From rig to frame

The source GLB passed Khronos validation with zero errors and zero warnings. Reimporting with [BakeHero](../tools/bake_hero.cpp) reproduced the runtime scene byte for byte. It holds a single skinned body, 48,218 triangles, 66 joints, five animation clips and three embedded 4096 × 4096 textures. The bind pose and one sample from each clip produced identical DirectX 12 captures before and after the scene round trip.

A clean C++17 test build passed **2,694,200 checks**. The [motion tests](../tests/motion_checks.hpp) sampled 31,813 poses and tested transitions, including interrupted attacks, hit-stop, rapid changes of aim and accelerated combos. The largest measured angle between the wrist and forearm axes was 26.54°. Two balance runs of 1,728 descents each gave identical results across 36 seeds, four difficulties, three weapons and four input policies.

### Rose Talons

The table measures the angle between the hero's forward axis and each Talon's local −X axis. On the new model this axis points toward the bright edge. A reading of 0° faces forward and 90° faces sideways. The points can still flare outward. Both builds used the same reference axes and 120 samples per cycle.

| Pose | Right hand | Left hand |
| --- | ---: | ---: |
| Previous neutral pose (`1e41a4e`) | 87.06° | 95.98° |
| New neutral pose | 16.50° | 24.50° |
| New breathing cycle | 15.37°–17.62° | 23.38°–25.64° |
| New running cycle | 24.23°–30.75° | 15.75°–24.50° |

The motion tests also check how the hands pass each other. The closest distance between a jewel and the opposite glove, measured centre to centre, was 181 mm. This distance describes the attachment points. The visible surfaces extend beyond them.

During development, a separate instrumented descent recorded **11,442 poses**. An offline check tested the skinned vertices against approximate volumes for both Talons. It found no overlaps around the cuffs, bright edges or jewels in that sample. The check covers the sampled frames and geometry. Inspect the live preview to judge the silhouette in motion.

### Live poses

The packaged game captured **53 pose studies** on Ultra. During six consecutive runs the renderer sampled 32,986 poses. In those six runs, the maximum wrist angle was 26.71°, the largest support-hand offset from Meridian's centreline was under 0.004 mm and neither boot tread passed below the floor. The separate twelve-chamber runs reached 22.22° with the Talons and 26.99° with Meridian. These measurements track the skeleton, attachment points and sole vertices. The Armory preview also passed the frozen spin and framing checks in 4:3, 16:9 and ultrawide windows.

## Packaged game

[Verification](../tools/verify.ps1) ran with `-Soak -LaunchChecks 4`. The [session check](../tools/session-check.ps1) used `-CloseDuringStartup -StartupSeconds 15`.

The ZIP contained 493 files, including 394 compiled shaders and all 55 audio clips. All 491 files shared with the working build matched by SHA-256. The remaining two files are engine and third-party licenses. The package loaded the native scene without the GLB, character exports, save files or editor installation in its folder. No missing shader variants were compiled during verification.

| Test | Result |
| --- | --- |
| Fresh process | The title appeared with Begin selected at 1280 × 720, 1440 × 810, 1600 × 900 and 1920 × 1080. Each pass ran 80 frames, saved an image and exited. |
| Input | 71 live checks across menus, combat, journals and resize. 426 more covered the Armory, frozen rotation, both trail endpoints, clean capture and return to combat. Controller input used simulated XInput. |
| Twelve chambers | Dawnfire cleared all three realms. The verifier sampled 58 gameplay captures for missing geometry. The Ember III run captured all three guardians’ warnings and attacks and finished in victory. |
| Repeated play | One process completed three victories and three defeats with all three weapons. Private memory at the six results measured 2,105 / 2,068 / 2,068 / 2,068 / 2,068 / 2,027 MiB. |
| Normal session | Closing at 120, 1,250 and 3,200 ms after the window opened left no checkpoint. Two further launches exercised the slow preview, full view, freeze, Enter and F12 captures, combat, photo isolation, Save & Leave, Continue, the journal, Game Over and a restart. The session used a private save folder. |
| Launcher | Two new extractions into directories with spaces launched through `Play.bat`. Rose Talons on Ultra and Meridian on Performance each defeated all three guardians and finished chamber twelve with 88 kills. |

## Upgrading from v0.2.0

On December 13, 2026, a separate test profile started a descent in the v0.2.0 Windows package on seed 37031. The run used Dawnfire and the Afterimage blessing. After **Save & Leave** in Cinder Court, the game closed and the v0.3.0 package opened the same profile from a fresh extraction. The checkpoint hash stayed unchanged through startup.

**Continue** restored the room, weapon and blessing. Photo Mode showed the new hero, the journal showed Afterimage, and the run reached Game Over and restarted successfully. This check covered one first-chamber save.

## Frame intervals

The routes use seed 37031. The game recorded frame intervals in hidden windows with a fixed simulation step, no vertical sync and the driver's existing cache. Some background work, including video encoding during part of the six-run test, shared the CPU. The timing code skips startup and screenshot stalls. These are measurements on the test PC. Normal play uses elapsed time and vertical sync.

| Run | Output | Scene resolution | Median | 95th percentile | 99th percentile |
| --- | --- | --- | ---: | ---: | ---: |
| Dawnfire · Balanced | 1920 × 1080 | 1600 × 900 | 5.08 ms | 6.05 ms | 7.87 ms |
| Rose Talons · Ultra | 1920 × 1080 | 1920 × 1080 | 7.60 ms | 9.02 ms | 10.37 ms |
| Meridian · Performance | 1920 × 1080 | 1280 × 720 | 2.97 ms | 4.07 ms | 6.11 ms |
| Ember III · Balanced | 1600 × 900 | 1600 × 900 | 4.60 ms | 5.93 ms | 7.77 ms |
| Six runs · Balanced | 1440 × 810 | 1440 × 810 | 4.65 ms | 6.00 ms | 6.78 ms |

The menu pass included live graphics changes and reached 64.06 ms at the 99th percentile. The input pass included a window resize and reached 38.68 ms. Those brief interruptions are separate from sustained play.

**ZIP SHA-256** `bfd49a6a2b69c4e7b07a6e9978bed1a29f4ac7e8b9f222da9e826519c895969e`
