# Tyrian 2000 for Tanmatsu

[OpenTyrian2000](https://github.com/KScl/opentyrian2000), the free engine for
the vertical shoot-em-up Tyrian 2000 (Eclipse Productions, 1999), on the
[Tanmatsu](https://tanmatsu.cloud) badge (ESP32-P4, 800x480, no GPU).

**Status:** version 0.1.2. The game runs on the badge at its own speed, about 35
pictures a second, with music, effects and saved games. `NOTES.md` has what was
tested and measured.

You need the files of the game. The app and this repository contain no game
data.

## Game data

Copy the files of Tyrian 2000 into the folder `/tyrian` on the SD card. The
names may be in upper or lower case.

- **From GOG** (https://www.gog.com/game/tyrian_2000): install the game on a
  PC, or unpack the Windows installer with `innoextract setup_tyrian_2000*.exe`.
  Copy the files that are next to `TYRIAN1.LVL`. The folders `DOSBOX`,
  `TyrianFunDoc` and `Shipedit` and the `.exe` files are not needed: the game
  reads 78 files, 11 MB.
- **Tyrian 2.1 does not work.** The older freeware release has the same file
  names but other contents. The app tells you when it finds them.

So `/tyrian/tyrian1.lvl` must be on the card, not `/tyrian/tyrian2000/...`.
When a file is missing, the app says which one and goes back to the
launcher.

## Saving

You save between levels, not in a level:

1. In the `Game Menu` (the screen with your ship, before each level), choose
   `Options`, then `Save`. F2 does the same.
2. Choose a slot, type a name, press Enter, and Enter again for `OK`.

To go on later: `Load Game` in the title menu, or `Options`, `Load` in the
`Game Menu`. F3 does the same in both menus.

The menu that Esc opens in a level has no `Save`. The game also saves by itself
at the start of each level, in the slot `LAST LEVEL`. `1 Player Timed Battle`
has no `Game Menu` and no saved games.

Saved games, high scores and settings go into `/tyrian/saves`. To keep them,
copy that folder.

## Keys

| Key | Does |
|---|---|
| Arrows | move the ship, choose in a menu |
| Space | fire |
| Enter | choose in a menu; change the mode of the rear weapon |
| Ctrl | left sidekick |
| Alt (either one) | right sidekick |
| P | pause |
| F2 | save, in the `Game Menu` |
| F3 | load, in the `Game Menu` and the title menu |
| Esc | back; leave the level |
| Volume keys | volume; the game starts at the launcher's |
| Power button | save the settings and leave the game |

You can change the game's keys in its own Setup menu. In December the game first
asks if you want its Christmas mode.

| USB gamepad | Does |
|---|---|
| Stick or D-pad | move the ship, choose in a menu |
| A or right trigger | fire, choose |
| B or left trigger | change the mode of the rear weapon |
| X or left shoulder | left sidekick |
| Y or right shoulder | right sidekick |
| Start | menu |
| Back | pause |

A USB keyboard or a USB mouse on the USB-A port can be used too.

The gamepad must be a standard USB HID gamepad, such as a Stadia Controller or a
DualShock 4. Xbox controllers, and other controllers in XInput mode, are not:
the badge does not see them. If the controller has a switch or a button
combination for another mode (DirectInput, Android), try that. You can plug it in
before or after the start; the game looks at the port from a few seconds after
the start. Gamepads were tested on a PC with their USB reports, not yet with a
real one on the badge.

If a gamepad does nothing, play for a moment, leave the game and look in
`/tyrian/saves/usb.txt` on the SD card: it says what the badge saw in the port.

## Picture

Setup, Graphics, has four sizes: `Center` (320x200, small), `Integer`
(exactly two times as large), `Fit 8:5` (square pixels) and `Fit 4:3` (as on a
monitor of 1999, the default).

## Build

```
git clone https://github.com/annejan/tanmatsu-tyrian
cd tanmatsu-tyrian
git submodule update --init
make badgelink                 # once: the upload tool
make build DEVICE=tanmatsu
make install DEVICE=tanmatsu   # over badgelink, with the launcher running
```

ESP-IDF v6.0.2. `RELEASE=1` builds without log and console. The engine is an
unchanged submodule; `components/tyrian/sources.cmake` says what is built of
it and which lines the build changes in a copy. `components/tyrian/shim` and
`port` stand in for SDL 2: no SDL is built.

`host/` builds the same engine and port for a PC without a window: input comes
from a script, pictures and sound go to files. `host/test_pad.sh` tests
gamepads with raw USB reports through the badge's own USB code. `NOTES.md` has the decisions
and the measurements.

## Licence

GPL-3.0-or-later as a whole. `LICENSE` lists the parts.

Tyrian is a trademark of its owner. This port is not made, endorsed or
supported by the owners of the game or by the OpenTyrian2000 developers.
