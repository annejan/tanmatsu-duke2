# Duke Nukem II for Tanmatsu

The DOS platform game Duke Nukem II (Apogee Software, 1993) on the
[Tanmatsu](https://tanmatsu.cloud) badge (ESP32-P4, 800x480, no GPU). The
rules of the game come from
[RigelEngine](https://github.com/lethal-guitar/RigelEngine), and the menus,
the score bar, the story and the bonus screens from
[Duke2Reconstructed](https://github.com/lethal-guitar/Duke2Reconstructed).

**Status:** tested on a PC with scripts. Not yet run on a badge.

You need the files of the full game. The app and this repository contain no
game data. ZOOM Platform lists
[Duke Nukem II](https://www.zoom-platform.com/product/duke-nukem-2). GOG no
longer sells it; a copy that you bought there works. The shareware version
does not work with this app.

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
| Volume keys | volume |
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

RigelEngine's rules and Duke2Reconstructed were made from a disassembly of the
original program. The owners of the game have not published its source code and
have not given a licence for them.

Duke Nukem II is the property of its owners. This port is not made, endorsed or
supported by them, or by the author of the two engines.
