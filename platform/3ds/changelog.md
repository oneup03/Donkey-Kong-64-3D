# Changelog

## December 23, 2026

### New

- Frame skip. When a scene takes too long to draw, the game skips drawing some frames and keeps its own speed. It works on both the Old and the New 3DS, in the single-player adventure.
- Level cut-off on the Game page: scenery, characters and objects past the distance you pick aren't drawn, fading out first, for more speed in open areas and big rooms. It's at 1000 by default on an Old 3DS or 2DS, and Off on a New 3DS.
- The HUD on the touch screen is now a still picture, redrawn when a number or an icon changes. The icons no longer spin and the melons no longer sway there, which leaves more time for the game itself.
- A raised Draw distance costs less: objects too small to make out in the distance are no longer drawn. At 100% on a New 3DS, the heaviest scenes average 54 fps instead of 44.

### Fixed

- The game's logic falling out of step below 30 fps. It now keeps its own 30 steps a second, so leaps between vines keep their proper length and timed events no longer miss each other.
- The boss key never appearing after beating Dogadon in Angry Aztec when the game ran below 30 fps.
- Items dropped by enemies, such as melons, sometimes being invisible with Particles at Half or Quarter.
- The sound's reverb staying off after the console had been in sleep mode.
- Some objects flickering between two positions after they stopped moving, as they could on the N64.
- The touch screen not saying when a debug capture is being saved, and when it's done, on an Old 3DS.

## December 12, 2026

### New

- Now available on Universal Updater.
- 2D at 800 px on the 3D page: with the 3D slider down, the top screen shows the game at 800x240, twice the detail across. Raising the slider switches back to 3D. Screenshots taken in it are 800x480. Not on the original 2DS, whose screen can't.
- 3D depth goes up to 300%.
- The ROM is easier to set up. A .v64 or .n64 dump is converted to .z64 the first time. If `sdmc:/3ds/DK64/DK64.z64` is missing, the game looks for the ROM under any name in `3ds/DK64/`, the folders inside it, `3ds/` and the SD card's root, and moves it there. If it still can't start, the touch screen says why: no file, a zip to extract, another game or version, or a damaged copy.

### Fixed

- The game freezing for several seconds when it saves, such as on jumping into a barrel or collecting a Golden Banana, while the SD card was slow to write.
- A screen brightness set on the Game page staying on after quitting. The screens go back to the system's brightness at exit.
- Donkey Kong and Jetpac, the arcade games, running at half speed since the November 25 release.
- Hideout Helm's Banana Medals for Diddy and Chunky showing under each other's name on the pause screen, as they did on the N64. Saves from before are shown right too.
- The settings menu's 3D page not showing that it has more rows below.

## November 25, 2026

### New

- `audio_engine=2` in `settings.ini` plays the sound on the console's own DSP firmware (`sdmc:/3ds/dspfirm.cdc`, dumped with Luma3DS) in place of OpenDSP, with no reverb. If that file isn't there, OpenDSP plays it as before.
- Hold SELECT (Game page) has a Capture pair option, which saves two frames in a row, for reporting a glitch that only shows at 60 fps.

### Fixed

- The pause screen's top row of pixels showing noise.
- Water, lava and other fluid surfaces flickering at 60 fps while the camera moves.
- Distant scenery, such as the sky, could vanish for a frame at 60 fps when the camera faced straight along one of the world's axes.

## November 15, 2026

### Fixed

- The game crashing after Dogadon's fight in Angry Aztec, as the boss key was picked up with the HUD on the touch screen. The fix also covers his fight in Fungi Forest.

## November 12, 2026

### New

- The release also has the .3dsx on its own, `DK64.3dsx`, so the Homebrew Launcher version updates without the zip: put it in `sdmc:/3ds/DK64/` over the old one.
- The CIA keeps one name from build to build, `DK64Recompiled3D-3ds.cia`, so its download link and QR code no longer change.

## November 11, 2026

### New

- The touch-screen HUD takes less work to draw: only the part that changed is redrawn, its text and the leaves behind it are drawn by the GPU, and the in-between frames at 60 fps skip it.

## November 8, 2026

### New

- The HUD now defaults to the touch screen, on still leaves taken from the main menu, with the columns evenly spaced and the Left/Right touch buttons in from the edge. If you've already played, your settings keep the HUD where it was: switch it on the Game page.
- Infinite items on the Mods page: ammo, homing ammo, orange grenades, crystal coconuts, film and instrument energy stay full once you have them.
- Digital controls in the arcade games: in Donkey Kong and Jetpac the D-pad works as the joystick. The Circle Pad still works.
- Screenshots are numbered and never overwrite each other, and the "saved" message clears itself after 10 seconds.
- The HOME prompt now quits with X instead of A, so a stray A press can't close the game.

### Fixed

- Bonus barrel games in 3D: Kremling Kosh, Teetering Turtle Trouble, Krazy Kong Klamour and Peril Path Panic no longer pop too far out of the screen.
- Gyro aiming: looking up and down now turns the aim by the angle you tilt the console, in first person and the cannon, and the gyro adds to the stick instead of taking over when the stick is centered.
- King Kut Out's voice being cut off during his fight. (Should help with audio cutoff in other areas also)
- The white tops on Gloomy Galleon's gold stacks.
- The main menu's leaves stopping short of the left edge of the screen.
- The touch-screen HUD now hides during fades and zipper transitions and comes back once they've opened.
- DK's head covering the colored banana on the touch-screen HUD.

## November 3, 2026

### New

- Sound works out of the box, now with the game's reverb: no more dumping your DSP firmware.
- Four translations on the Mods page's new Language setting: French, German and Spanish (by Ballaam) and Brazilian Portuguese (by brigandier).
- HUD on the bottom screen if you want it, so the top screen is all game: every counter of the level stays up there with the current kong's icons, plus the health melons. It starts on the top screen; switch it on the Game page.
- Bonus barrel crosshairs in 3D: in Kremling Kosh, Searchlight Seek and the other shooting games the crosshair now sits at the depth of whatever it's over, like the first-person one. The new Crosshair setting allows you to put it at the HUD's depth instead.
- Remap any button, add up to two buttons on the touch screen, and set each screen's brightness. Tag Anywhere's "Mod buttons" setting is gone: to switch kongs with the D-pad, map D-pad left and right to D-Left and D-Right on the Controls page.
- Quitting from the HOME button keeps your save.
- The Luma3DS Rosalina menu now works while playing.
- A Performance monitor toggle on the Game page (frame rate and CPU load on the touch screen).

### Fixed

- The HUD sitting far behind the screen with the 3D on, in levels with a gradient sky (Fungi Forest, Gloomy Galleon, Creepy Castle, DK Isles and the main menu).
- The first-person crosshair jumping far away when aimed at the sky: it now keeps its last depth.
- Holes in models in one eye with the 3D on.
- Fairy camera photos at 60 fps on a New 3DS.

### Old 3DS / 2DS

- Faster: 15-25 fps, up from 15-20.
- Music keeps its tempo: no more slowing down with notes coming late.
- Faster loading with the CIA, which now holds the whole ROM in memory (extended memory mode - the console restarts when you quit).
- Smoother play: wireless and background services pause while the game runs; slight CPU allocation increase.
- A new Models setting draws the kongs with their lighter multiplayer models, on Low by default on an Old 3DS.
