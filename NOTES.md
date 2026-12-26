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

With OpenTyrian2000 itself, 2.1 data and a sound file made longer to 31
entries: it starts, shows its logos and ends with the engine's own error at the
level data, as expected. All further play with this engine needs the real files.

## State on 26 December 2026

The app has never run on the badge: another worker held it, and it waited for a
restart by hand. All numbers above are from the PC.

Next, in this order:

1. Badge, test build: `build/test21/application.bin` (slug
   `com.annejan.tyrian`), the files of `gamedata/card-test21/test21` in
   `/sd/tyrian/test21` (6.6 MB, with `script.txt` and `args.txt`; 130 s, then it
   quits by itself). Look at frames a second (34.8 wanted in a level), the
   sound's ms/s, internal RAM, stack, the pictures, the way out.
2. PC: unpack the GOG installer into `gamedata/tyrian2000`, run
   `build-host/tyhost` (checks on) with `gamedata/s2.txt`, `idle.txt`, episode 5.
3. Badge: the release build with the real files; the screens for missing data and
   for 2.1 data; a long run. Then remove `/sd/tyrian/test21` and any
   `script.txt`.

The test engine: `git clone https://github.com/opentyrian/opentyrian`, then
`git checkout 967c12e`.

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
