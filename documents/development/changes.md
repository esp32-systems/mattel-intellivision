# Changes

Newest first.

## 1st January 2027 : version 1.6

- **Ctrl-F11 opens the menu**, and closes it. It was Print Screen, which Windows and Linux use for a picture of the screen. Print Screen is now an ordinary key.
- **The Windows and Linux downloads have `control.py`**, which works the emulator from a script or the command line. It needs Python 3. `control.md` has its commands.
- `install.md` explains the launcher, which keeps several emulators on the board.

## 1st January 2027 : version 1.5

- **On the SD card, everything but the ROMs is in `/software/mattel-intellivision`**, which was `/mattel-intellivision`. Move yours, or it won't find them. That is the games, the disks, and the settings. The ROMs stay in `/systems/roms/mattel-intellivision`.
- **The function keys are the computer's own again** : of those that controlled the emulator only Ctrl-F12 (turbo) is left, and the rest is in the menu (Print Screen).
- **On the PC, a file is started by its name by itself**, as the last thing on the line. `-start` is for one on the storage. `usage.md` has them.
- The parts that the emulators have in common are in one place, https://github.com/esp32-systems/components, as `source/shared`. Nothing is different to use. A `git clone` needs `--recurse-submodules`, or the first `make` fetches it.

## 29th December 2026 : version 1.4

- **On the SD card, the ROMs go in `/systems/roms/mattel-intellivision`**, which were in `/roms`. **Everything else is in `/mattel-intellivision`**, which was `/intv`. Move yours, or it won't find them.
- **Spirit v1.0 runs**, a demo. It is a `.bin` whose layout wasn't known.
- **A quick tap of Scroll Lock always stops it for the debugger**, and quick taps of the debugger's own keys work too. One that was let go before the debugger looked was missed.
- **The menu's lists start in `/mattel-intellivision`**, if it is there and nothing has been chosen yet, and not at the top of the card. Cartridges are looked for there, not in `/carts`.
- **The lists of files show everything.** What can't be used here is grey, after the rest.

## 28th December 2026 : version 1.3

- **Shift-Pause goes to the launcher's menu**, and so does Ctrl-Alt-AltGr with Shift, on a board that has the launcher.
- **`control.py` is the same in every one of these emulators.** What is only for this one is in `machine.py`, beside it. All the commands are in `documents/control.md`. Some have changed : `hold` is `joy`, as `joy up:10`, `run` takes its frames in decimal. It can `try` a file from the PC, and `shot` takes PNG or PPM.
- **The debugger's keys are the same in every one of these emulators.** Up and Down move its memory, and Escape runs it. They are all in `documents/usage.md`.
- **The debugger's cycles are those since the frame began**, in decimal.

## 26th December 2026 : version 1.2

- **Thunder Castle plays.** It showed its title in one frame of three, and then nothing. The STIC's registers can be used for 2,900 cycles of each frame, and ours stopped at 2,000.
- **Every CP1610 instruction** is compared with MAME's (`source/tests/traces/cputest.sh`).
- **The pictures and sound** of 197 cartridges are compared with MAME's.

## 26th December 2026 : version 1.1

- **The board's green LED flashes while something loads.**
- **The menu doesn't flash** as the selection moves : only the rows that changed are drawn.
- **In a list of files, a letter goes to the first name that starts with it**, and again to the next.
- **The debugger's disassembly is in lower case**, but for its hex numbers.

## 25th December 2026 : version 1.0

- **Version 1.0 is released.**

## 25th December 2026

- It follows the reference design : the layout, the shared parts, the menu, settings and documents.
- **The ROMs aren't built in.** They are files in `/roms/intv` on the SD card (`roms.md`).
- **Print Screen, or F12, is the menu**, and no longer F7. It has the ECS, the Intellivoice, the title screen and the speed, as well as the cartridge. Escape doesn't close the emulator.
- **Scroll Lock is a debugger**, which is new.
- The display is 1280 x 720, and the picture 880 x 672 with all of each colour's 24 bits. It was 640 x 480, with 12.
- Frames that won't be seen aren't drawn.
- Options : `-speed 0` for `-fast`, `-novoice` for `-voice none`. `-grom` and `-voice <file>` have gone.
- The settings are in `intv.cfg`, not `intv.load`.
- `control.py` has `play`, `cart`, `hold`, `run`, `key`, `menu`, `bench`, `cores` and `roms`. `shot` saves a PNG.

## 20th December 2026

- The first version.
