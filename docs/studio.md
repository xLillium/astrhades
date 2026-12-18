# Ashen Vow Studio

Extract the [Windows game ZIP](https://github.com/xLillium/astrhades/releases/download/v0.5.0/AshenVow-Descent-Windows-x64.zip) and double-click **`Studio.bat`** beside `Play.bat`. The twelve characters on the opening screen are live models. Click one to inspect it. Return to the lineup with **F2**. The app uses the same Wicked Engine renderer and character assets as the game and leaves player saves alone.

![Studio cast overview](media/studio-overview.webp)

## Find the moment

Press **Ctrl+F** and type `Thessa Whirlpool`, `Talons back left` or `Bront Quake`. Use the arrows and Enter to choose. The library indexes 358 takes, including 82 source clips. **Motion** shows the cast animations and the hero's locomotion. **Actions** runs staged encounters with the combat simulation. **Skills** covers powers, variants and hazards. The hero's **Source** tab plays imported motions before procedural animation and equipment.

| To do this | Use |
|---|---|
| Change character, category or take | Page Up / Down, Tab, Up / Down |
| Change hero loadout | Shift + 1, 2 or 3 |
| Pause, reverse, hold or play forward | Space, J, K or L |
| Step one tick at 120 Hz | Left / Right |
| Jump to an event | Shift + Left / Right or click a timeline diamond |
| Set loop boundaries or clear them | I, P, Delete |
| Orbit, pan, zoom or reset | Drag, right drag, wheel, R |
| Switch arena, follow or isolate the lead | T, F, S |
| Toggle effects, skeleton or sound | V, G, M |
| Show the surface menu, hide panels or see shortcuts | F3, H, F1 |

![Bront's geometry, topology, paint and lighting at one instant](media/studio-surfaces.webp)

## Make a loop of Thessa’s whirlpool

[![Thessa’s whirlpool windup and the event timeline at frame 95](media/studio-whirlpool.webp)](media/studio-whirlpool.webp)

1. Search for `Thessa Whirlpool` and press **Enter**. Press **T** to see it in the arena.
2. Pause with **Space**. Use **Shift + Right** to find an event, then tap **Left** to see the frames leading into it.
3. Press **I** to mark the start. Step forward to the end of the move and press **P**. Use **V** to compare the motion with and without effects.
4. Press **E** to export that loop. **Delete** clears the loop boundaries.

## Share a review

**Ctrl+click** a point, type your note and press **Enter**. Turn on the rig with **G** first to mark a joint. **N** adds a note without picking a point. **F12** saves a still. **E** exports the selected loop as a silent GIF at the chosen playback speed.

Files go in `screenshots/Studio` beside the launchers. Drag an original PNG, GIF or matching text file into the main Studio view to reopen it. The images include the note, frame and camera. Keep the text file if you send a copy through an app that strips metadata. **Ctrl+C** copies the review as text and **Ctrl+V** restores it. **B** opens saved reviews. **C** compares the last saved still with the live scene using a draggable divider.

### Try two saved reviews

Save one of the original files below, then drag it from File Explorer into the main Studio view. The camera, timeline and note travel inside the file. If you see a preview in your browser, use **Save image as** to keep the original format.

<p align="center">
  <a href="https://raw.githubusercontent.com/xLillium/astrhades/v0.5.0/docs/media/studio-bront.png"><img src="media/studio-bront.png" width="54%" alt="Bront frozen at frame 74 of Quake with the rig visible and the arm selected"></a>
  <a href="https://raw.githubusercontent.com/xLillium/astrhades/v0.5.0/docs/media/studio-talons.gif"><img src="media/studio-talons.gif" width="44%" alt="A looping Studio export of the Rose Talons combo"></a>
</p>

- [Bront · original PNG](https://raw.githubusercontent.com/xLillium/astrhades/v0.5.0/docs/media/studio-bront.png) opens **Quake** on frame **74**. Turn the pose to inspect the collar as the arm rises.
- [Rose Talons · original GIF](https://raw.githubusercontent.com/xLillium/astrhades/v0.5.0/docs/media/studio-talons.gif) restores the combo with loop boundaries at frames **21** and **177**. Step through the spin or press **Space** to play it.

### Open a take directly

To open a specific moment from the game folder, run this in PowerShell.

```powershell
.\Studio.bat --actor=thessa --take=whirlpool --frame=95 --set=arena
```

[Back to the game](../README.md#play) · [Cast verification](cast-verification.md) · [Blender projects and export pipeline](../tools/atelier/README.md)
