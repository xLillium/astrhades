# The hero of Ashen Vow

The winged helm, red scarf and solar clasps come from the game's original portrait and cover art. A four-view turnaround generated through fal was used to make the mesh with Tripo, then Meshy supplied a Mixamo-compatible skeleton and five motion takes. The game attaches each weapon to the animated gloves at runtime.

![The Rose Talons combo in the live Armory, ending with both forearms crossed](../../../docs/media/rose-talons.gif)

*Rose Talons in the live Armory. Press H for full view, Space to play and F2 to freeze either cut. Drag to turn the hero and both trails together.*

| File | Purpose |
| --- | --- |
| [AshenVow.wiscene](AshenVow.wiscene) | Wicked scene used at runtime. Three 4096 × 4096 material maps, skin and animations are embedded. This is the only file in this directory required to play. |
| [character_all_anims.glb](character_all_anims.glb) | Editable source for reimport. It contains 30,654 indexed vertices, 48,218 triangles, tangent frames and a 66-joint rig. |

## Inspect the hero

1. Open a copy of the scene in [Wicked Editor](https://wickedengine.net/downloads.html). Frame the mesh in the viewport. The source GLB uses metres, +Y up, +Z forward. Wicked's glTF importer mirrors the forward axis.
2. In the Animation window, play one take at a time. The runtime samples **Idle**, **Walk (Alt)**, **Run** and **Attack**. The second walk named **Walk** remains available for comparison. Keep the 30 Hz linear key grid and Mixamo joint names when exporting.
3. For the finished character, open **Armory** in the game. The editor scene contains the body and short scarf. The long streamers, glowing lenses, three weapons, lights and strike trails are runtime attachments.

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

The arms follow shoulder, elbow and wrist rotations. Each glove has its own attachment offset measured from the closed finger pose. The two-handed solve adjusts the elbows after the imported collarbones move. An interrupted action blends its remaining rotation into the next pose. The visual turn follows rapid changes of aim without changing the combat clock.

The standing pose staggers the boots and transfers weight across the lead step. During movement the mixer synchronizes stride and footsteps with ground speed. It samples the skinned tread vertices of each boot to keep the feet above the floor.

For the Talons, the mixer applies a separate set of local rotations to the fifteen finger joints on each glove. The [rose profile](../../../src/talons.hpp) places the bright lip on local −X. In the ready pose both lips face the hero's forward axis, with the tips at different depths. The hand paths open sideways before dropping into a run, dash or cast.

The [scarf](../../../src/scarf.cpp) is a separate skinned mesh with two joint chains, cloth sheen and gold trim. The [trail renderer](../../../src/trails.cpp) stores each active blade tip after the wrist solve. Turning a frozen preview rotates both trail histories and the cloth with the hero. A frozen frame adds no duplicate samples. Combat, Photo Mode and the Armory share the rig and weapon scale.

## Check the animation

The [0.3.0 verification report](../../../docs/hero-verification.md) records the measurements for the packaged build.

- Run `build\CombatTests.exe` to check grips, mirrored orientation, joint angles, cancellations, hit-stop, camera-relative turns and stride timing without a GPU.
- Run `bin\AshenVow.exe --qa --poses --ultra` to save 53 in-engine pose studies, including the front and profile of the crossed finish, in `screenshots`. These use controlled poses.
- Run `bin\AshenVow.exe --qa --hero` to drive the actual Armory, slow the previews, start a fight and save a photo. Other renderer checks include `--tour --talons` and `--tour --meridian`.
- Read `bin\run.txt` after a check. The rig line reports the largest angle between the wrist and forearm axes, the largest separation between the support socket and the shaft centreline, the lowest weapon endpoint and the minimum height of the boot tread in the model's coordinate system.
