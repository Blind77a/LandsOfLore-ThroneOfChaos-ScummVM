# Lands of Lore: The Throne of Chaos (1993) Widescreen — an unofficial ScummVM fork

![Lands of Lore: The Throne of Chaos (1993) in 16:9 with the live automap sidebar](lol-widescreen/screenshots/widescreen.png)

*Screenshot of the game running in this fork. Game artwork © its respective owners.*

## Download

Windows (64-bit) builds are on the
[Releases page](https://github.com/Blind77a/LandsOfLore-ThroneOfChaos-ScummVM/releases). Unzip, put your
own game files in the `gamedata` folder (for the GOG version run
`setup-gog.ps1`, which extracts them from GOG's disc image) and start
`play.bat`. No game files are included.

## Purpose

*Lands of Lore: The Throne of Chaos* (Westwood, 1993) was drawn for 4:3 screens,
and its automap can only be viewed full-screen from the inventory. This fork
makes the game fill a 16:9 display and uses the extra space for a map that is
always visible, so you never have to leave the game view to check where you are.
It also adds quality-of-life changes such as an expandable inventory and a
combat pause.

## Features

- **16:9 output** with the original pixel art untouched: the game still renders
  at 320x200; the output is 428x200, which is exactly 16:9 with aspect ratio
  correction.
- **Live automap sidebar** once the party owns the Magic Atlas: the map drawn
  the way the Magic Atlas draws it, on a flat yellow parchment card, with the
  colored place markers, doors, niches and levers, the party's position and
  facing, a "Near:" line naming the closest landmark (or the shop behind the
  door you stand at), and the atlas legend for the level. It follows the party
  on large levels.
- **Expand button:** the magnifying glass in the map card's corner grows the
  card over the whole sidebar, showing more of the level at the same scale;
  click it again to get the legend back.
- **Level name** shown at the top of the sidebar, in the game's own font.
- **Stable map colors:** the map only uses palette entries of the game's
  interface, so dialogue and shop scenes no longer recolor it.
- **Matching look:** the sidebar background is built at runtime from the game's
  own stone interface art, so it blends with the original screen.
- **Centered 4:3 view** until the map becomes available in the story.
- **Expandable inventory:** a new button next to the inventory bar opens
  three more rows of slots above it; in 16:9 they reach into the sidebar and
  show all 48 slots at once.
- **Combat pause:** a button below it stops the game in fights whenever a party
  member is ready to act, so you can pick attacks and spells at your own pace.
- **Side map option** in the in-game Game Controls menu to show or hide the
  map sidebar.
- **WASD movement:** W/S move forward/back, A/D slide left/right, Q/E turn
  left/right (the arrow keys, Home/PgUp and the numpad still work; all are
  rebindable in ScummVM's keymap options).
- **Autosave in the game's Load menu:** ScummVM's periodic autosave is listed
  first under "Load a game" (it stays out of the Save and Delete lists).
- Fix for a crash (assertion) on an unpaired mouse button release.
- Debug console commands `give_atlas`, `reveal_map`, `monsters` and `lure`.

## Expandable inventory

The arrow button next to the inventory bar opens three more rows of slots above
the bar; the same button closes them again. Items are picked up and put down
there just like in the bar, and the bar's arrows still scroll everything.

| 4:3 (side map off, or before the Magic Atlas) | 16:9 (side map on) |
|:---:|:---:|
| ![Expanded inventory in 4:3](lol-widescreen/screenshots/inventory-4x3.png) | ![Expanded inventory in 16:9](lol-widescreen/screenshots/inventory-16x9.png) |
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

Build instructions, game data setup, the list of changed files and license
details are in [lol-widescreen/README.md](lol-widescreen/README.md).

## AI disclosure

The code, scripts and documentation in this fork were generated with an AI
assistant (Claude, by Anthropic), directed, tested and published by Blind77a.

## Not an official ScummVM release

This fork is not made, endorsed or supported by the ScummVM team; please do not
report its bugs to them. It is distributed under the same GPL v3 (or later)
license as ScummVM. No game data is included — you need your own copy of the
game. *Lands of Lore* and *Westwood Studios* are trademarks of their respective
owners; this project is not affiliated with them.

The original ScummVM README follows.

---

# [ScummVM README](https://www.scummvm.org/) · [![Translation status](https://translations.scummvm.org/widgets/scummvm/-/scummvm/svg-badge.svg)](https://translations.scummvm.org/engage/scummvm/?utm_source=widget) [![PRs Welcome](https://img.shields.io/badge/PRs-welcome-brightgreen.svg)](CONTRIBUTING.md#pull-requests)

## About ScummVM

ScummVM allows you to play classic graphic point-and-click adventure games, text adventure games, and RPGs, as long as you already have the game data files. ScummVM replaces the executable files shipped with the games, which means you can now play your favorite games on all your favorite devices.

So how did ScummVM get its name? Many of the famous LucasArts adventure games, such as Maniac Mansion and the Monkey Island series, were created using a utility called SCUMM (Script Creation Utility for Maniac Mansion). The ‘VM’ in ScummVM stands for Virtual Machine.

While ScummVM was originally designed to run LucasArts’ SCUMM games, over time support has been added for many other games: see the full list [on our wiki](https://wiki.scummvm.org/index.php?title=Category:Supported_Games). Noteworthy titles include Broken Sword, Myst and Blade Runner, although there are countless other hidden gems to explore.

For more information, compatibility lists, details on donating, the
latest release, progress reports and more, please visit the ScummVM [home
page](https://www.scummvm.org/).

## Quickstart

For the impatient among you, here is how to get ScummVM running in five simple steps.

1. Download ScummVM from [our website](https://www.scummvm.org/downloads/) and install it.

2. Create a directory on your hard drive and copy the game datafiles from the original media to this directory. Repeat this for every game you want to play.

3. Start ScummVM, choose 'Add game', select the directory containing the game datafiles (do not try to select the datafiles themselves!) and press Choose.

4. The Game Options dialog opens to allow configuration of various settings for the game. These can be reconfigured at any time, but for now everything should be OK at the default settings.

5. Select the game you want to play in the list, and press Start. To play a game next time, skip to step 5, unless you want to add more games.

>
> Hint:
>
> To add multiple games in one go, click the small arrow on the 'Add game' button and choose 'Mass Add'. You are again asked to select a directory, only this time ScummVM will search through all subdirectories for supported games.



## Reporting a bug

To report a bug, go to the ScummVM [Issue Tracker](https://bugs.scummvm.org/) and log in with your GitHub account.

Please make sure the bug is reproducible, and still occurs in the latest git/[Daily build](https://buildbot.scummvm.org/#/dailybuilds) version. Also check the [compatibility list](https://www.scummvm.org/compatibility/) for that game, to ensure the issue is not already known. Please do not report bugs for games that are not listed as completable on the [Supported Games](https://wiki.scummvm.org/index.php?title=Category:Supported_Games) wiki page, or on the compatibility list. We already know those games have bugs!

Please include the following information in the bug report:

- ScummVM version (test the latest git/[Daily build](https://buildbot.scummvm.org/#/dailybuilds))
- Bug details, including instructions for how to reproduce the bug. If possible, include log files, screenshots, and any other relevant information.
- Game language
- Game version (for example, talkie or floppy)
- Platform and Compiler (for example, Win32, Linux or FreeBSD)
- An attached saved game, if possible.
- If this bug only occurred recently, include the last version without the bug, and the first version with the bug. That way we can fix it quicker by looking at the changes made.

Finally, please report each issue separately; do not file multiple issues on the same ticket. It is difficult to track the status of each individual bug when they aren't on their own tickets.

## Documentation

### User documentation

For everything you need to know about how to use ScummVM, see our [user documentation](https://docs.scummvm.org/).

### The ScummVM Wiki

[The wiki](https://wiki.scummvm.org/) is the place to go for information about every game supported by ScummVM. If you're a developer, there's also some very handy information in the Developer section.

### Changelog

Our extensive change log is available [here](NEWS.md).

## SAST Tools

[PVS-Studio](https://pvs-studio.com/en/pvs-studio/?utm_source=github&utm_medium=organic&utm_campaign=open_source) - static analyzer for C, C++, C#, and Java code.

## Credits

A massive thank you to the entire team for making the ScummVM project possible. See the credits [here](AUTHORS)!

-----

> Good Luck and Happy Adventuring\!
> The ScummVM team.
> <https://www.scummvm.org/>
