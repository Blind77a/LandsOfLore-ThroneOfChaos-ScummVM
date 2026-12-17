# Lands of Lore: The Throne of Chaos (1993) Widescreen (ScummVM fork)

An unofficial fork of [ScummVM](https://www.scummvm.org) that adds a 16:9 mode
with an always-visible automap to *Lands of Lore: The Throne of Chaos*
(1993, DOS CD / floppy, 256 color VGA versions).

This is **not** an official ScummVM release and is not endorsed by the ScummVM
team. Bugs found with this build should be reported here, not to ScummVM.

![Lands of Lore: The Throne of Chaos (1993) in 16:9 with the live automap sidebar](screenshots/widescreen.png)

*Screenshot of the game running in this fork. Game artwork © its respective owners.*

## Purpose

The original game is 4:3 and its automap is only reachable full-screen through
the inventory. This fork fills a 16:9 screen and keeps the map permanently
visible in the extra space. It also adds quality-of-life changes such as an
expandable inventory and a combat pause.

## Features

- **16:9 output.** The game still renders at its original 320x200; the output
  is 428x200, which is 16:9 with aspect ratio correction (the original's tall
  pixels).
- **Live automap sidebar.** Once the party owns the Magic Atlas, the game sits
  at the left and the extra space on the right shows the automap of the current
  level as you explore, with the level name and the party's position and
  facing. Before that the game is shown centered. The map is drawn like the
  Magic Atlas page, on a flat yellow parchment card, with its colored place
  markers, doors, niches and levers, a "Near:" line naming the closest
  landmark, and the atlas legend.
- **Expand button.** The magnifying glass in the corner of the map card grows
  the card over the whole sidebar, showing more of the level at the same
  scale; click it again for the normal view with the legend.
- **Side map option.** "Side map is On/Off" in the in-game Game Controls menu
  shows or hides the sidebar; with it off the game is shown centered in 4:3.
- **Expandable inventory.** A new arrow button left of the inventory bar opens
  three more rows of slots above the bar (and closes them again). In 4:3 the
  rows are as wide as the bar; with the sidebar visible they are three even
  rows of 13 that reach into it, so all 48 inventory slots are on screen at once. Items are picked up and
  put down there exactly as in the bar. The rows continue upwards from the
  bar, and the bar's arrows still scroll everything.
- **Combat pause.** A button below the expand button stops the game in fights
  whenever a party member is ready to attack or cast (see below).
- The full-screen automap from the inventory works as before.
- **WASD movement.** W/S move forward/back, A/D slide left/right, Q/E turn
  left/right, in addition to the original arrow keys, Home/PgUp and numpad.
  They can be rebound in ScummVM's keymap options.
- **Autosave in the game's Load menu.** ScummVM's periodic autosave (every
  5 minutes by default) is listed first under "Load a game". It is not
  offered in the Save or Delete lists, so it can't be overwritten there.
- Debug console (Ctrl+Alt+D) commands: `give_atlas`, `reveal_map`, `monsters`
  (list the level's monsters) and `lure` (make the hostile ones hunt the party).
- Set `lol_widescreen=false` in the game's ScummVM config section to get the
  original 4:3 layout back.

## Expandable inventory

The arrow button next to the inventory bar opens three more rows of slots above
the bar; the same button closes them again. Items are picked up and put down
there just like in the bar, and the bar's arrows still scroll everything.

| 4:3 (side map off, or before the Magic Atlas) | 16:9 (side map on) |
|:---:|:---:|
| ![Expanded inventory in 4:3](screenshots/inventory-4x3.png) | ![Expanded inventory in 16:9](screenshots/inventory-16x9.png) |
| 9 slots in the bar + 27 above it: 36 of the 48 slots at once | Three even rows of 13 reach into the sidebar: all 48 slots at once, map still visible |

*Screenshots of the game running in this fork. Game artwork © its respective owners.*

## Combat pause

The small button with two bars, under the inventory expand button, turns on
a combat pause. While it is on, the game world (monsters, missiles, attack
cooldowns) stops when a fight starts and again whenever a party member
becomes ready to attack or cast. Pick attacks and spells for anyone who is
ready; each happens at once. Time runs again when everyone has acted, when
you press Space or Enter, or when the party moves; turning in place keeps the
pause. The bars are dark when off, blue when on and gold while the game is
held. A fight is a monster within 3 squares that is chasing or attacking the
party. The setting is saved.

## Download

Windows (64-bit) builds are on the
[Releases page](https://github.com/Blind77a/LandsOfLore-ThroneOfChaos-ScummVM/releases). No game files are included.

1. Unzip the release into a folder you can write to, for example Documents.
   It does not have to go into the game's folder.
2. GOG version: install [7-Zip](https://www.7-zip.org), then run
   `setup-gog.bat`, or just start `play.bat`: it runs the setup the first time.
   It finds your GOG install (or asks for its folder) and copies the game files
   from GOG's disc image (`GAME.DAT`) into a `gamedata` folder next to
   `play.bat`. Other versions: copy the game's files into `gamedata` yourself.
3. Start `play.bat`, or `playlastsave.bat` to continue from your most recent
   save (the autosave included).

If something goes wrong, `setup-gog.bat` and `play.bat` say what happened and
wait for a key press. ScummVM's log is `play\scummvm.log`.

## Game data

**No game files are included in this repository, and none may be added.**
You need your own copy of the game. For the GOG release (which ships the CD as
a disc image) run:

    powershell -ExecutionPolicy Bypass -File lol-widescreen/setup-gog.ps1

This extracts the files into `lol-widescreen/gamedata` (git-ignored). The
sidebar background is read from the game's own `PLAYFLD.CPS` at runtime, and
the Atlas style uses the atlas' own `PARCH.CPS`, `AUTOBUT.SHP`, `FONT6PN.FNT`
and `LEVELn.XXX` legend files.

## Building (Windows)

Requirements: Visual Studio 2022 or its Build Tools (C++ workload), CMake,
Ninja, Git Bash, Python 3. From Git Bash:

    lol-widescreen/build.sh

To make a release zip (static runtime, licenses and a source link included)
run `lol-widescreen/package-release.sh <version>`.
SDL2 and zlib (for compressed save files) are downloaded on the first build.
The result is
`build-lol/svm/out/scummvm.exe`. Start the game with `lol-widescreen/play.bat`.
It registers the game as the target `lol` in `lol-widescreen/play/scummvm.ini`
on first start, so in-game options (text, difficulty and so on) are kept
between sessions.

Other platforms can use ScummVM's normal `./configure && make`; the changes are
plain engine/backend code.

## Changes compared to ScummVM

- `engines/kyra/engine/sidebar_lol.cpp` (new): sidebar automap rendering.
- `engines/kyra/graphics/screen.*`: sidebar buffer, horizontal output offset,
  text and bitmap helpers.
- `engines/kyra/engine/kyra_v1.cpp`, `kyra_v1.h`: mouse mapping for the wider
  output; clicks outside the game area are ignored.
- `engines/kyra/engine/lol.*`, `gui/gui_lol.cpp`, `gui/debugger.*`: hooks,
  debug commands, and a fix for a button-release assertion.
- `engines/kyra/engine/lol.cpp`, `kyra_rpg.*`: Q/W/E/A/S/D movement keys.
- `engines/kyra/engine/invpanel_lol.cpp` (new): expandable inventory, drawn
  as an overlay so the game's own screen is not changed.
- `engines/kyra/engine/combatpause_lol.cpp` (new): combat pause; it holds the
  game timers while party members choose their actions.
- `engines/kyra/gui/gui_lol.cpp`, `resource/staticres_lol.cpp`: "Side map"
  entry in Game Controls.
- `engines/kyra/gui/gui_lol.*`: autosave entry in the Load menu.
- `backends/graphics/windowed.h`, `opengl/opengl-graphics.cpp`: aspect ratio
  correction for 200-line modes wider than 320 pixels.
- `lol-widescreen/`: build, setup and test scripts.

See the git history of the `lol-widescreen` branch for details.

## AI disclosure

The code, scripts and documentation in this fork were generated with an AI
assistant (Claude, by Anthropic), directed, tested and published by Blind77a.
Per ScummVM's [AI guidelines](../AI-GUIDELINES.md), this must also be disclosed
in any pull request to the ScummVM project; none is planned.

## License

ScummVM, and therefore this fork, is licensed under the GNU General Public
License version 3 or (at your option) any later version; see
[COPYING](../COPYING) and the bundled licenses in [LICENSES](../LICENSES).
All modifications here are released under the same license. ScummVM is
copyright of the ScummVM Team; see [AUTHORS](../AUTHORS) and
[COPYRIGHT](../COPYRIGHT).

*Lands of Lore* and *Westwood Studios* are trademarks of their respective
owners. This project is not affiliated with or endorsed by them.
