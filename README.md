# Duke Nukem II for Tanmatsu

The DOS platform game Duke Nukem II (Apogee Software, 1993) on the
[Tanmatsu](https://tanmatsu.cloud) badge (ESP32-P4, 800x480, no GPU). The
rules of the game come from
[RigelEngine](https://github.com/lethal-guitar/RigelEngine), and the menus,
the score bar, the story and the bonus screens from
[Duke2Reconstructed](https://github.com/lethal-guitar/Duke2Reconstructed).

**Status:** version 0.1.1. Scripts played version 0.1.0 on the badge: all 32
levels, the game's own demo, saving and loading. 0.1.1 changes the volume at the
start and quick presses in menus; scripts ran it on the badge on 31 December 2026.
Nobody has played it by hand yet.

You need the files of the full game. The app and this repository contain no
game data. ZOOM Platform sells
[Duke Nukem II](https://www.zoom-platform.com/product/duke-nukem-2). Steam and
GOG do not sell it any more; a copy that you bought at GOG works. This port was
tested with GOG's files, not with the ones from ZOOM Platform. The shareware
version does not work with this app.

## Game data

Make the folder `duke2` on the SD card and copy these files to it:

| File | What |
|---|---|
| `NUKEM2.CMP` | the game: needed |
| `NUKEM2.F1` to `NUKEM2.F5` | the films: without them the game goes on without films |

Do you have the game for DOSBox in the folder `dosbox/duke2`? The app finds it
there too, and only reads from it. When a file is missing, the app says so.

Saved games, high scores and options go to the folder `duke2`.

## Keys

| Key | Does |
|---|---|
| Arrows | walk, look up, crouch, climb, use a lift or a switch |
| Ctrl | jump |
| Alt | fire |
| Esc | leave the level; back in a menu |
| Enter | choose; "yes" when the game asks if you want to quit |
| F1 (red cross) | options: sound, music, keys, speed |
| F2 (orange triangle) | save |
| F3 (yellow square) | restore |
| F5 (blue cloud) | shape of the picture: full screen, or 4:3 |
| P, H, S, M | pause, help, sound on and off, music on and off |
| Volume keys | volume: the game keeps it. Until then it plays at the launcher's volume |
| Power button | leave the game |

A saved game starts at the beginning of its level, as in the original.

| USB gamepad | In the game | In a menu |
|---|---|---|
| Stick or D-pad | the arrows | the arrows |
| A | jump | Enter |
| B | fire | Esc |
| X | fire | Space |
| Y | options | Space |
| Start | pause | Enter |
| Back | Esc | Esc |
| Left shoulder | restore | |
| Right shoulder | save | |

A name with the gamepad: up and down change the letter, right goes to the next
one, left takes one away, A is Enter.

## Tested

On the badge, on 29 December 2026, version 0.1.0, with a test build and scripts that press the
keys:

- All 32 levels of the four episodes, each for a short time, with the bonus
  screens and the endings.
- The recorded game that comes with Duke Nukem II, four levels, to its end.
- A new game, saving, loading, the options and the pause.
- Levels run at 14 to 15 pictures a second, the speed of the original. 24 MB
  of memory stays free.
- The owner watched and listened: "looking and sounding good".

On a PC, with the same code: each level with random keys, all menus with the
keys alone and with a gamepad's buttons alone, a save cut off at each byte, and
a full card. Version 0.1.1: the same, and quick presses in a menu and the volume
at the start.

On the badge, on 31 December 2026, version 0.1.1, by scripts: the launcher's
volume at the start, quick presses in the options, and level 1 with saving,
loading and the options, at 15 pictures a second.

Not tested: 0.1.1 by hand, the bosses, a real USB gamepad on the badge, and the
game without its films on the badge.

## Build

```
git clone https://github.com/annejan/tanmatsu-duke2
cd tanmatsu-duke2
git submodule update --init
make badgelink                 # once: the upload tool
make build DEVICE=tanmatsu
make install DEVICE=tanmatsu   # over badgelink, with the launcher running
```

ESP-IDF v6.0.2. `RELEASE=1` builds without log and console. Both engines are
unchanged submodules; `components/duke2/sources.cmake` says what is built of
them and which lines the build changes in a copy.

`host/` builds the same code for a PC without a window: input comes from a
script, pictures and sound go to files. `tools/tests/run.sh <game folder>`
runs all tests there. `NOTES.md` has the decisions and the measurements.

## Licence

GPL-3.0-or-later as a whole. `LICENSE` lists the parts.

The engine comes from RigelEngine and Duke2Reconstructed, whose author worked it
out from the original program and put it under the GPL. The game's files are not
included: buy the game in the shop above.

Duke Nukem II is the property of its owners. This port is not made, endorsed or
supported by them, or by the author of the two engines.
