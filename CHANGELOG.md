# Changelog

## 0.1.1

- USB gamepad: when another USB device, such as a mouse, was unplugged, a
  gamepad that stayed plugged in did nothing any more. Fixed.
- F2 opens Save and F3 opens Load in the `Game Menu` between the levels. F3 also
  opens `Load Game` in the title menu. In a level both show where to save.
- The game writes to `/tyrian/saves/usb.txt` what it finds in the USB port.
  If a gamepad does not work, that file says what the badge saw.

## 0.1.0

The first release.

- Tyrian 2000 with the files of the GOG release, on OpenTyrian2000: five
  episodes, the full game, arcade mode and the demos.
- The game's own speed, about 35 pictures a second, on the 800x480 panel as
  4:3. Other sizes are in Setup, Graphics.
- Music by an emulated OPL2 chip, and the sound effects.
- The badge's keyboard, or a USB keyboard, gamepad or mouse.
- Saved games, high scores and settings on the SD card, in `/tyrian/saves`.
  Save between levels: `Options`, `Save` in the `Game Menu`.
- Not in this release: the network game.
