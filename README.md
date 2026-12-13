<p align="center">
  <a href="https://github.com/xLillium/astrhades/releases/tag/v0.3.0"><img width="100%" src="docs/media/cover.webp" alt="Ashen Vow — a winged helm, a scarlet cloak and a temple beneath a burning eclipse"></a>
</p>

<h1 align="center">The Living Armory</h1>

<p align="center">
  <strong>Twelve chambers. Three guardians. One way back to daylight.</strong><br>
  Ashen Vow is a single-player isometric action roguelite built in C++ with <a href="https://github.com/turanszkij/WickedEngine">Wicked Engine</a>.
</p>

<p align="center">
  <a href="https://github.com/xLillium/astrhades/releases/download/v0.3.0/AshenVow-Descent-Windows-x64.zip"><img src="docs/media/windows.svg" width="262" alt="Download Ashen Vow v0.3.0 for Windows x64, 104 MiB ZIP"></a>
  &nbsp;
  <a href="https://github.com/xLillium/astrhades/releases/download/v0.3.0/AshenVow-Descent-showcase.mp4"><img src="docs/media/video.svg" width="214" alt="Download the 48-second gameplay trailer with sound, 1080p60 MP4"></a>
</p>

<p align="center">
  <a href="https://github.com/xLillium/astrhades/releases/tag/v0.3.0"><strong>v0.3.0 patch notes</strong></a> &nbsp;·&nbsp;
  Windows x64 &nbsp;·&nbsp; DirectX 12 &nbsp;·&nbsp; 104 MiB &nbsp;·&nbsp;
  <a href="#controls">Controls</a> &nbsp;·&nbsp;
  <a href="docs/field-guide.md">Field guide</a> &nbsp;·&nbsp;
  <a href="docs/building.md">Build</a>
</p>

<p align="center">
  <img width="100%" src="docs/media/living-armory.gif" alt="The Rose Talons spin beneath the eclipse, then Dawnfire faces Thessa’s rising tide and Avar’s rotating beam">
  <br>
  <sub><a href="https://raw.githubusercontent.com/xLillium/astrhades/master/docs/media/living-armory.gif">Open gameplay GIF</a> &nbsp;◆&nbsp; <a href="https://github.com/xLillium/astrhades/releases/download/v0.3.0/AshenVow-Descent-showcase.mp4">48-second trailer</a> &nbsp;◆&nbsp; <a href="https://github.com/xLillium/astrhades/releases/download/v0.3.0/AshenVow-Descent-gameplay.mp4">Full run with sound · 3:59 · 1080p60</a> &nbsp;◆&nbsp; <a href="docs/hero-verification.md#recording">Capture notes</a></sub>
</p>

## Play

1. Download the [Windows game ZIP](https://github.com/xLillium/astrhades/releases/download/v0.3.0/AshenVow-Descent-Windows-x64.zip) and **extract the whole folder**.
2. Open **Ashen Vow** and double-click **`Play.bat`**. The game runs offline. Keep `assets` and `bin` together.
3. Choose **Begin** for the winged sword, or visit the **Armory** to try the twin blades or spear. Pick a blessing, clear the room and walk up to a gate. Press **F** to enter or click a sign to walk there.

**Updating from v0.2.0?** Extract the game to a fresh folder. Progress lives in `%LOCALAPPDATA%\AshenVow`. Choose **Continue** to resume a descent. Preferences stay with each installation. [Save upgrade test](docs/hero-verification.md#upgrading-from-v020) · [What changed](CHANGELOG.md)

<details>
<summary>System requirements, saves and troubleshooting</summary>

- Windows 10 or 11 x64, a DirectX 12 GPU and a CPU with AVX, F16C and FMA3.
- If Windows reports a missing Visual C++ runtime, install the [Microsoft x64 Redistributable](https://aka.ms/vs/17/release/vc_redist.x64.exe).
- On the first launch, give the graphics driver time to prepare the scene. The ZIP includes the shader cache. You can also launch `bin\AshenVow.exe` directly.
- **Pause → Save & Leave** keeps the room checkpoint. **Continue** starts an unfinished fight from its entrance. Starting over replaces the checkpoint and forfeits unbanked Cinders.
- Progress and backups live in `%LOCALAPPDATA%\AshenVow`. Copy the whole folder to move a save. Preferences live in `bin\preferences.txt`.
- The build is unsigned. Compare the output of `Get-FileHash .\AshenVow-Descent-Windows-x64.zip` in PowerShell with [SHA256SUMS.txt](https://github.com/xLillium/astrhades/releases/download/v0.3.0/SHA256SUMS.txt).
- GitHub’s **Source code** downloads are for developers. See [building from source](docs/building.md) for the engine revision and compiler setup.

</details>

## Step onto the practice floor

The [rigged hero](assets/characters/hero/README.md) now moves the same way in the Armory and out in the chambers. Preview a loadout, then try it in **Practice**. You can experiment here without changing your equipment or your saved descent.

<p align="center">
  <a href="docs/media/footwork.gif"><img src="docs/media/footwork.gif" width="544" alt="The hero backs across the Cinderworks with Dawnfire, then strafes and dodges with the Rose Talons in the Drowned Halls"></a><br>
  <sub><a href="https://github.com/xLillium/astrhades/releases/download/v0.3.0/AshenVow-Footwork.mp4">Footwork · 20s</a> &nbsp;◆&nbsp; <a href="https://github.com/xLillium/astrhades/releases/download/v0.3.0/AshenVow-Hero.mp4">Armory and Photo Mode · 24s</a> &nbsp;◆&nbsp; <a href="https://github.com/xLillium/astrhades/releases/download/v0.3.0/AshenVow-Talons.mp4">Rose Talons · 18s</a></sub>
</p>

1. Open **Armory**, hover over the Rose Talons and press **Space** to preview the combo. Press **F3** or click the left stick for **Practice**.
2. Point at the bottom of the screen and press **F** to lock your facing. Hold **Ctrl + W**, add **A** or **D**, then release **Ctrl**. Watch the hero backpedal into a run while keeping the visor on target.
3. Hold **Tab** for quarter speed. Try dashing out of the third strike. Switch loadouts with **1–3** and compare the landings.
4. Press **F2** to freeze the action. Drag to orbit, scroll to zoom, then press **F12** for a clean PNG in `screenshots`. **F2** resumes play. [Practice controls](docs/field-guide.md#try-the-practice-floor) · [Photo Mode](docs/field-guide.md#photo-mode)

## Choose the next room

You're at full health when the first two gates open. Why take the healing room? **Ashen Causeway** also offers **Veil Cutter**, which turns a dodge into an attack that slices through an entire pack. Or take **Furnace Row**, fight an armored elite and pick **Wildfire** to ignite the ground on every third swing.

Clear either chamber and the power on its sign will be one of your first three choices.

<p align="center">
  <a href="docs/media/gates.webp"><img width="49%" src="docs/media/gates.webp" alt="Two open gates offer a Refuge in Ashen Causeway or an Elite Hunt in Furnace Row"></a>
  <a href="docs/media/route.webp"><img width="49%" src="docs/media/route.webp" alt="The map shows the entire route, completed chambers and rewards ahead"></a>
</p>

Press **M** to plan a route. Break urns for gold and visit the well in chambers **3, 7 and 11**. After a guardian falls, look for a quiet passage to [Nema or Ione](docs/field-guide.md#the-travelers). Each offers three keepsakes you can only find there.

**Play the route in the video.** Run `.\Play.bat --seed=37031` from the extracted game folder in PowerShell. Try the [recorded choices](docs/field-guide.md#play-the-recorded-route) or turn right at the first fork and see what changes.

## Make the weapon yours

<p align="center">
  <a href="docs/media/arsenal.webp"><img width="49%" src="docs/media/arsenal.webp" alt="The Armory with Dawnfire, Rose Talons and Meridian"></a>
  <a href="docs/media/mastery.webp"><img width="49%" src="docs/media/mastery.webp" alt="A guardian reward gives a choice of Phantom Dance, Second Spring or the Sunwheel mastery"></a>
</p>

| Weapon | Start with this | Try this mastery after a guardian |
| :--- | :--- | :--- |
| **Dawnfire** | Time the third swing to return an incoming bolt. | **Sunwheel** throws a spinning blade that hits on the way out and back. |
| **Rose Talons** | Stack three marks and spend them with Sunlance for 60 extra damage. | **Silken Step** applies all three marks as you dash through a target. |
| **Meridian** | Keep foes beyond 2.5 m for 35% more melee damage. | **Event Horizon** turns the finishing spin into a vortex that pulls enemies in and destroys bolts. |

Discover **48 powers** across six patrons and multiple runs. Take gifts from two compatible patrons to bring their **bond** into future draws. For example, combine Storm and Sun for a chance at **Twin Stars**, which sends lightning through the crowd every time Sunlance hits. Each realm gives one free redraw.

Open **Tab** to inspect your build, **C** for [all six bonds](docs/field-guide.md#bonds) or **G** from the journal for the [Book of Powers](docs/media/book.webp).

## Survive the guardians

<p align="center">
  <a href="docs/media/cinderworks.webp"><img width="32.5%" src="docs/media/cinderworks.webp" alt="Bront splits the floor of the Cinderworks along the line of his charge"></a>
  <a href="docs/media/tidal-wall.webp"><img width="32.5%" src="docs/media/tidal-wall.webp" alt="Thessa sends a wall of water across the Drowned Halls"></a>
  <a href="docs/media/eclipse.webp"><img width="32.5%" src="docs/media/eclipse.webp" alt="Avar sweeps the Eclipse Gardens with a rotating beam"></a>
</p>

| Chamber | Guardian | Read the floor |
| :---: | :--- | :--- |
| **4** | Bront, the Chainkeeper | Leave the lane after his charge. The stone splits along his path. |
| **8** | Thessa, the Undertow | Dash through the moving wall of water and keep a charge for the return. |
| **12** | Avar, the Sun Eater | Follow the rotating beam, then dash across it when the other attacks close in. |

At half health the guardian takes shelter behind a shield. Hunt down the guards to break it. Victory and defeat both bank **Cinders** from cleared chambers and optional feats. Spend them in the **Reliquary**, equip a new invocation and try the same seed again. Win once to open the [Ember Oaths](docs/field-guide.md#ember-oaths). Each offers a weapon mastery before the first fight and adds a new guardian attack. On Ember II, Thessa can send a second tide across the first.

## Controls

| Action | Keyboard and mouse | Xbox / XInput |
| :--- | :--- | :--- |
| Move | WASD, ZQSD or arrows | Left stick |
| Walk | Hold Ctrl while moving | Tilt left stick gently |
| Aim | Mouse | Right stick, release for auto-aim |
| Three-hit combo | Hold left click | Hold X or RB |
| Dash | Space or Shift | A, B or LB |
| Sunlance | Right click or E | Y or RT |
| Invoke at full charge | R | LT |
| Choose a blessing or purchase | Click or 1 / 2 / 3 | D-pad and A |
| Redraw blessings | R | Y |
| Use a nearby gate or well | F | A |
| Walk to a sign | Click or 1 / 2 | D-pad left / right |
| Build, map, bonds | Tab, M, C | View, then LB / RB |
| Collection from the journal or Reliquary | G | Y |
| Practice from the Armory | F3 | Click left stick |
| Photo Mode during play | F2 | Click right stick |
| Pause | Esc or P | Start |
| New run after a win or loss | R | Y |

**Dash through a hit** to gain charge, cut 1.42 seconds from Sunlance’s cooldown and turn your next immediate strike into a counter for 50 extra damage. Stand still to dash where you aim.

**Slam a foe into stone.** Put a wall or pillar behind a lighter enemy, then hit it with your finisher, dash strike or Sunlance. A solid impact adds 34 base damage and 5 invocation charge.

Use the **scroll wheel** to zoom, **F11** for fullscreen, **H** to toggle hints and **F12** to save a PNG. Options include separate effects and music levels, camera shake, controller rumble, reduced motion and reduced flashes. [Printable controls and quick start](How%20to%20play.txt)

## Inside the game

- [Combat](src/combat.cpp) advances at 120 Hz. The [animation mixer](src/hero.cpp) follows the same clock, solves the grip and passes the blade tip to [Wicked's trail renderer](src/trails.cpp). The [guardian attacks](src/rituals.cpp) use the same positions for warnings and damage.
- [Footwork](src/locomotion.cpp) blends eight walking and eight running takes against actual travel. Heel and toe samples place the boots on the floor. [Pursuing enemies](src/pursuit.hpp) plant their feet after collision resolution and react to the direction of a hit.
- The [upper body](src/posture.cpp) responds to each footfall. A change of direction travels from the hips through the spine, collarbones and elbows. Stop for a few seconds and the hero shifts weight and looks around.
- [GPU emitters](src/particles.cpp) add sparks and dust at the point of contact. Break an urn and the [bronze and clay pieces](src/fragments.cpp) tumble, bounce and settle on their edges.
- [Room generation](src/journey.cpp) shuffles floor plans, enemy packs and rewards from separate random streams. [The run state](src/descent.cpp) tracks choices and [the archive](src/archive.cpp) saves checkpoints separately from the player profile.
- [Wicked Engine](src/presentation.cpp) renders the [courts](src/courts.cpp), [landmarks](src/landmarks.cpp) and [characters](src/actors.cpp) with shadows, reflections, volumetric light and bloom. Balanced adds ambient occlusion and 2× MSAA. Ultra runs at native resolution with 4× MSAA and screen-space global illumination.
- [The mixer](src/audio.cpp) blends five synchronized musical parts with each realm’s ambience. The [original score](tools/score.py) and [new arrangements](tools/descent_score.py) are synthesized offline.
- The [title illustration](art/illustration.md) and [Descent paintings](art/descent.md) were made with image generation. The hero uses an embedded Wicked scene. C++ builds the [weapons](src/armory.cpp), [cloth streamers](src/scarf.cpp), creatures and architecture with [procedural materials](tools/realm_materials.py).

### Run the combat tests

A C++17 compiler and CMake 3.20 or newer are enough to test the simulation, room generator, powers and save recovery.

```sh
cmake -S . -B build/tests -DASHEN_TESTS_ONLY=ON -DCMAKE_BUILD_TYPE=Release
cmake --build build/tests --config Release
ctest --test-dir build/tests -C Release --output-on-failure
```

[Build the Windows game](docs/building.md) · [v0.3.0 test results](docs/hero-verification.md) · [v0.2.0 test results](docs/verification.md) · [Release history](CHANGELOG.md) · [Title screen](docs/media/title-descent.webp) · [Report a bug](https://github.com/xLillium/astrhades/issues/new)

<p align="center">
  <sub>Created in <a href="https://t3.codes">T3 Code</a> &nbsp;◆&nbsp; Powered by <a href="https://github.com/turanszkij/WickedEngine">Wicked Engine</a></sub>
</p>
