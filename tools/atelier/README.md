# Building the cast

The game loads the finished characters from [assets/characters](../../assets/characters). Blender is needed only to make or edit those exports. The [hero](../../assets/characters/hero/README.md) has a separate skeleton and animation pipeline.

[![The three guardians at portrait distance in Wicked Engine](../../docs/media/cast-guardians.webp)](BRIEF.md)

## One character from drawing to game

Use 64-bit Blender 5.3.1. Start in the repository root in PowerShell. These commands start a clean, headless process and use the Python and NumPy that ship with Blender. The inputs are local. No service credentials are required.

```powershell
$blender = "$env:USERPROFILE\tools\blender\blender.exe"
$common = @('--background','--factory-startup','--threads','5','--python-exit-code','1')
$builder = 'tools/atelier/src/build.py'

& $blender @common --python $builder -- bront --fast --study --review --motion --portrait
```

Open `build/atelier/bront/draft/views.png`, `motion.png` and `portrait.png`. The first sheet gives the four elevations, a posed view, a clay study, a silhouette and the view from the arena. The motion sheet samples the character's actions. For an individual pose, use a clip name as it appears in the character module and a normalized time from 0 to 1.

```powershell
& $blender @common --python $builder -- bront --fast --study --portrait --clip Quake --time 0.5 --angle 56 --elev 11
```

A production build packs the source into `out/bront.blend`, exports `out/bront.glb`, then imports the GLB in a fresh scene for validation. Add `--install` to replace the game asset and its portrait tile after the checks pass. Exit the game before installing and launch it again to pick up the revision.

```powershell
& $blender @common --python $builder -- bront --review --motion --portrait --install
```

Pass a space-separated list of names to build a group, or `all` for the whole cast. A single process renders characters in order. Keep the GPU free of other renders and game captures. Cycles uses OptiX when available and falls back to the CPU. Review files and `.blend` projects stay local. Keep the scripts, the four source drawings, the runtime GLB and the matching [portrait sheet](../../assets/art/bestiary.png) together when sharing a change.

To test the saved project independently of the export, run the following command after a full install. For a single character, replace `all` with its role. It reopens each file in memory with scripts disabled, checks its packed drawings, material images, mesh coordinates, bones and attachments, plays the midpoint of every take and verifies the return to bind pose. The last flag compares the generated and installed GLB hashes.

```powershell
& $blender @common --python tools/atelier/src/audit.py -- all --installed
```

The project opens in its neutral pose. Select the armature and choose an `AN_*` action in the Action Editor. The muted NLA tracks keep the other takes available. Each take begins at frame 1. The ground guide, collision proxies and image planes live in separate hidden collections.

## What to edit

Start with the [art brief](BRIEF.md). Each character has its own module under [src](src). For example, [bront.py](src/bront.py) describes the muzzle, horns, torso, accessories, skeleton and the body mechanics of the slam. The four images in [art/turnarounds](../../art/turnarounds) supply proportions and surface motifs. They are packed into the native Blender project as hidden reference planes.

| Edit | Source |
|---|---|
| Contours, sweeps, chains, trim and surface weights | [forms.py](src/forms.py) |
| Anatomy, hands, costume relief | [anatomy.py](src/anatomy.py) |
| View registration, texture projection, UV packing, normal and surface maps | [paint.py](src/paint.py) |
| Manifold geometry, scene collections, skin and sockets | [scene.py](src/scene.py) |
| Joint targets, soft elbow extension, leg planting, 30 Hz bake | [animation.py](src/animation.py) |
| Cycles lighting, review cameras, portrait crops | [review.py](src/review.py), [portraits.py](src/portraits.py) |
| Engine import and pose evaluation | [glb.cpp](../../src/glb.cpp), [ensemble.cpp](../../src/ensemble.cpp) |
| Attachment effects and stage lighting | [accents.cpp](../../src/accents.cpp), [actors.cpp](../../src/actors.cpp) |

The drawing axes are horizontal distance from the centre, image row increasing down, and depth toward the viewer. The authored height and sole row set the metre conversion. Blender uses Z up and faces −Y. The GLB uses Y up and faces +Z. The importer reflects X once for Wicked's handedness. Keep the root at the origin and use the bind position for socket offsets.

## Performance and pose checks

`build/atelier/<name>/checks.json` records rest bounds, topology, clip timings and the frame with the largest step for each action. The clearance pass evaluates the weighted vertices throughout the clip. It reports the lowest point on the model, airborne gaps and overlap pairs between hands and the rest of the costume. Check intentional contact in context. A chain brushing a cuff and a glove passing through a face warrant different fixes.

Use [strain.py](src/strain.py) to locate stretched edges. It compares each edge of the deformation grid with its bind length, ignoring rigid parts. `strain.json` lists the largest absolute changes per patch in millimetres, the responsible frame and the corresponding coordinates in the drawing. Inspect the marked frame and the frames on either side. An extending shoulder is expected to change silhouette. A metal rim that doubles in length needs a different attachment.

The `--review` pass also produces `silhouette.png`. Read across the top row for front and back and the bottom row for left and right. Cyan marks a shape in the drawing that the sculpt misses. Amber marks extra volume in the model. The white contour is the mesh. Use the sheet to locate a discrepancy, then compare the paired profiles and the clay render. Allow for intentional differences such as leg separation, rig clearance around a skirt, or the farther paw visible in only one drawing.

```powershell
& $blender @common --python tools/atelier/src/silhouette.py -- bront hound
& $blender @common --python tools/atelier/src/performance.py -- bront hound
& $blender @common --python tools/atelier/src/clearance.py -- bront --clip Quake
& $blender @common --python tools/atelier/src/strain.py -- bront --clip Quake
```

A combat clip reaches release at 0.5. For a traveling move the rush ends at 0.75. The game maps these points to the actual windup, rush and recovery times. It keeps movement, collisions, damage and attack indicators in the combat simulation. The renderer adds joint blending, support-foot constraints and the response to hits. Idle, pursuit and guard cycles must return to the same pose.

After building the game, compare the installed rigs with the Blender controls. This check is independent of the GLB import loop. A diagnostic run records positions and basis vectors for all bones and sockets at seven interior frames per clip. The comparison evaluates those keys and both endpoints from the authoring code in Blender. Include `--all-keys` for every baked frame, including long idle loops and brief landings. The checker requires the entire roster and matches both the position and the up and forward axes of each bone and socket. It fails on half a millimetre of position error or 0.05 degrees of axis error.

```powershell
.\Build.bat
$run = Start-Process -FilePath .\bin\AshenVow.exe -ArgumentList '--qa --verify-cast --all-keys --frames=62' -WindowStyle Hidden -PassThru -Wait
if ($run.ExitCode -ne 0) { throw 'Check bin/run.txt' }
& $blender @common --python tools/atelier/src/compare.py
```

Inspect the unit in the [Bestiary](../../docs/field-guide.md#meet-the-cast) with **B** from the title, then in the arena with the normal combat camera. Check the first readable attack frame, the hit and the recovery. Pay attention to visibility behind the boss HUD, foot shadows, the angle of the head during turns and the position of effects after a stagger.

## Check garment fit

The regular bake tests skinned fingers against the body, head and the opposite hand. Check additional pairs by mesh group when fitting a new costume. The example below tests Bront’s forearm plates and chains against his collar, head and waist on every frame of the slam.

```powershell
& $blender @common --python tools/atelier/src/intersections.py -- bront 'Cuffs|Chains' 'Gorget|Muzzle|Mask|Apron' --clip Quake --new
```

The two group patterns are full regular expressions. The optional `--new` switch excludes strips that already touch at bind. Leave it off when checking the original fit. Each result names both part indices, the normalized time of peak contact and the first and last affected samples. Inspect flagged contacts in motion. A clasp touching a strap is expected, while a hand passing through a plate needs a change to the pose.

## Check in motion

Add `--cast-stress` to the verification command to sample three simulated descents, one for each player loadout. Watch `bin/run.txt` for the shortest ground clearance and the largest per-tick change. The run must exercise all nine enemy rigs. It checks planted foot drift, skin buffer reuse, mid-attack interruptions and the floor height of the actual weighted mesh. A joint moving over 25 degrees or 25 cm in a single simulation step fails the continuity check. The following tables use tabs and include the header row.

| File in `bin` | What it records |
|---|---|
| `cast-ground.tsv` | Lowest skinned vertex and nearest bone in combat, sampled at 30 Hz and every simulation step around release |
| `cast-transitions.tsv` | Large changes in joint position or rotation, with the surrounding combat state, hit and stride |
| `cast-framing.tsv` | Guardian crown, ring and foot positions plus player framing in the 16∶9 camera |

During a live tour, `--cast-stills` adds screenshots near each distinct move's windup, rush and two recovery points. Filenames include the subject, clip and beat index (0 to 3). The tour only captures moves the AI performs in that run. It writes to `screenshots` and uses an isolated profile.

```powershell
$check = Start-Process -FilePath .\bin\AshenVow.exe -ArgumentList '--qa --verify-cast --cast-stress --frames=62' -WindowStyle Hidden -PassThru -Wait
if ($check.ExitCode -ne 0) { throw 'Check bin/run.txt' }
$tour = Start-Process -FilePath .\bin\AshenVow.exe -ArgumentList '--qa --tour --talons --cast-stills --width=1600 --height=900' -WindowStyle Hidden -PassThru -Wait
if ($tour.ExitCode -ne 0) { throw 'Check bin/run.txt' }
```


## Check the production assets

Use `--qa --bestiary` for the title entry, centered figure, release pose and close-up of every character. Add `--subject=1` for Bront alone. Subjects run from 1 to 11 in the order shown in the book. Use `--qa --visitors` to check the animated offerings, alternate illustrations and return to the real room.

The [asset reader](../../src/glb.cpp) expects one skin rooted at `Root`, parents before children, unit scale, a single material and at most 30 indexed triangle batches. Each vertex needs a normal, UV0 and up to four normalized influences. The builder checks for four embedded image maps, a known action list and the required sockets. Cap joints at 128 and clips at 24. Names are case-sensitive. A valid asset in the wrong slot also fails the startup check if its moves or attachments differ.

Use the role names below for builds. Every enemy has `Idle`, `Arrive` and `Fall` as well. The two travelers each have `Idle` and `Gift`.

| Build argument | Character | Additional actions |
|---|---|---|
| `bront` | Bront | Move, Guard, Dash, Sweep, Quake, Surge |
| `thessa` | Thessa | Guard, Surge, Fan, Whirlpool, Orbit |
| `avar` | Avar | Move, Guard, Dash, Quake, Nova, Judgment, Orbit, Sweep, Surge |
| `hound` | Ash Hound | Move, Bite |
| `seer` | Seer | Fan |
| `titan` | Titan | Move, Hammer |
| `harpy` | Harpy | Fan, Dive |
| `reaper` | Reaper | Dive, Sweep |
| `ward` | Soul Ward | Hex |
| `nema` | Nema | — |
| `ione` | Ione | — |

The release ZIP takes models directly from `assets/characters`. It includes the book atlas and game assets. It omits the Blender projects, turnaround drawings, authoring code and temporary inspection renders. Use the [package checks](../../docs/building.md#package-and-verify) to verify the contents in a separate directory.
