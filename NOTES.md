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

- Tyrian 2000: the GOG installer, 3.01, unpacked with `innoextract` in
  `gamedata/gog`; the game's files with lower-case names in
  `gamedata/tyrian2000`. The files that the engine opens are 78, 11.2 MB:
  `gamedata/badge-slot/tyrian`.
- Without these files, the tests used the older ones:
  the freeware Tyrian 2.1 files, linked from OpenTyrian's README, in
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

## Measurements on the PC (OpenTyrian2000, Tyrian 2000 data, address and undefined-behaviour checks on)

| What | Result |
|---|---|
| Episodes 1 to 5, first level of each, by script | all start and play, no finding |
| Save in slot 1, quit, start again, load, play | right: name, episode 4 and money are back |
| Gamepad by script: menus, move left, right and up in a level, fire | right |
| Christmas mode: the question, Yes, a level | no finding |
| Quit from the title | ends with status 0 |
| One hour of game time, title and the 5 demos | no finding, 101949 pictures |

## Badge, first slot, 26 December 2026 (scripted, nobody at the badge)

| Run | Result |
|---|---|
| Debug, first build | Title in 23 s, then `Stack protection fault` in `JE_loadMap()`: 76 KB of local arrays, the stack had 64 KB. Now 192 KB. |
| Debug, 130 s | Title, menus, episode 4 level 1, death, quit by the power button's way: right, seen in dumped pictures |
| Release, 52 s | Save in slot 1, quit |
| Release, 48 s | Started again: the saved game is in the list, loads, and its level plays |

| Measured | Value |
|---|---|
| Pictures a second in the level | 33.1 to 37.0 in 5 s windows, most about 36.5 |
| Game's core idle in the level | 82% to 92% |
| Palette to RGB565 | 1.7 ms a frame |
| Sound | 130 to 252 ms a second; worst block 5.4 ms of the 11.6 ms it may take; 570 ms/s and 8.4 ms before the constants of `opl.c` were `float` too |
| Free internal RAM, least | 97 KB debug, 118 KB release |
| Free PSRAM, least | 24.1 MB debug, 24.7 MB release |
| Stack of the game, least left | 116 KB of 192 KB |
| Microphone | -45 dBFS in the level, -51 dBFS just after the crash (quiet) |

The rate is a little above 34.8: the engine cuts its 28.75 ms to whole
milliseconds (35.7), and `vTaskDelay()` can end up to 1 ms early. The music has
its own clock.

The screens for no card, a missing file and the files of 2.1 were drawn on a PC
from `main/main.c` with stand-ins for the BSP: right, and each waits for a key
and then starts the launcher; with all files the game starts.

Played by hand by the owner on 26 December 2026, with the installed release
build. They did not find Save (it is in `Options` of the `Game Menu` between
levels, not in the level's Esc menu; the README says so now) and did not report
on sound. Saving and loading were tested by script on the badge, the gamepad by
script on the PC; a real gamepad was not tested.

Installed: the release build, 751424 bytes, 12 pages, crc32 0x8911efd5. No
`script.txt`, no `args.txt`, no saves on the card. `log.txt`, `log.old.txt` and
`profile.bin` of the debug build are still in `/sd/tyrian`; they do nothing.

Not tested on the badge: the screens for missing data and for 2.1 data, the
Christmas question, the demos, a long run, the end of a level, episodes 1, 2, 3
and 5, a USB pad, the real power button. Audio underruns are not
counted.

The test engine for 2.1 data: `git clone
https://github.com/opentyrian/opentyrian`, then `git checkout 967c12e`.

## Lessons for the skill

- Two engines for one game family can read different data only: OpenTyrian plays
  Tyrian 2.1, OpenTyrian2000 plays Tyrian 2000. The first word of `tyrian.snd`
  (29 or 31 effects) tells the data apart. Source: `main/main.c`, is_old_tyrian.
  Badge: no. Belongs: choosing.md.
- While the owner's data is on its way, test the port with the sister engine and
  its freeware data: a CMake variable for the engine's folder is enough when
  the platform layer is outside the engine. Source:
  `components/tyrian/sources.cmake`, TY_ENGINE. Badge: no. Belongs:
  diagnostics.md, "Test on the host first".
- The DOSBox/Ken Silverman OPL emulator (`opl.c`) has one `#define fltype
  double`. With `float` the music's level differs by at most 0.11 dB in any
  0.1 s; sample by sample the two drift apart in phase, so compare levels, not
  samples. Source: Measurements above. Badge: no. Belongs: audio.md.
- `pgrep -f <text>` in a wait loop finds the loop's own shell and never ends.
  Wait on the build's log or on the background task. Source: this session.
  Badge: no. Belongs: unattended.md.
- The P4's stack guard stops a big frame at once: an old DOS engine can put a
  whole 320x200 screen on the stack (`JE_loadMap()`, 76 KB). Look for large
  local arrays before choosing the stack, or build with `-Wframe-larger-than`.
  A PC run does not show it. Source: badge crash record. Badge: yes. Belongs:
  symptoms/3-crash-at-load.md.
- `#define fltype float` was not enough: a comparison with a plain constant
  (`amp > 0.00000001`) stays `double`. `-fsingle-precision-constant` for that
  one file took the OPL mixer from 570 to 250 ms a second. Look for
  `__muldf3` and other `df` calls in the disassembly. Source:
  `components/tyrian/CMakeLists.txt`. Badge: yes. Belongs: audio.md.
