# Vulture (NetHack 3.4.3 with the Vulture's Eye interface) on the Pandory DX

SDL 1.2 + sdl12-compat (the shipped `libSDL-1.2.so.0`), built with the Linaro GCC 6.3.1 toolchain.

## Build (on the PC; needs `/opt/pandorydx`, bison, flex, qemu-user-static, git)

    sh ports/pandory/deps.sh --out /opt/pandorydx/ports/vulture/deps   # SDL_mixer 1.2, SDL_ttf 1.2, libtheora, ogg/vorbis/png (once)
    sh ports/pandory/build.sh  --deps /opt/pandorydx/ports/vulture/deps/arm --out /opt/pandorydx/ports/vulture/build
    sh ports/pandory/package.sh                                         # dist/vulture.zip + audit

The data tools (`makedefs`, `lev_comp`, `dgn_comp`, `dlb`) are built for ARM and run under qemu, so the level files match the game's struct sizes.

## Controls (cabinet)

The pad is on at start (`VULTURE_PAD=on|off|auto`; auto = on until a key that is no cabinet button is typed, then off for the run).
A USB mouse always works; with the pad off the keyboard plays as on the PC. The cabinet buttons drive a mouse pointer:

| Button | Does |
|---|---|
| Arrows (P2: PgUp/PgDn/Home/End) | move the pointer, faster the longer they are held |
| A (P2 K) | left click |
| B (P2 L) | right click |
| Select I (P2 9) | Escape |
| Start 1 (P2 2) held + D (P2 N) | quit ("Save and quit?") |
| C (P2 M) | switch pointer mode <-> hero mode (arrows step the hero while the map has the focus; `VULTURE_PAD_HERO=1` starts in it) |
| D (P2 N), E (P2 O), F (P2 P) | kick, quaff, zap (NetHack's Ctrl-D, q, z); only while the map waits for a command |
| Start held + A (P2 K), B (P2 L), C (P2 M) | pick up (`,`), search (`s`), apply (`a`) |
| Start alone | nothing |

Start held + D also quits when a USB keyboard is plugged in (the rest of the pad is off then). Diagonal assist: a single direction waits 32 ms for a second key, and a diagonal lasts 48 ms after one key is released.

## Tests (host, PC SDL; `sh ports/pandory/tests/build_host.sh --test` first)

* `tests/buttons_test.sh`: every cabinet button through the game's input path for both players; `MUTANT=1|2|3` must FAIL.
* `tests/pad_unit_test.c`: the pure pad logic (assist, chords); build with `cc -I../../../win/vulture`; mutants by editing a copy of the header must fail.
* `tests/hero_test.sh`: hero mode in the game (every direction moves the hero exactly that way on the isometric screen, repeat while held, dialogs keep the pointer); `MUTANT=4|5` must FAIL.
* `tests/commands_test.sh`: the six command buttons in the game, and that a dialog blocks them; `MUTANT=6|7` must FAIL.
* `tests/keyboard_test.sh`: with a keyboard, A and B stay the game's own keys; with the pad on they only make mouse buttons.

## Resolutions

640x480: native. 1280x720: GPU-scaled by sdl12-compat to 960x720 (aspect kept). CRT sizes (under 640x480): not supported.
