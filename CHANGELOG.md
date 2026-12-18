# Ashen Vow · Release history

The images and loops on this page show the current build. Each release heading links to its original downloads and recordings.

## [v0.5.0 · The Reforged Armory](https://github.com/xLillium/astrhades/releases/tag/v0.5.0) · 18 December 2026

**[Download the Windows x64 game and Studio · 397.34 MiB](https://github.com/xLillium/astrhades/releases/download/v0.5.0/AshenVow-Descent-Windows-x64.zip)** &nbsp;·&nbsp; [48-second trailer](https://github.com/xLillium/astrhades/releases/download/v0.5.0/AshenVow-Descent-showcase.mp4) &nbsp;·&nbsp; [Armory and Photo Mode · 24s](https://github.com/xLillium/astrhades/releases/download/v0.5.0/AshenVow-Hero.mp4) &nbsp;·&nbsp; [Checksums](https://github.com/xLillium/astrhades/releases/download/v0.5.0/SHA256SUMS.txt)

Watch the gold stitching on the scarf as the hero turns. The blades stop first. The two tails swing past the shoulder, then settle against the armor.

The second pass of the **Baku hero** brings worn enamel, brass fasteners and stitched leather to Ashen Vow. **Dawnfire**, the **Rose Talons** and **Meridian** have new models and materials. The same three weapons travel from the Armory to the last chamber.

<p align="center">
  <img width="100%" src="docs/media/cover.webp" alt="The winged hero with Dawnfire and an oxblood scarf under the Armory eclipse">
</p>

### Start here

Extract the entire ZIP into a fresh folder and open **Ashen Vow**. Both launchers work offline.

| Open | What to try |
|---|---|
| **`Play.bat`** | Choose **Armory** and press **H** for full view. Press **1–3** to switch weapons, **Space** to swing and **Shift** to slow the combo. Freeze a pose with **F2** and drag to turn it. |
| **`Studio.bat`** | Select the hero and search for `Talons back left` with **Ctrl+F**. Pause with **Space** and step with **← / →**. **Shift + 1–3** changes the loadout. |

**Returning players** can choose **Continue** to resume a saved descent. Progress lives in `%LOCALAPPDATA%\AshenVow`. Preferences stay with each installation.

### Three weapons in motion

<p align="center">
  <a href="docs/media/dawnfire.webp"><img width="32.5%" src="docs/media/dawnfire.webp" alt="Dawnfire catches an Ash Hound with a sweeping cut"></a>
  <a href="docs/media/talons.webp"><img width="32.5%" src="docs/media/talons.webp" alt="The Rose Talons strike at close range"></a>
  <a href="docs/media/meridian.webp"><img width="32.5%" src="docs/media/meridian.webp" alt="Meridian reaches across the Cinderworks"></a>
</p>

- **Dawnfire** rests diagonally across the breastplate. Follow the green edge into the third swing to time a reflected bolt.
- **Rose Talons** share one dagger model between the two gloves. Hold the combo and watch the reverse grips cross at the finish. [Slow-motion loop](docs/media/rose-talons.gif) · [Full take · 18s](https://github.com/xLillium/astrhades/releases/download/v0.5.0/AshenVow-Talons.mp4)
- **Meridian** sits in both hands. The crescent head traces a wide arc as the hero steps through the finishing sweep.

The [winged helm and cowl](docs/media/helm.webp) share four 4K maps with the armor. Each weapon carries four 2K PBR maps. The weathered oxblood streamers pick up the folds and gilt thread of the cowl. [Model and rig notes](assets/characters/hero/README.md) · [Studio review files](docs/studio.md#try-two-saved-reviews)

### Watch the descent

[![All three weapons and the three guardian fights](docs/media/living-underworld.gif)](https://github.com/xLillium/astrhades/releases/download/v0.5.0/AshenVow-Descent-showcase.mp4)

[Full run with sound · 3:59](https://github.com/xLillium/astrhades/releases/download/v0.5.0/AshenVow-Descent-gameplay.mp4) · [Footwork · 20s](https://github.com/xLillium/astrhades/releases/download/v0.5.0/AshenVow-Footwork.mp4) · [Meet the cast · 22s](https://github.com/xLillium/astrhades/releases/download/v0.5.0/AshenVow-Cast.mp4)

Run `.\Play.bat --seed=37031` in PowerShell to [follow the recorded route](docs/field-guide.md#play-the-recorded-route). All five takes were recorded again on Ultra with scripted inputs and in-engine cameras. The trailer cuts between them on the beat. [Recording commands](docs/building.md#recreate-the-release-videos)

### System requirements and checks

The unsigned Windows build requires Windows 10 or 11 x64, a DirectX 12 GPU and a CPU with AVX, F16C and FMA3. The ZIP includes the shader cache. The six MP4s are optional.

The extracted game loaded the Pass 2 scene and all three weapon files. It passed four launch checks, full Oathbound and Ember III runs, and a sweep of 358 Studio takes. [Package checks](docs/building.md#v050-results) · [Controls](README.md#controls) · [Full changes](https://github.com/xLillium/astrhades/compare/v0.4.0...v0.5.0)

**Windows ZIP SHA-256**

`e30c1b4644d89b2c79843c54c971fb747e80f37037d2bd7c1646e05b25cb7baf`

## [v0.4.0 · The Living Underworld](https://github.com/xLillium/astrhades/releases/tag/v0.4.0) · 14 December 2026

**[Download the Windows x64 game and Studio · 333 MiB](https://github.com/xLillium/astrhades/releases/download/v0.4.0/AshenVow-Descent-Windows-x64.zip)** &nbsp;·&nbsp; [48-second trailer](https://github.com/xLillium/astrhades/releases/download/v0.4.0/AshenVow-Descent-showcase.mp4) &nbsp;·&nbsp; [Meet the cast · 22s](https://github.com/xLillium/astrhades/releases/download/v0.4.0/AshenVow-Cast.mp4) &nbsp;·&nbsp; [Checksums](https://github.com/xLillium/astrhades/releases/download/v0.4.0/SHA256SUMS.txt)

Watch Bront’s shoulders drop before he charges. Look for the seam in the stone as he passes. You have a moment to move before the floor splits.

All six creatures, three guardians and both travelers have new models and animations. Watch a move in the **Bestiary**, take it on in the chambers or slow it down to a single frame in **Studio**.

<p align="center">
  <img width="100%" src="docs/media/living-underworld.gif" alt="Bront’s charge, Thessa’s tidal wall and Avar’s eclipse ray">
</p>

### Start here

Extract the entire ZIP into a fresh folder and open **Ashen Vow**. Both launchers work offline.

| Open | What to try |
|---|---|
| **`Play.bat`** | Choose **Begin** for a descent or press **B** for the [Bestiary](docs/field-guide.md#meet-the-cast). All eleven entries are open from the start. |
| **`Studio.bat`** | Press **Ctrl+F**, search for `Thessa Whirlpool` and hit **Enter**. Switch to the arena with **T**, pause with **Space** and step through the windup with **← / →**. |

**Returning players** can choose **Continue** to pick up a saved descent. Progress lives in `%LOCALAPPDATA%\AshenVow`. Keep the old folder if you want its local preferences. Upgrades from the published v0.2.0 and v0.3.0 games passed [save and restart checks](docs/cast-verification.md#saved-games).

### Meet the cast

- **Bront, Thessa and Avar** carry their movement through their chains, fins and wings. The Bestiary uses the same rigs as the fights. Press **Space** to replay a move, hold **Shift** for quarter speed and **F2** to freeze it.
- **Ash Hounds, Seers, Titans, Harpies, Reapers and Soul Wards** have distinct silhouettes and attack cues. Watch the Harpy fold its wings and the Ward close its eye. A change of direction now travels through the body as a pursuer brakes or turns.
- **Nema and Ione** meet you in person at Lantern Quay and the Star Forge. Press **V** or controller **Y** to switch to the painted portrait while choosing a keepsake. Reduced Motion opens on the painting.

[![Bront, Thessa and Avar in the Bestiary](docs/media/cast-guardians.webp)](docs/field-guide.md#meet-the-cast)

### When the arena fills up

- The hero shifts weight into a dodge. Shoulders and elbows follow through when you change direction or interrupt a move.
- Guardian shields, chains and the foam on Thessa’s tide fade locally as they pass in front of the hero. The floor warnings keep their shape.
- Hit sparks follow the impact. Damage numbers stack away from the helm and the brightest flashes leave more of the armor visible.

### Studio comes with the game

The opening lineup shows all twelve characters in motion. Search **358 takes**, including **82 source clips**, actions, powers and effects. Pause, reverse, loop or step one simulation tick at a time. Turn on the rig with **G**, switch surfaces with **F3** or isolate the effects.

[![Studio shows the complete Ashen Vow cast in one view](docs/media/studio-overview.webp)](docs/studio.md)

**Ctrl+click** to pin a note. **F12** saves a still and **E** exports a silent loop. Drag the original PNG or GIF back into Studio to reopen it with the same camera and timeline. [Try two saved reviews](docs/studio.md#try-two-saved-reviews).

### Watch a run or follow the route

[Full descent with sound · 3:59](https://github.com/xLillium/astrhades/releases/download/v0.4.0/AshenVow-Descent-gameplay.mp4) · [Armory and Photo Mode · 24s](https://github.com/xLillium/astrhades/releases/download/v0.4.0/AshenVow-Hero.mp4) · [Rose Talons · 18s](https://github.com/xLillium/astrhades/releases/download/v0.4.0/AshenVow-Talons.mp4) · [Footwork · 20s](https://github.com/xLillium/astrhades/releases/download/v0.4.0/AshenVow-Footwork.mp4)

Run `.\Play.bat --seed=37031` in PowerShell from the game folder. Follow the [timestamped route](docs/field-guide.md#play-the-recorded-route) through both havens or take the other gate at the first fork. The videos use scripted inputs and in-engine cameras. [Capture details](docs/cast-verification.md#recording).

### System requirements and checks

The Windows build is unsigned. It requires Windows 10 or 11 x64, a DirectX 12 GPU and a CPU with AVX, F16C and FMA3. The ZIP includes the shader cache. The first launch can take a few seconds. The MP4s are optional.

The extracted ZIP passed twelve launches, full Oathbound and Ember III victories, six consecutive runs and a sweep of every Studio take. Testing used one Windows PC with a GeForce RTX 2080 Ti. Controller input was simulated. [Verification report](docs/cast-verification.md) · [Controls](README.md#controls) · [Full changes](https://github.com/xLillium/astrhades/compare/v0.3.0...v0.4.0)

**Windows ZIP SHA-256**

`e8813edeb3bc689b76160cf8244f21afcbdbe12a179676ba03e74a240db2f7f0`

## [v0.3.0 · The Living Armory](https://github.com/xLillium/astrhades/releases/tag/v0.3.0) · 13 December 2026

**[Download the Windows x64 game · 104 MiB](https://github.com/xLillium/astrhades/releases/download/v0.3.0/AshenVow-Descent-Windows-x64.zip)** &nbsp;·&nbsp; [48-second trailer](https://github.com/xLillium/astrhades/releases/download/v0.3.0/AshenVow-Descent-showcase.mp4) &nbsp;·&nbsp; [Full run · 3:59](https://github.com/xLillium/astrhades/releases/download/v0.3.0/AshenVow-Descent-gameplay.mp4) &nbsp;·&nbsp; [Checksums](https://github.com/xLillium/astrhades/releases/download/v0.3.0/SHA256SUMS.txt)

Open the **Armory**, hover over the Rose Talons and press **Space**. Hold **Shift** as the hero turns, then press **F2** when the two trails cross. Drag the scene around. You can follow the movement from the foot taking the weight all the way up to the scarf catching up behind the helm.

That same hero now fights in all twelve chambers of **Ashen Vow**.

<p align="center">
  <img width="100%" src="docs/media/living-armory.gif" alt="The Rose Talons spin, Thessa's tidal wall and Avar's eclipse ray">
</p>

**First launch** · Extract the whole ZIP, open **Ashen Vow** and double-click **`Play.bat`**. Choose **Begin** for a descent or **Armory → Practice** to try all three loadouts. The game runs offline. GitHub’s *Source code* archives are for developers.

### Movement you can feel

- **Back away without losing your aim.** Eight walks and eight runs blend with your actual travel, including both backward diagonals. The boots gather when you stop. Turn in place and the hero steps around the planted foot.
- **Change direction mid-combo.** The hips lead, the chest turns against the stride and the head follows your aim. Dash out of a spin and the shoulders finish the turn while the legs catch the landing.
- **Read the hit.** The hero braces toward an impact and drops to one knee in defeat. Pursuing enemies plant their feet after a collision. A launched enemy leaves the floor and absorbs the landing.
- **Hear the footfalls.** Steps and landings trigger sound and dust together. A perfect dodge, a heavy hit and a dash have different controller pulses. Adjust rumble and camera shake separately in **Options**.

### Three ways to move

<p align="center">
  <a href="docs/media/dawnfire.webp"><img width="32.5%" src="docs/media/dawnfire.webp" alt="Dawnfire against a charging hound"></a>
  <a href="docs/media/talons.webp"><img width="32.5%" src="docs/media/talons.webp" alt="The Rose Talons cut across a charging Hound"></a>
  <a href="docs/media/meridian.webp"><img width="32.5%" src="docs/media/meridian.webp" alt="Meridian in the Cinderworks"></a>
</p>

| Loadout | Look for it in motion |
| --- | --- |
| **Dawnfire** | The sword rests across the chest, drops as you run and rises into the first swing. |
| **Rose Talons** | The two blades frame the visor, separate through the spin and cross on the return. |
| **Meridian** | Both hands travel with the spear through the lunge and the wide finishing sweep. |

[Armory and Photo Mode · 24s](https://github.com/xLillium/astrhades/releases/download/v0.3.0/AshenVow-Hero.mp4) &nbsp;·&nbsp; [Footwork · 20s](https://github.com/xLillium/astrhades/releases/download/v0.3.0/AshenVow-Footwork.mp4) &nbsp;·&nbsp; [Rose Talons · 18s](https://github.com/xLillium/astrhades/releases/download/v0.3.0/AshenVow-Talons.mp4) &nbsp;·&nbsp; [How the hero was built](assets/characters/hero/README.md)

### Try it in a minute

1. **Enter Practice** with **F3** or a left-stick click in the Armory. Your current descent and equipment stay intact.
2. **Lock facing** by pointing toward the bottom edge and pressing **F**. Hold **Ctrl + W**, add **A** or **D** and release **Ctrl** to break into a run. Tap **Space** to dodge. Hold **Tab** to watch the landing at quarter speed.
3. **Switch weapons** with **1–3**. Each change brings you back to the middle of the chamber.
4. **Enter Photo Mode** with **F2** during Practice or combat. Orbit, zoom, adjust focus or press **I** to isolate the hero. **F12** saves a clean PNG in `screenshots` next to the launcher. **F2** resumes the action.

[Keyboard and controller guide](docs/field-guide.md#inspect-your-hero) · [Follow all 15 choices in the recorded run](docs/field-guide.md#play-the-recorded-route)

### The arena reacts

- Sparks and soft dust come from Wicked Engine’s GPU emitters. Bronze plates and broken pottery tumble, bounce and settle. **Reduced Motion** limits debris, impact kick and dash look-ahead.
- The camera follows a dash and eases back into position. **Photo Mode** lets you move in close while the fight stays frozen.
- **Performance**, **Balanced** and **Ultra** trade scene resolution, shadows and reflections against frame time. Ultra adds screen-space indirect lighting and 4× MSAA. The HUD stays at native resolution on every preset.

### Upgrading and compatibility

**Coming from v0.2.0?** Extract to a fresh folder. Progress lives in `%LOCALAPPDATA%\AshenVow`. **Continue** resumed a saved Cinder Court run with Dawnfire and Afterimage after a visit to Practice. That upgrade test covered one first-chamber save. Graphics and control preferences stay with each installation in `bin\preferences.txt`.

Windows 10 or 11 x64, DirectX 12 and a CPU with AVX, F16C and FMA3 are required. The game is unsigned. Compare the ZIP with [SHA256SUMS.txt](https://github.com/xLillium/astrhades/releases/download/v0.3.0/SHA256SUMS.txt) before launching. If Windows reports a missing runtime, install the [Microsoft x64 Redistributable](https://aka.ms/vs/17/release/vc_redist.x64.exe).

<details>
<summary><strong>Verification, known limits and source changes</strong></summary>

- In a steady backward run at 60 Hz, mean horizontal movement of the boot near the floor fell from **11.90 to 1.42 mm per sampled frame** against the earlier rig prototype. This comparison excludes starts, stops and attacks. Quick redirects during a strike can still show some movement.
- The combat suite passed **3,170,230 checks**. The packaged game passed twelve launch checks, a complete Ember III run and six back-to-back runs across all three loadouts, with three wins and three defeats.
- XInput was simulated. Physical controller vibration still needs a hands-on check. Resizing the window or switching graphics quality can briefly interrupt smooth playback.
- All five videos are **1080p60** with stereo sound. The full run uses a scripted pilot. The close-ups include staged encounters, slow motion and Photo Mode.

[Measurements and test method](docs/hero-verification.md) · [Build and reproduce](docs/building.md) · [Full source comparison](https://github.com/xLillium/astrhades/compare/v0.2.0...v0.3.0)

</details>

## [v0.2.0 · The Descent](https://github.com/xLillium/astrhades/releases/tag/v0.2.0) · 12 December 2026

**[Download the Windows x64 game · 90.2 MiB](https://github.com/xLillium/astrhades/releases/download/v0.2.0/AshenVow-Descent-Windows-x64.zip)** &nbsp;·&nbsp; [48-second trailer](https://github.com/xLillium/astrhades/releases/download/v0.2.0/AshenVow-Descent-showcase.mp4) &nbsp;·&nbsp; [Full run · 1080p60](https://github.com/xLillium/astrhades/releases/download/v0.2.0/AshenVow-Descent-gameplay.mp4) &nbsp;·&nbsp; [Checksums](https://github.com/xLillium/astrhades/releases/download/v0.2.0/SHA256SUMS.txt)

The fourth fight used to be the finale of **Ashen Vow**. Now it’s your first chance to take a weapon mastery. Defeat Bront, teach your sword to fly back to your hand and take it through the gates of the Drowned Halls.

<p align="center">
  <picture>
    <source media="(prefers-reduced-motion: reduce)" srcset="docs/media/undertow.webp">
    <source media="(prefers-reduced-motion: no-preference)" type="image/webp" srcset="docs/media/descent.webp">
    <img width="100%" src="docs/media/descent.gif" alt="Dawnfire in the Cinderworks, Rose Talons in the Drowned Halls and Meridian in the Eclipse Gardens">
  </picture>
</p>

**Start here.** Extract the whole game ZIP into a fresh folder, open **Ashen Vow** and double-click **`Play.bat`**. Choose **Begin** for the sword or visit the **Armory** to try all three weapons. The game runs offline. GitHub’s *Source code* archives are for developers.

### Your next room is a choice

- **Twelve chambers across three realms.** Leave the Cinderworks for the flooded colonnades of the Drowned Halls and the crimson trees of the Eclipse Gardens. Each seed shuffles layouts, encounters and rewards.
- **Read the gates.** Compare rewards and preview a guaranteed card in each chamber’s first draw. Play it safe for healing or gold, hunt an armored elite for two rare choices, or brave a Crucible for **12% more damage** through the rest of the run.
- **Watch the floor.** Harpies alternate dives with fans of bolts. Reapers close the gap and sweep the ground around them. In a rift, shatter the two wards before they summon reinforcements.
- **Make a detour.** Break urns for gold and visit a well before each guardian. Nema and Ione offer six exclusive keepsakes between them, including a pair of spirit fish that fight at your side.

<p align="center">
  <a href="docs/media/fork.webp"><img width="49%" src="docs/media/fork.webp" alt="A healing room with Veil Cutter or an elite hunt with Wildfire"></a>
  <a href="docs/media/mastery.webp"><img width="49%" src="docs/media/mastery.webp" alt="Choose between Phantom Dance, Second Spring and Sunwheel"></a>
</p>

### Three weapons, 48 powers

| Equip | Learn | Try this mastery |
| :--- | :--- | :--- |
| **Dawnfire** | Return enemy bolts with your third swing. | **Sunwheel** sends a spinning blade out and back. Sidestep to change its return path. |
| **Rose Talons** | Stack three marks and detonate them with Sunlance. | **Silken Step** applies all three marks as you dash through a target. |
| **Meridian** | Strike from beyond 2.5 m for 35% more melee damage. | **Event Horizon** pulls foes into your finishing spin and clears nearby bolts. |

Pick one of three cards before the first fight and after every fight on the way to Avar. Combine blessings from six patrons to unlock **six bonds**. Try Storm and Sun for **Twin Stars**, which chains lightning through the crowd on every lance hit. The first redraw in each realm is free.

### Combat and presentation

- **Counterattacks.** Strike out of a dash for 18 extra damage. Time it through an incoming hit and that bonus rises to 50. The perfect dodge also cuts 1.42 seconds from Sunlance’s cooldown.
- **Wall slams.** Line up a pillar behind a lighter enemy and launch it with your finisher, dash strike or Sunlance. A solid impact adds 34 base damage, stuns survivors and gives you 5 invocation charge.
- **New sights and sounds.** Each realm has its own score and ambience. Watch the chains break when Bront falls. The map, Armory, blessing cards and victory and defeat screens feature new illustrations.

### What survives a run

Victory and defeat both bank **Cinders** from cleared rooms and optional feats. Spend them in the **Reliquary** to improve starting health, gold or charge. Start with **Sunfall** and unlock five more invocations as you reach deeper chambers. Replay the same seed to try the other gate, or start a fresh route.

<details>
<summary>Guardian spoilers · Three Ember rematches after your first win</summary>

| Chamber | Guardian | What changes on a rematch |
| ---: | :--- | :--- |
| 4 | Bront, the Chainkeeper | **Ember I** splits the ground in three after a charge. |
| 8 | Thessa, the Undertow | **Ember II** sends a second tide across the first. |
| 12 | Avar, the Sun Eater | **Ember III** adds a second rotating ray. |

Each tier keeps the earlier attacks, starts you with a weapon mastery in the opening draw and awards two extra Cinders per rematched guardian defeated. [Read the attack guide](docs/field-guide.md#ember-oaths).

</details>

### Play along with the video

Run `.\Play.bat --seed=37031` in PowerShell from the game folder. The [timestamped route](docs/field-guide.md#play-the-recorded-route) lists every gate and all 15 powers in the recorded run. Or take **Furnace Row** at the first fork and build around Wildfire.

**New controls** &nbsp;·&nbsp; **F** to interact, **1 / 2 / 3** to choose, **R** to invoke in combat or redraw a blessing, **M** for the map and **Tab** for your build. [All controls](README.md#controls)

### Saves and compatibility

- **Pause → Save & Leave** keeps a room checkpoint. **Continue** restarts an unfinished fight at its entrance. Starting over forfeits unbanked Cinders. Saves and backups live in `%LOCALAPPDATA%\AshenVow`.
- Windows 10 or 11 x64, DirectX 12, an AVX / F16C / FMA3 CPU and the [Visual C++ x64 runtime](https://aka.ms/vs/17/release/vc_redist.x64.exe). The executable is unsigned. The ZIP includes all 394 compiled shaders.
- After an earlier NVIDIA driver crash during startup, the game limits concurrent initialization work. The packaged build passed 12 fresh launches, full runs on Oathbound and Ember III, and six consecutive runs in one process with three victories and three defeats. Controller testing used simulated XInput.

[Field guide](docs/field-guide.md) · [Test results](docs/verification.md) · [Build guide](docs/building.md) · [Changes since v0.1.0](https://github.com/xLillium/astrhades/compare/v0.1.0...v0.2.0) · [Report a bug](https://github.com/xLillium/astrhades/issues/new)

## [v0.1.0 · The Last Seal](https://github.com/xLillium/astrhades/releases/tag/v0.1.0) · 12 December 2026

The first Windows build introduced a single temple arena, three waves of Hounds, Seers and Titans, and a two-phase fight against Avar. It included the three-hit sword combo, dash, Sunlance, an original score and a quick restart after victory or defeat.

[Original game ZIP](https://github.com/xLillium/astrhades/releases/download/v0.1.0/AshenVow-Windows-x64.zip) · [Original gameplay](https://github.com/xLillium/astrhades/releases/download/v0.1.0/AshenVow-gameplay.mp4) · [v0.1.0 source](https://github.com/xLillium/astrhades/tree/v0.1.0)
