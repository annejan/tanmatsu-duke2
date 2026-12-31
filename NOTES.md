# Notes

## Decisions

| What | Choice | Why |
|---|---|---|
| Rules of the game | RigelEngine `src/game_logic_classic` at 30afeff, unchanged | C, one `Context`, no hardware in it |
| All around it | Duke2Reconstructed (D2R) `SRC` at 980cee9, changed in a copy at configure time | the real menus, score bar, script runner, bonus screens, high scores, demo |
| Left out of D2R | assembly, DOS files, sound cards, joystick port, film player (Jim Kent's), copy protection, DOS text screens | replaced by `port/`, or of no use here |
| Not used | RigelEngine's C++ side; mike84/esp32-duke2 (read only, no code taken) | needs OpenGL; leaves out films, lasting saves and bonus screens |
| Picture | the EGA card's memory with one byte a pixel (`port/dk_ega.c`), 320x200 | the shell draws through EGA registers and hidden pages |
| Shape | 800x475 (default) or 640x480 (4:3), F5 | fills the panel; the original was 4:3 |
| Speed | a step takes `speed / 120` s: 15 a second at the normal speed 8 | RigelEngine's author measured 15 on real PCs |
| Smooth scrolling | none | first the original's movement |
| Music | IMF at 280 Hz through DOSBox's OPL2 in `float`, without `double` and `pow()` while it plays | from tanmatsu-titus, made cheaper: see "The sound chip" |
| Effects | the option of the game: Sound Blaster (VOC, with ADPCM), AdLib, PC speaker | on without an options file: Sound Blaster and music |
| First screens | kept: Apogee's notice, HYPE at the first run, logo, films, story, demo | it is the game's own start |

### How the two halves fit

Both came from the same disassembly, so they have the same names and the same
numbers for actors and sounds (compared, equal). Rigel's functions are renamed
with a prefix header (`port/rg_names.h`). D2R's global variables that Rigel has
in its `Context` are macros on that one `Context` (`port/dk_shell.h`).
`port/dk_logic.c` has Rigel's hooks, and all that goes from one half to the
other: messages, score bar, water, boss music.

`components/duke2/sources.cmake` holds each change to D2R. The build stops when
a line to change is not found.

### Saves

The files have the names and the content of the original (`NUKEM2.-S1` to `-S8`,
`-NM`, `-V1` to `-V4`, `-GT`). A file is first written whole to `DUKE2-xx.NEW`
with a sum at its end, then to its own name. At every moment one of the two is
whole; the next start finishes the job. When a write fails, the game says so,
and the old file stays. The files `-ST`, `-SB` and `-SZ` (start of the level,
backup, beacon) stay in memory: the original writes one at each level.

`/sd/dosbox/duke2` is only read. Saved games in it are not taken over.

### The sound chip

On the badge the mixer took up to 786 ms of each second of one core. The OPL2
emulator did a multiplication in `double` for each operator and sample, which
the P4 has no unit for, and up to 12 calls of `pow()` for each new note. Now the
inner loop is all `float`, the operator functions are inlined, and the values of
`pow()` come from tables made at the start.

The sound is the same bit for bit: the old and the new emulator gave the same
61 million samples for random register writes (percussion, vibrato and tremolo
included; with and without fused multiply-add), and the `play`, `tour` and
`demo` scripts gave the same sound files and pictures. How much it saves on the
badge is not measured yet.

### The volume at the start

The game starts at the launcher's volume until the player uses the volume keys;
then `settings.txt` has a line `volume`. 0.1.0 wrote `volume 100` without being
asked. A file without the line `version 2` is from 0.1.0: its 100 means "none",
any other number was set with the keys and stays. The next quit writes the file
anew, so this happens once.

The game's own mix: the peaks reach full scale, so it cannot be made louder
without distortion. The average over a second is -20.5 dBFS in level 1 and -15.9
dBFS in the recorded demo (median). At the launcher's volume 70 it comes out
about 27 dB below what 0.1.0 played at.

### Quick presses

- The gamepad's sampler takes each change from `badge_hid_look()` and puts it in
  a queue, so two presses while the game draws a page are two presses.
- The shell gave a press at least 80 ms, but the release after it one: a menu
  looks every 50 ms and took two quick taps for one. A release now lasts as long
  as a press. This was so for keys too. Test: "quick taps" in `run.sh`.

### The stall detector

The release of 0.1.0 had `CONFIG_FREERTOS_USE_TRACE_FACILITY` off, and
`tpk_crashlog_watch()` did nothing. It is on now, and the report goes to
`/sd/duke2/crash.txt`. The test builds always had it: no false alarm in 24
minutes of scripts on the badge. A real standstill was not tried.

## Licence position

- Duke2Reconstructed and RigelEngine's `game_logic_classic`: the headers say
  GPL, version 2 or later. The author made both from a disassembly of
  `NUKEM2.EXE`, and says so in the headers. D2R's headers name Apogee's
  copyright on the game (1993) and Scott Smitelli's Cosmore (MIT).
- The owners of the game have not published its source and have not given a
  licence for these reconstructions. A GPL header cannot give what its author
  does not have. This is a risk that no notice removes. The owner of this port
  decides whether it is published.
- `VIDEO2.C` of D2R has Jim Kent's FLIC code. It is not built;
  `port/dk_flic.c` is our own, written from the file format.
- AdLib emulator: LGPL-2.1-or-later. ESP-IDF: Apache-2.0. So the app as a whole
  is under GPL-3.0-or-later.
- No game data in the repository or the app.

## Memory

| Where | What | Bytes |
|---|---|---|
| PSRAM, static | `Context` 425,656, EGA memory 524,288, decoded effects 98,304, the rest | 1,075,056 |
| PSRAM, allocated | `NUKEM2.CMP` whole | 5,496,675 |
| | the game's own memory (`MEMORY.C`) | 390,000, at most 375,806 used |
| | a film while it plays | up to 240,848 |
| | three pictures of the port, two of the panel | about 1.9 MB |
| Internal, static | code in IRAM, data | about 122,000 |

Measured on the badge: at least 24.1 MB of PSRAM and 308 KB of internal memory
stay free, and 60 KB of the game task's stack.

## Measured on a PC

`tools/tests/run.sh`, with AddressSanitizer and UndefinedBehaviorSanitizer
(shifts of negative numbers and alignment not checked: GCC and the P4 define
them; a run of the demo with the alignment check found none). All without a
finding:

| What | Result |
|---|---|
| The recorded game of the original (`NUKEM2.MNI`, four levels) | plays to its end, three level ends included: one step or one random number that differs would lose it |
| Each of the 32 levels with random keys: 60 s with one seed, 150 s with three others | no crash |
| The four episodes by script, all bonus screens, the four endings, high scores | right by eye |
| Menus with keys alone, and with the gamepad's buttons alone | every entry reached; a name typed with both |
| Save, restore, options, key dialog, speed, help, pause, quit | right |
| Without the films | the game goes on |
| A save cut off at each byte (115 places) | the old or the new save, whole |
| A card that takes nothing | a message, the old save stays |
| `char` signed and unsigned | the same pictures and the same sound |
| Sound | effects about as loud as music; 14 samples clipped in 11 minutes |

"By eye" means pictures of a script's run. Nothing was compared with the
original program on DOS.

## Measured on the badge

Test build 2017f6b, 29 December 2026, the scripts `play`, `demo` and `tour`. All
three ended by themselves with "The engine ended (0)". No error in the logs.

| What | Result |
|---|---|
| `tour` | all 32 levels; Duke died in 2.6 and 3.4, and the level began again |
| `demo` | episode 5, levels 1 to 4, to the end |
| `play` | save, restore, options and pause; the pictures are right by eye |
| Pictures a second | 14 to 15 in the levels, which is the game's own speed; up to 44 in fades |
| A picture | 2.1 to 2.6 ms to convert, under 0.1 ms to hand over |
| Sound, before the emulator was made cheaper | median 490 to 510, at most 786 ms a second of one core; slowest block 23.8 ms; 44,100 samples a second without a dip |
| Idle | core 0: 86 to 97 %; core 1: at least 20 % |
| Memory free, least | 24.1 MB PSRAM, 308 KB internal |

The log of that build names the picture as 475x760. That line was written before
the shape was set; the pictures themselves were 800x475. Fixed since.

## Known differences from the original

- Letters N-U-K-E-M are counted by Rigel in `gmMerchCollected`; it is the
  number for bonus 4.
- The pause after Page Up and Page Down is gone in Rigel. The badge has no
  such keys.
- A key changes at most once in a step, and a tap counts for at least one
  step.
- No joystick calibration: the menu entry says that a gamepad works as it is.
- "Ordering Information" is the original text. Its addresses are from 1993.

## Not tested

- Play by a person: the feel at 15 steps a second, two keys at once, the power
  button, the volume keys.
- On the badge: a USB gamepad, the game without its films, a full card, and the
  release build.
- The files that ZOOM Platform sells. GOG's were used.
- A level finished by hand. The tests end levels with a test order; the
  recorded game ends three by itself.
- The bosses. The random keys reach their levels; nobody beat one.
- A beacon (restart in the middle of a level) with a death after it: the random
  keys may have done it, nobody looked.

## Test on the badge

`tools/autotest/play.txt` (99 s), `tour.txt` (800 s, test build) and `demo.txt`
(579 s): copy one to `/sd/duke2/script.txt`, start the app, and it ends in the
launcher by itself. Take `script.txt` away afterwards.

## Builds

| Date | Build | State |
|---|---|---|
| 29 December 2026 | 0.1.0, 2017f6b: test build 810,352 bytes (13 pages of AppFS), release build 643,072 bytes (10 pages) | the test build ran `play`, `demo` and `tour` on the badge |
| 29 December 2026 | 0.1.0, c412fc5: test build 810,960 bytes (13 pages), release build 643,696 bytes (10 pages); cheaper sound | 30 December 2026: the demo with the test build, sound 166 ms a second in the median and 225 at most (was 491 and 717), engine ended with 0; the release build ran the play script at 14.5 to 15 pictures a second and left cleanly |
| 31 December 2026 | 0.1.1, 66a23a4: test build 814,096 bytes (13 pages), release build 648,784 bytes (10 pages) | not yet on a badge |

## Lessons for the skill

- A key queue that gives each press a minimum time must give the release one
  too. Two quick taps otherwise leave a gap of 1 ms, and an old menu that polls
  every 50 ms sees one long press. Test it with press, release, press, release in
  one moment, and compare the result with slow taps. Source:
  `port/dk_shell.c`, `tools/tests/run.sh`. Badge: no. Belongs: input.md.

- DOSBox's `adlibemu.c`, also with `fltype` as `float`, has `/16.0` in
  `operator_output` and `0.00000001` in the release phase: both make GCC call
  the software `double` routines for each operator and sample. `16.0f` and
  `0.00000001f` give the same samples bit for bit. Look for `__muldf3` and
  `__extendsfdf2` in the disassembly of an inner loop. tanmatsu-titus has the
  same file. Source: `components/duke2/opl2/adlibemu.c`. Badge: load before 786
  ms/s, after not measured. Belongs: audio.md.
- `tpk_display_init()` logs the size of the picture with the aspect of that
  moment. Set the aspect before it, or the log names a size that never comes on
  the panel. Source: `port/dk_tanmatsu.c`. Badge: yes, the wrong line. Belongs:
  the port kit's display notes.
- ZOOM Platform's product pages are drawn by a script; `public/product/<name>`
  on the same site gives the same data as JSON, with `sales_allowed` and
  `price`. Source: `curl`, 29 December 2026. Badge: no. Belongs: release.md.

- Two reconstructions from one disassembly fit together: Rigel's C logic has no
  shell, D2R has the shell in 16-bit C. Macros on the one state structure, plus
  a rename header for the functions that both have, joined them without a
  change to either. Source: `components/duke2/port/dk_shell.h`, `rg_names.h`.
  Badge: no. Belongs: scaffold/patching.md.
- A game with a recorded demo carries its own test of the logic: played by the
  ported code, it stays in step to the last level or it does not. Look for one
  before writing a comparison. Source: `tools/autotest/demo.txt`. Badge: no.
  Belongs: diagnostics.md.
- A test order in a script ("finish this level") must wait for the next step of
  a level. Given at a fixed time it lands on a loading screen as soon as a
  bonus screen takes longer. Source: `port/dk_shell.c`, `test_wanted`. Badge:
  no. Belongs: diagnostics.md.
- To start a level by script from any state of the first screens, look for a key
  that goes on in every screen and does nothing in the level (here: Space). A
  count of presses then need not be right. Source: `tools/autotest/make.py`.
  Badge: no. Belongs: diagnostics.md.
- The scratchpad folder is shared by all agents of a session. Names such as
  `idf.log`, `a.txt` and `hb.sh` were used by three ports at once, and files
  were overwritten. Make a folder with the port's name there first. Source:
  this port, 29 December 2026. Badge: no. Belongs: delegation.md.
- `scancode & 0x7F` turns the badge's volume keys into letters: `E0 30` is B and
  `E0 2E` is C. A game that takes PC scancodes as they are needs a list of the
  E0 keys that may pass. Source: `port/dk_input.c`, `has_twin()`; found by
  reading. Badge: no. Belongs: input.md.
- GOG no longer sells Duke Nukem 1 and 2: the old product links go to the shop's
  front page with status 302, not 404. Follow a shop link before it goes into a
  README. Source: `curl`, 29 December 2026. Badge: no. Belongs: release.md.
