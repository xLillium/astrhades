# Ashen Vow · Hero verification · 0.3.0

[Inspect the character](../assets/characters/hero/README.md) · [Try the Armory and Photo Mode](field-guide.md#inspect-your-hero) · [Reproduce the checks](building.md#package-and-verify)

This report covers the local Windows x64 build tested on December 12, 2026 with Wicked Engine 0.72.157, DirectX 12, an RTX 2080 Ti and a Ryzen 7 3800X. The [v0.2.0 report](verification.md) describes the earlier public release.

## What to look for

- **Rose Talons** opens with one glove beside the visor and one across the chest. Both blades point down and out. During the third strike, each blade leaves its own trail and the forearms cross on the return. Check the overlap by dragging the model to a side view in the Armory.
- **Dawnfire** rests diagonally across the torso and lowers when the hero runs. **Meridian** keeps both hands on the same shaft as the shoulders move.
- To inspect the transition from a strike into a dash, freeze a fight with **F2**. Press **I** to hide enemies and spell effects, then use the wheel to check the gloves up close. Press **F12** for a clean PNG.

## From rig to frame

The source GLB passed Khronos validation with zero errors and zero warnings. Reimporting with [BakeHero](../tools/bake_hero.cpp) reproduced the runtime scene byte for byte. It holds a single skinned body, 48,218 triangles, 66 joints, five animation clips and three embedded 4096 × 4096 textures. The bind pose and one sample from each clip produced identical DirectX 12 captures before and after the scene round trip.

A clean C++17 test build passed **2,611,044 checks**. The [motion tests](../tests/motion_checks.hpp) sampled 28,633 poses and tested transitions, including interrupted attacks, hit-stop, rapid changes of aim and accelerated combos. The largest measured angle between the wrist and forearm axes was 26.54°. A separate balance run simulated 1,728 descents across 36 seeds, four difficulties, three weapons and four input policies.

The packaged game captured **53 pose studies** on Ultra. During six consecutive runs the renderer sampled 32,986 poses. In those six runs, the maximum wrist angle was 26.71°, the largest support-hand offset from Meridian's centreline was under 0.004 mm and neither boot tread passed below the floor. The separate twelve-chamber runs reached 25.89° with the Talons and 26.99° with Meridian. These measurements track the skeleton, attachment points and sole vertices. Use the close-ups to judge the silhouette and how the fingers meet the prop.

## Packaged game

[Verification](../tools/verify.ps1) ran with `-Soak -LaunchChecks 4`. The [session check](../tools/session-check.ps1) used `-CloseDuringStartup -StartupSeconds 15`.

The ZIP contained 493 files, including 394 compiled shaders and all 55 audio clips. The runtime binary and assets matched the working build. The package loaded the native scene without the GLB, character exports, save files or editor installation in its folder. No missing shader variants were compiled during verification.

| Test | Result |
| --- | --- |
| Fresh process | The title appeared with Begin selected at 1280 × 720, 1440 × 810, 1600 × 900 and 1920 × 1080. Each pass ran 80 frames, saved an image and exited. |
| Input | 71 live checks across menus, combat, journals and resize. 303 more covered Armory previews, camera controls, photo capture and return to combat. Controller input used simulated XInput. |
| Twelve chambers | Dawnfire cleared all three realms. The verifier sampled 58 gameplay captures for missing geometry. The Ember III run captured all three guardians’ warnings and attacks and finished in victory. |
| Repeated play | One process completed three victories and three defeats with all three weapons. Private memory at the six results measured 2,108 / 2,054 / 2,055 / 2,055 / 2,055 / 2,028 MiB. |
| Normal session | Closing at 120, 1,250 and 3,200 ms after the window opened left no checkpoint. Two further launches exercised the slow preview, combat, photo isolation, Save & Leave, Continue, the journal, Game Over and a restart. The session used a private save folder. |
| Launcher | Two new extractions into directories with spaces launched through `Play.bat`. Rose Talons on Ultra and Meridian on Performance each defeated all three guardians and finished chamber twelve with 88 kills. |

## Upgrading from v0.2.0

On December 13, 2026, a separate test profile started a descent in the v0.2.0 Windows package on seed 37031. The run used Dawnfire and the Afterimage blessing. After **Save & Leave** in Cinder Court, the game closed and the v0.3.0 package opened the same profile from a fresh extraction. The checkpoint hash stayed unchanged through startup.

**Continue** restored the room, weapon and blessing. Photo Mode showed the new hero, the journal showed Afterimage, and the run reached Game Over and restarted successfully. This check covered one first-chamber save.

## Frame intervals

The routes use seed 37031. The game recorded frame intervals in hidden windows with a fixed simulation step, no vertical sync and the driver's existing cache. The timing code skips startup and screenshot stalls. These are measurements on the test PC. Normal play uses elapsed time and vertical sync.

| Run | Output | Scene resolution | Median | 95th percentile | 99th percentile |
| --- | --- | --- | ---: | ---: | ---: |
| Dawnfire · Balanced | 1920 × 1080 | 1600 × 900 | 5.08 ms | 5.99 ms | 7.94 ms |
| Rose Talons · Ultra | 1920 × 1080 | 1920 × 1080 | 7.69 ms | 12.62 ms | 13.77 ms |
| Meridian · Performance | 1920 × 1080 | 1280 × 720 | 2.84 ms | 4.66 ms | 7.03 ms |
| Ember III · Balanced | 1600 × 900 | 1600 × 900 | 4.88 ms | 6.19 ms | 9.03 ms |
| Six runs · Balanced | 1440 × 810 | 1440 × 810 | 4.70 ms | 5.66 ms | 6.40 ms |

The menu pass included live graphics changes and reached 58.52 ms at the 99th percentile. The input pass included a window resize and reached 38.20 ms. Those brief interruptions are separate from sustained play.

**ZIP SHA-256** `9f63c31017c3992c3f4a546cf0e0a372c6f3278a9a941022b1d365366da5bdd6`
