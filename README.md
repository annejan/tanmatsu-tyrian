# Tyrian 2000 for Tanmatsu

[OpenTyrian2000](https://github.com/KScl/opentyrian2000), the free engine for
the vertical shoot-em-up Tyrian 2000 (Eclipse Productions, 1999), on the
[Tanmatsu](https://tanmatsu.cloud) badge (ESP32-P4, 800x480, no GPU).

**Status:** in development. Runs on the badge at full speed in scripted runs;
not yet played by hand.

You need the files of the game. The app and this repository contain no game
data.

## Game data

Copy the files of Tyrian 2000 into the folder `/tyrian` on the SD card. The
names may be in upper or lower case.

- **From GOG:** install the game on a PC, or unpack the installer with
  `innoextract setup_tyrian_2000*.exe`. Copy all files from the folder that
  has `tyrian1.lvl` in it.
- **Tyrian 2.1 does not work.** The older freeware release has the same file
  names but other contents. The app tells you when it finds them.

When a file is missing, the app says which one and goes back to the
launcher.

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
| Esc | back; leave the level |
| Volume keys | volume |
| Power button | save the settings and leave the game |

You can change the game's keys in its own Setup menu.

| USB gamepad | Does |
|---|---|
| Stick or D-pad | move the ship, choose in a menu |
| A or right trigger | fire, choose |
| B or left trigger | change the mode of the rear weapon |
| X or left shoulder | left sidekick |
| Y or right shoulder | right sidekick |
| Start | menu |
| Back | pause |

A USB keyboard and a USB mouse on the USB-A port work too.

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
from a script, pictures and sound go to files. `NOTES.md` has the decisions
and the measurements.

## Licence

GPL-3.0-or-later as a whole. `LICENSE` lists the parts.

Tyrian is a trademark of its owner. This port is not made, endorsed or
supported by the owners of the game or by the OpenTyrian2000 developers.
