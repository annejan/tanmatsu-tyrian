# Notes

## Decisions

| What | Choice | Why |
|---|---|---|
| Engine | OpenTyrian2000 (KScl) at aad5aca, 2026-02-22 | The only one of the two that plays Tyrian 2000, the version on GOG. |
| Not | OpenTyrian (upstream) | Plays Tyrian 2.1 only: it expects 29 sound effects, Tyrian 2000 has 31, and each engine ends on the other's `tyrian.snd`. It is the more active project (commits up to November 2026). |
| SDL | none: a stand-in for the part used (`components/tyrian/shim`, `port/ty_sdl.c`) | as in tanmatsu-fodder |
| Speed | the engine's own timer: 69.57 Hz, a frame each 2 ticks at Normal, so 34.8 frames a second | |
| Music | the engine's OPL emulator (`opl.c`), `double` made `float` | the P4 has no unit for `double` |
| Sound | the engine mixes at 11025 Hz x 4, mono; the port makes it stereo at 44100 Hz | |
| Memory | engine `.bss` and the game task's stack in PSRAM; mixer, OPL and palette in internal RAM | `linker.lf` |
| Tasks | game on core 0; sound, input, display on core 1 | |
| Saves | `/sd/tyrian/saves`, written to a new file and then renamed | a card pulled while saving keeps the old file |
| Christmas mode | the engine asks for it in December | the app sets the clock from the badge's RTC |

The build changes a copy of three files, with an error when a line is not
found (`sources.cmake`): `opl.c` (`float`), `opentyr.c` (no Display and Scaler
in the Graphics menu) and `tyrian2.c` (at most 4 data cubes, from OpenTyrian
2203768: the script of episode 3 names 5).

The jkirsons ESP32 port (2018, Tyrian 2.1): six buttons on GPIO, no gamepad;
its OPL tables and the screens moved to PSRAM by hand; `fltype` stayed
`double`. Nothing of it is used.

## Data

- Tyrian 2000: the owner's GOG installer had not arrived in `~/Downloads`
  when this was written. Nothing was tested with that data.
- OpenTyrian2000's README says that the Tyrian 2000 files are freeware too and
  links them. Not downloaded: the task allowed the 2.1 files only.
- Tests use the freeware Tyrian 2.1 files, linked from OpenTyrian's README, in
  `gamedata/tyrian21` (git-ignored). They need the older engine: OpenTyrian at
  967c12e, whose code is close to OpenTyrian2000's, with this port's
  unchanged `port/` and `shim/`:
  - PC: `cmake -S host -B <folder> -DTY_ENGINE=<checkout>`
  - badge: `make build BUILD=build/test21 SDKCONFIG=sdkconfig_test21
    TEST_ENGINE=<checkout>`; it reads `/sd/tyrian/test21`.

## Measurements on the PC (Tyrian 2.1 data, test engine)

| What | Result |
|---|---|
| Title, menus, shop, first level, by script | right, seen in pictures |
| 15 minutes of game time with nobody there (title and the 5 demos), address and undefined-behaviour checks on | no finding, 25870 pictures |
| Settings after a quit | written, read again at the next start |
| OPL `float` against `double`, 100 s of title, shop and level music with effects | level in each 0.1 s: median difference 0.00001 dB, largest 0.11 dB |

| Game controller by script: menus, start of a level, fire | right |
| One hour of game time, address checks on, `--constant` | no finding, 107036 pictures |
| Instructions, 100 s of title, shop and level 1 (callgrind) | 94 million a second of game; `adlib_getsample` and the operators 53%, background 26%, palette to RGB565 12% |
| Release build | 752112 bytes, 12 pages of AppFS |

