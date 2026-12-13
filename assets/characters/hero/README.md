# The hero of Ashen Vow

The winged helm, red scarf and solar clasps come from the game's original portrait and cover art. A four-view turnaround generated through fal was used to make the mesh with Tripo, then Meshy supplied a Mixamo-compatible skeleton and five motion takes. Sixteen additional walk and run cycles were generated with MotionBricks and retargeted to the same body. The game attaches each weapon to the animated gloves at runtime.

![The Rose Talons combo in the live Armory, ending with both forearms crossed](../../../docs/media/rose-talons.gif)

*Rose Talons in the live Armory. Press H for full view, Space to play and F2 to freeze either cut. Drag to turn the hero and both trails together.*

| File | Purpose |
| --- | --- |
| [AshenVow.wiscene](AshenVow.wiscene) | Wicked scene used at runtime. Three 4096 × 4096 material maps, skin and animations are embedded. This is the only file in this directory required to play. |
| [character_all_anims.glb](character_all_anims.glb) | Editable source for reimport. It contains 30,654 indexed vertices, 48,218 triangles, tangent frames and a 66-joint rig. |

## Inspect the hero

1. Open a copy of the scene in [Wicked Editor](https://wickedengine.net/downloads.html). Frame the mesh in the viewport. The source GLB uses metres, +Y up, +Z forward. Wicked's glTF importer mirrors the forward axis.
2. In the Animation window, play one take at a time. **Pace_B** and **Stride_B** are the walking and running retreats. Compare them with **Stride_BL** and **Stride_BR**. The mixer uses sixteen directional clips, **Idle** and **Attack**. The source takes **Walk**, **Walk (Alt)** and **Run** remain available for comparison. Keep the 30 Hz linear key grid and Mixamo joint names when exporting.
3. For the finished character, open **Armory** in the game. The editor scene contains the body and short scarf. The long streamers, glowing lenses, three weapons, lights and strike trails are runtime attachments. Press **F3** to enter [Practice](../../../docs/field-guide.md#try-the-practice-floor) and try the full rig with a close camera.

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

The [scarf](../../../src/scarf.cpp) is a separate skinned mesh with two joint chains, cloth sheen and gold trim. The [trail renderer](../../../src/trails.cpp) stores each active blade tip after the wrist solve. Turning a frozen preview rotates both trail histories and the cloth with the hero. A frozen frame adds no duplicate samples. Combat, Photo Mode and the Armory share the rig and weapon scale.

## Check the animation

The [0.3.0 verification report](../../../docs/hero-verification.md) records the measurements for the packaged build.

- Run `build\CombatTests.exe` to check grips, mirrored orientation, joint angles, cancellations, hit-stop, camera-relative turns and stride timing without a GPU.
- Run `bin\AshenVow.exe --qa --poses --ultra` to save 53 in-engine pose studies, including the front and profile of the crossed finish, in `screenshots`. These use controlled poses.
- Run `bin\AshenVow.exe --qa --hero` to drive the actual Armory, slow the previews, start a fight and save a photo. Other renderer checks include `--tour --talons` and `--tour --meridian`.
- Run `bin\AshenVow.exe --qa --practice` for the live controls and checkpoint check. Use `--qa --footwork --scan --trace-only` for the speed, direction and planted-turn sweeps. Add `--body` to check the shoulder line and helmet across all three loadouts. Use `--combos`, `--dashes` or `--reactions` for the action scans. [Build and test instructions](../../../docs/building.md) cover the clip pipeline.
- Read `bin\run.txt` after a check. The rig line reports the largest angle between the wrist and forearm axes, the largest separation between the support socket and the shaft centreline, the lowest weapon endpoint and the minimum height of the boot tread in the model's coordinate system.
