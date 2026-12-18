# The hero of Ashen Vow

The winged helm, red scarf and solar clasps come from the game's original portrait and cover art. The v0.5.0 scene carries the second pass of the Baku hero. Look for worn enamel along the raised edges, a laurel on the hip plates and stitched leather below the greaves. The original Tripo body provided skin weights and the Meshy skeleton supplies 66 Mixamo-compatible joints. The five original takes retain 192 channels each. Sixteen directional walk and run cycles from MotionBricks retain 53 channels each. The game attaches the weapons to the animated gloves at runtime.

![The Rose Talons combo in the live Armory, ending with both forearms crossed](../../../docs/media/rose-talons.gif)

*Rose Talons in the live Armory. Press H for full view, Space to play and F2 to freeze either cut. Drag to turn the hero and both trails together.*

| File | Purpose |
| --- | --- |
| [AshenVow.wiscene](AshenVow.wiscene) | Wicked scene used at runtime. Four 4096 × 4096 material maps, skin and animations are embedded. This is the only file in this directory required to play. |
| [character_all_anims.glb](character_all_anims.glb) | Editable source for reimport. It contains 86,098 indexed vertices, 68,048 triangles, tangent frames and a 66-joint rig. |

All four meshes have one UV set, one material and embedded base color, tangent-space normal, surface and emissive maps. The surface map stores occlusion in red, roughness in green and metallic in blue. Each weapon uses four 2048 × 2048 maps.

| Weapon | Triangles | Grip coordinates |
| --- | ---: | --- |
| [Dawnfire](../../weapons/dawnfire.glb) | 31,750 | Pommel at Z = -0.416 and tip at Z = 1.923 |
| [Rose Talon](../../weapons/rose_talon.glb) | 28,860 per hand | One shared dagger with tip at (-0.213, 0, 1.311) and cutting edge on -X |
| [Meridian](../../weapons/meridian.glb) | 31,252 | Tail at Z = -1.52 and spearhead at Z = 3.23 |

<p align="center">
  <a href="../../../docs/media/dawnfire-full.webp"><img width="32.5%" src="../../../docs/media/dawnfire-full.webp" alt="Dawnfire held diagonally across the breastplate"></a>
  <a href="../../../docs/media/talons-full.webp"><img width="32.5%" src="../../../docs/media/talons-full.webp" alt="Rose Talons in reverse grips"></a>
  <a href="../../../docs/media/meridian-full.webp"><img width="32.5%" src="../../../docs/media/meridian-full.webp" alt="Meridian resting in both hands"></a>
</p>

The [weapon loader](../../../src/glb.cpp) maps glTF (X, Y, Z) to grip (X, Z, Y). Export the grip at the origin with an identity node transform and tangents. The game falls back to the corresponding procedural weapon if a file is missing or fails validation.

## Inspect the hero

1. Open a copy of the scene in [Wicked Editor](https://wickedengine.net/downloads.html). Frame the mesh in the viewport. The source GLB uses metres, +Y up, +Z forward. Wicked's glTF importer mirrors the forward axis.
2. In the Animation window, play one take at a time. **Pace_B** and **Stride_B** are the walking and running retreats. Compare them with **Stride_BL** and **Stride_BR**. The mixer uses sixteen directional clips, **Idle** and **Attack**. The source takes **Walk**, **Walk (Alt)** and **Run** remain available for comparison. Keep the 30 Hz linear key grid and Mixamo joint names when exporting.
3. For the finished character, open **Armory** in the game. The editor scene contains the body, luminous visor and short scarf. The long streamers, visor flares, weapons, lights and strike trails are runtime attachments. Press **F3** to enter [Practice](../../../docs/field-guide.md#try-the-practice-floor) and try the full rig with a close camera.

The [Editor manual](https://wickedengine.net/WickedEditor-Manual.pdf) covers scene import, animation controls, PBR materials, environment probes and humanoid settings.

## Rebuild the runtime scene

A normal game build already has the prepared scene. To import the source again, first run `Build.bat`. From an x64 Visual Studio developer prompt at the project root run

```bat
cmake --build build --target BakeHero
```

This optional target compiles [the asset tool](../../../tools/bake_hero.cpp) with the matching checkout's `Editor/ModelImporter_GLTF.cpp`. It loads the GLB with the DirectX 12 device, stops all tracks, disables automatic look-at and ragdoll simulation, names the root `Ashen Vow` and embeds the resources in a compressed archive. A second process checks the new archive.

The result is `build/hero-export/AshenVow.wiscene`. Inspect it before replacing the copy here. If the hero's proportions change, review the grip, visor and collar positions in [hero.cpp](../../../src/hero.cpp) and [actors.cpp](../../../src/actors.cpp). Run `bin\AshenVow.exe --qa --hero` to capture all three combos and check entry, exit and photo mode.

## Motion and attachments

The 120 Hz gameplay simulation owns position, attack timing, invulnerability and damage. [HeroRig](../../../src/hero.cpp) samples the imported clips by distance travelled and combat time. The [weapon poses](../../../src/motion.cpp) use hand-authored curves layered over these takes. No additional motion capture was recorded.

| Loadout | Motion |
| --- | --- |
| Dawnfire | Rising diagonal stance, lower running carry, two sweeping strikes and a full turn |
| Rose Talons | Matching reverse grips, one glove near the visor and one across the chest. A falling cut, a rising reply and a two-level spiral finish in a crossed pose. |
| Meridian | Two hands on the same shaft, two lunges and a turning sweep |

The arms follow shoulder, elbow and wrist rotations. Each glove has its own attachment offset measured from the closed finger pose. The two-handed solve adjusts the elbows after the imported collarbones move. During an interrupted spin, the hips, spine, neck and head carry their remaining rotation into the next pose. The turn slows continuously while the dash or cast starts on its usual tick. The visual turn follows rapid changes of aim without changing the combat clock.

The [upper-body layer](../../../src/posture.cpp) follows the hero's change in velocity in the room. A planted step turns the hips and the opposite shoulder in sequence. Three spinal joints share the twist. The collarbones move separately, the arms take time to settle and the neck turns toward a new aim. On a pause or a frozen frame the layer holds its pose. After a quiet moment the hero shifts weight and relaxes the arms.

The [footwork planner](../../../src/locomotion.cpp) blends neighboring directions relative to aim, then mixes the walk and run cycles by speed. Travel uses the distance the hero actually covered after collision resolution. Pushing against the edge stalls the stride. A sharp turn at rest replants one boot at a time. A dodge uses the travel direction for the legs and preserves the aimed heading for the upper body.

During a combo, the incoming support leg absorbs the lunge and the free boot steps through. The hips accelerate separately from the shoulder turn on a finisher. The leg solver samples the skinned heel and forefoot, compensates for boot roll and lowers the pelvis when either leg approaches full reach. The floor is planar in these chambers. Foot contacts use that plane.

For the Talons, the mixer applies a separate set of local rotations to the fifteen finger joints on each glove. The [rose profile](../../../src/talons.hpp) places the bright lip on local −X. In the ready pose both lips face the hero's forward axis, with the tips at different depths. The hand paths open sideways before dropping into a run, dash or cast.

The baked cowl and the two moving [scarf tails](../../../src/scarf.cpp) share a weathered oxblood palette. Each streamer follows a 22-link chain. A twill pattern and running stitches stay fixed to the cloth as the folds move. The gilt edges and chevrons catch the light without an emissive tint. The [trail renderer](../../../src/trails.cpp) stores each active blade tip after the wrist solve. Turning a frozen preview rotates both trail histories and the cloth with the hero. A frozen frame adds no duplicate samples. Combat, Photo Mode and the Armory share the rig and weapon scale.

## Check the animation

In the Meridian palm close-up (`study-2-palm.png`), a small edge of the red underskirt shows through the upper hip plate. This is easiest to see at the extreme zoom used for the grip study.

See the [v0.5.0 package checks](../../../docs/building.md#v050-results) and the [original movement study](../../../docs/hero-verification.md). In the v0.5.0 Armory, press **H** and switch between **1**, **2** and **3** to compare the three weapons in full view.

- Run `build\CombatTests.exe` to check grips, mirrored orientation, joint angles, cancellations, hit-stop, camera-relative turns and stride timing without a GPU.
- Run `bin\AshenVow.exe --qa --poses --ultra` to save 53 in-engine pose studies, including the front and profile of the crossed finish, in `screenshots`. These use controlled poses.
- Run `bin\AshenVow.exe --qa --hero` to drive the actual Armory, slow the previews, start a fight and save a photo. Other renderer checks include `--tour --talons` and `--tour --meridian`.
- Run `bin\AshenVow.exe --qa --strike --ultra` to orbit the first live Dawnfire swing in Photo Mode. Add `--talons` or `--meridian` to capture either of the other weapons.
- Run `bin\AshenVow.exe --qa --practice` for the live controls and checkpoint check. Use `--qa --footwork --scan --trace-only` for the speed, direction and planted-turn sweeps. Add `--body` to check the shoulder line and helmet across all three loadouts. Use `--combos`, `--dashes` or `--reactions` for the action scans. [Build and test instructions](../../../docs/building.md) cover the clip pipeline.
- Read `bin\run.txt` after a check. The rig line reports the largest angle between the wrist and forearm axes, the largest separation between the support socket and the shaft centreline, the lowest weapon endpoint and the minimum height of the boot tread in the model's coordinate system.
