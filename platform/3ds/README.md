# Nintendo 3DS build

Donkey Kong 64 Recompiled for the Nintendo 3DS family, with stereoscopic
3D. A New 3DS or New 2DS XL is recommended; an Old 3DS or 2DS runs it, but
slowly (see Performance). The renderer and platform layer are
[rt64-3ds](https://github.com/oneup03/rt64-3ds) (`lib/rt64-3ds`).

## Installing

Download the latest build from the
[releases page](https://github.com/oneup03/Donkey-Kong-64-3D/releases/tag/rolling):

- **CIA** (`DK64Recompiled3D-3ds.cia`): install it with FBI or
  another CIA installer, or scan the QR code below with FBI
  (Remote Install > Scan QR Code; the code stays the same for each new
  build). It appears on the HOME Menu as "DK64:
  ReKongpiled". On an Old 3DS or 2DS, use the CIA (see Performance).
- **.3dsx** (`DK64Recompiled3D-3ds-<commit>.zip`): extract it to the root of
  the SD card and start `3ds/DK64/DK64.3dsx` from the Homebrew Launcher.
- **.3dsx alone** (`DK64.3dsx`): the same program without the zip. Put it in
  `sdmc:/3ds/DK64/` (over the zip's copy, to update) or in `sdmc:/3ds/`:
  either way the game keeps its ROM, settings and save in `sdmc:/3ds/DK64/`.
  Keep only one copy, or the Homebrew Launcher lists the game twice.

![QR code for FBI: the latest CIA](https://github.com/oneup03/Donkey-Kong-64-3D/releases/download/rolling/DK64Recompiled3D-3ds-QR.png)

Both need your own ROM: the US version of the N64 release of Donkey Kong 64
(32 MB), at `sdmc:/3ds/DK64/DK64.z64`. Extract it first if it came in a zip.
A .v64 or .n64 file works too: the game converts it to .z64 the first time.
If there is no `DK64.z64`, the game looks for the ROM under any name in
`sdmc:/3ds/DK64/`, the folders inside it, `sdmc:/3ds/` and the SD card's
root, and moves it into place. When the ROM is missing or isn't the right
one, the touch screen says why (another version, an archive, a damaged
copy) and lists what else is in the folder.

Sound needs nothing more: the game brings its own DSP firmware, OpenDSP
(BSD 2-Clause, Copyright (c) 2026 Cellenseres; its licence is
`OpenDSP-LICENSE.txt` in the release zip), which also plays the game's
reverb. Should it fail to start, the game falls back to the console's own
firmware at `sdmc:/3ds/dspfirm.cdc`, without reverb: dump that once with
Luma3DS (the Rosalina menu, L + D-pad down + SELECT, then Miscellaneous
options > Dump DSP firmware). To use that firmware in place of OpenDSP,
add `audio_engine=2` to `sdmc:/3ds/DK64/settings.ini` (`1`, the default,
plays on OpenDSP; `0` runs the original RSP audio on the CPU, which is
slower). It's read when the game starts.

On the SD card, once installed:

```
sdmc:/3ds/
  DK64/
    DK64.3dsx              the program (not needed with the CIA installed)
    DK64.z64               your ROM
    README.md              this file (from the release zip)
    OpenDSP-LICENSE.txt    OpenDSP's licence (from the release zip)
    settings.ini           the settings, written by the game
    saves/                 the save (DK64.bin) and its backup
    screenshots/           the screenshots (see Controls)
```

## Controls

| 3DS | N64 |
|---|---|
| A / B | A / B |
| L | Z |
| R | R |
| START | START |
| X, D-pad up | C-Up |
| Y, D-pad down | C-Down |
| ZL, D-pad left | C-Left |
| ZR, D-pad right | C-Right |
| Circle Pad | analog stick |
| C-Stick (New 3DS) | C buttons or the analog camera (Controls settings) |

The Controls page maps each button (A, B, X, Y, L, R, ZL, ZR and the
D-pad's directions) to any N64 button, adds up to two N64 buttons on the
touch screen, sets the C-Stick's up and down (up is off by default, so
first person stays on X alone), and resets it all with Reset controls. It
also has the aim, swim and camera inversions, the Camera type, Gyro aim and
the deadzones. In the arcade games, Donkey Kong and Jetpac, the D-pad
is the stick instead (digital, as the arcade's joystick was), and the
Circle Pad still works. An Old 3DS, which has no C-Stick, ZL or ZR, leaves their
rows out, and its Camera setting has no Analog choice.

The HUD is on the touch screen by default, leaving the top screen to the
scene; the Game page's HUD row puts it back on the top screen, as on the
N64. On the touch screen, while you play (not in the opening, the DK TV demos or the menus),
every counter of the level stays up instead of sliding away, with the
current kong's icons: colored bananas, coins and Golden Bananas, the ammo
while the kong has its gun, oranges, crystals and film while you have any,
the instrument's while the kong has it, any other counter once the game
has shown it, and the health melons. The counters fill the left two
thirds in two columns, the melons sit at the top right, and the touch
buttons under them. It is a still picture there, redrawn when a number or
an icon changes: the icons don't spin and the melons don't sway, which
leaves more time for the scene.
The minigame timer stays on the top screen.

The Game page's Performance monitor setting (off by default) shows the
frame rate and the cores' load on the touch screen; touch buttons stay
either way. Off also stops the threads that measure the cores' load, which
on an Old 3DS take every moment of core 1 the game leaves to the system.
The Game page also has the desktop's options (Story skip, Lightning, Draw
distance, the music and sound volumes) and sets each screen's brightness.

SELECT opens the settings on the bottom screen: 3D depth, controls,
camera, gyro aiming, the game options and the built-in mods. With Tag
Anywhere on, Left and Right buttons on the touch screen switch kongs while
you play, and the D-pad keeps its C buttons; to switch with the D-pad
instead, map D-pad left and right to D-Left and D-Right on the Controls
page.

Luma3DS's Rosalina menu (L + D-pad down + SELECT, or the combo you set)
opens while the game runs, whichever key you press first: the game first
leaves the system core enough time for it, and that SELECT opens neither
the settings nor a screenshot.

Holding SELECT for a second saves a screenshot to
`sdmc:/3ds/DK64/screenshots/`: both eyes when 3D is on, and the touch
screen, as BMPs. They are numbered on from the last one there, so a new
one never replaces an old one. Use it rather than Luma's Rosalina
screenshot, which has frozen the console with this game running. (The Game
page's Hold SELECT row can make the hold save a frame capture for
debugging instead.)

HOME (or POWER) doesn't leave for the HOME Menu while the game runs: it
pauses the game and asks first, X to quit and B to resume.

## Stereo 3D

The console's 3D slider turns the 3D on and sets how strong it is; with
the slider down the game draws one image. The settings' 3D page tunes it:

| Setting | What it does |
|---|---|
| 3D depth | The separation between the eyes at the top of the slider (default 50). Raise it for more depth, lower it if the image is hard to focus. |
| Convergence | How far into the scene the screen's plane sits (default 10.0): things nearer than it come out of the screen, things beyond it go in. |
| HUD depth | Where the HUD, menus and text sit (50 is on the screen's plane; higher brings them out of the screen, lower pushes them in). |
| Crosshair | Where the crosshair sits in first person (the scope, the guns) and in the bonus barrels' shooting games. Dynamic (the default): at the depth of whatever it is aimed at, keeping the last depth it had when aimed at the sky. HUD depth: with the HUD. |
| Auto convergence | On by default: when something comes close to the camera (a wall, a tree, a character in a close-up), the screen's plane moves nearer so it doesn't pop out too far. Convergence stays the farthest it goes. |
| Comfort target | How far out of the screen Auto convergence lets near things come (0 by default; higher for more pop-out, lower to keep everything behind the screen). |
| Ghost reduction: contrast, Ghost black floor | Ease ghosting (a faint double image of high-contrast edges on some screens) by softening contrast and lifting blacks. Off by default (100% and 0%). |

## Performance

**New 3DS / New 2DS XL:** holds 60 fps most of the time. The game itself
runs at 30, and by default an interpolated frame is drawn between each two
of its frames (the Game page's Frame rate: 60 interp.). The heaviest scenes
drop back toward 30. Set Frame rate to Game for the original 30 fps.

**Old 3DS / 2DS:** runs at 15-25 fps. Install the CIA rather than running
the .3dsx: the CIA asks an Old 3DS for 80 MB, enough to hold the 32 MB ROM
in memory. The .3dsx gets only the Homebrew Launcher's 64 MB, so it reads
the ROM from the SD card as it needs it, and loads take longer.

An Old 3DS starts at the game's own frame rate, as it can't afford the
frames in between. The Game page's Audio row starts at High priority there
too, as on a New 3DS: the music keeps its tempo by interrupting the game's
code for the audio thread whenever the sound is about to run short. Low
priority never interrupts it and runs a little faster, but on an Old 3DS
the music then slows and its notes come late. While the game runs, an Old
3DS's wireless is off and its background network services (StreetPass,
SpotPass, eShop, friends) are paused, and the game takes 85% of the core
it shares with the system rather than the usual 80%; the wireless and the
services come back when you quit.

To make it run on the 3DS, this build keeps a few things the desktop build
turns off or ignores. The game's own culling stays on, widened to the
wider screen, and far objects use their low-detail models, as on the N64.
The Game page's **Particles** row (Full, Half, Quarter) thins bursts of
sparkles, dust, splashes and explosions: each particle costs a draw, which
an Old 3DS can't afford by the hundred. Only their drawing is skipped; the
game still handles them as usual. The **Models** row's Low
draws the Kongs with the models the game uses in multiplayer, the
same animations with a third to a half less geometry, and puts far actors
on their low-detail models as the N64 did (the blue beaver's). An Old 3DS
starts with Particles at Quarter and Models at Low.

The Game page's **Draw distance** row (Vanilla, or 10% to 100%) draws objects
and characters farther away than the N64 did, up to 5000 units at 100%. An
object is left out where it would be less than 12 pixels across, but never
nearer than on the N64. Vanilla is the fastest, and the default on both
consoles.

The Game page's **Level cut-off** row (Off, or 500 to 4000) stops drawing
the level, characters and objects past that distance, fading them into the
background before it: the smaller the number, the less there is to draw and
the shorter the view. DK64's levels are small, so 1500 and up changes little.
From 1000 down the view is plainly short: the sky shows where a far wall was,
and big dark rooms such as the Llama Temple's go black at the back. It helps
most in open areas (DK Isles, Angry Aztec) and big rooms, and hardly at all in
Creepy Castle and Frantic Factory. Only the drawing is skipped. Cutscenes, boss
fights and multiplayer keep the whole view. An Old 3DS starts at 1000, a New
3DS at Off.

The game runs at its own 30 steps a second even when a frame takes longer
to draw than that allows: it skips drawing some of them. On the N64 the game
waited for each frame instead, and at a low frame rate some of its timing
drifted: leaps carried too far, and events could miss each other. This
applies to single-player adventure mode, not to the arcade games, multiplayer
or the intro story.

The HUD on the touch screen costs next to nothing while nothing on it
changes, so there is little to gain from the Game page's **HUD** row's Top
screen.

## Built-in mods

The 3DS has no mod loader, so a few community mods (all CC0) are built in,
each switched on and off on the settings' Mods page:

| Setting | Mod |
|---|---|
| Tag Anywhere | [DK64TagAnywhereRecomp](https://github.com/Killklli/DK64TagAnywhereRecomp): switch kongs anywhere (here with the touch screen's Left and Right buttons) |
| No coin door | [RecompNoCompanyCoins](https://github.com/theballaam96/RecompNoCompanyCoins): Helm's coin door opens without the Nintendo and Rareware coins |
| Auto bonuses | [RecompAutocompleteBonuses](https://github.com/theballaam96/RecompAutocompleteBonuses): a bonus barrel gives its reward at once |
| Easy beetle | [RecompEasierBeetle](https://github.com/theballaam96/RecompEasierBeetle): slower beetle races |
| Fixed beavers | [RecompFixedBeaverBother](https://github.com/theballaam96/RecompFixedBeaverBother): gold beavers, beavers that go down the hole |
| Slow shoe | [RecompSlowShoe](https://github.com/theballaam96/RecompSlowShoe): a slower toe sequence in the K. Rool fight |
| Slow DK phase | [RecompSlowDKPhase](https://github.com/theballaam96/RecompSlowDKPhase): a wider window in K. Rool's DK phase |
| Infinite items | This port's own: ammo, homing ammo, orange grenades, crystal coconuts, film and instrument energy stay full |

No coin door sets the door's flag in the save when a file starts, so the
door stays open after switching it off. Slow shoe and Slow DK phase apply
from the next time the fight's map loads.

Infinite items fills only what the player already has: an item is kept full
once its count has been above zero in that file (instrument energy per kong),
so it doesn't hand out homing ammo before a homing crate, for example. It
leaves alone multiplayer and the counters the game itself sets to infinite or
unavailable, as in the bonus barrels and the K. Rool fight.

The Mods page's **Language** row picks one of four translations (also CC0),
applied the next time the game starts:

| Language | Mod |
|---|---|
| Français | [RecompFrench](https://github.com/theballaam96/RecompFrench) by Ballaam |
| Deutsch | [RecompGerman](https://github.com/theballaam96/RecompGerman) by Ballaam |
| Español | [RecompSpanish](https://github.com/theballaam96/RecompSpanish) by Ballaam |
| Português (Brasil) | [RecompBrazilianPortuguese](https://github.com/brigandier/RecompBrazilianPortuguese) by brigandier, with the opening's subtitles |

They replace the game's text and add their letters to its fonts. The DK
Rap's lyrics stay in English.

## AI use

The 3DS port, including this build's code and documentation and the
rt64-3ds renderer it uses, was written with the help of AI tools (Claude),
under the developer's direction and with their testing on real consoles.

## Building

Needs devkitARM with libctru, citro3d and picasso; makerom and bannertool
for the CIA; clang with the MIPS target and ld.lld for the patches; a host
C++20 compiler, CMake and Ninja; the submodules
(`git submodule update --init --recursive`; the mods in `lib/mods` are
skipped by that and fetched by `make patches`); and the decompressed US ROM
`donkeykong64.decompressed.us.z64` at the repository root, as for the
desktop build.

```sh
make -C platform/3ds nmr-patch host-tools   # once: runtime patch series, recompiler
make -C platform/3ds codegen                # recompile the ROM and the patches
make -C platform/3ds cia                    # build-3ds/DK64Recompiled3DS.3dsx and .cia
```

`make -C platform/3ds` without a target builds only the .3dsx. The header of
`platform/3ds/Makefile` lists the other targets. The `build-3ds` job in
`.github/workflows/release.yml` runs the same steps in devkitPro's container.
