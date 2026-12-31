# Changelog

## 0.1.1

- The game starts at the volume that you set in the launcher, for the speaker or
  for headphones. When you change the volume in the game, the game keeps yours.
  Version 0.1.0 always started at the loudest and stored that; this version
  takes a stored 100 for "not set", once. Any other stored volume stays.
- Quick presses in a menu are no longer lost: two fast taps of a key or of a
  gamepad's button moved the cursor only once.
- When the game stands still for 30 seconds, the badge goes back to the
  launcher. The released 0.1.0 stayed as it was.
- After a crash or a standstill there is a report in `duke2/crash.txt` on the SD
  card.
- tanmatsu-port-kit 0.4.0.

Tested on the badge by scripts, not by hand. A real gamepad was not tried.

## 0.1.0

The first version.

- The whole game: four episodes, 32 levels, bonus screens, story, films, the
  recorded demo and high scores.
- The game's own menus, with the badge's keys, a USB keyboard or a USB gamepad.
- Eight saved games. A save that is cut off leaves the old one whole.
- AdLib music, and effects for Sound Blaster, AdLib or PC speaker.
- The picture fills the panel (800x475), or has the shape of a monitor (640x480).
