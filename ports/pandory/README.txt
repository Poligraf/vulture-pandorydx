VULTURE FOR NETHACK - Community Edition 2.4 (Pandory DX)
=========================================================
NetHack 3.4.3 with the Vulture's Eye isometric graphics. Upstream: Vulture (Clive Crous / DarkArts Studios, NetHack General Public License).
Nothing extra to add: the game, its pictures and its music are all in this folder.

START
  Start "vulture" from the front end. The studio movie plays first (any button skips it); an empty file named
  "nointro" in this folder turns it off. The hero is called "Wanderer": put another name in a file "playername" here.

BEST WAY TO PLAY
  USB keyboard and USB mouse: plug them in before starting, the game behaves exactly like the PC version.

CABINET (joystick and buttons are the mouse; this is the start-up state, a keyboard or mouse can still be used)
  Arrows (player 2: PageUp, PageDown, Home, End)  move the pointer; the longer you hold, the faster it goes.
  A (P2: K)       left mouse button  (walk, choose, push buttons)
  B (P2: L)       right mouse button (the context menu of what is under the pointer)
  Select          Escape
  Start + D       leave the game (it asks "Save and quit?", answer with the pointer)
  C (P2: M)       switch between POINTER mode and HERO mode (see below)
  D (P2: N)       kick (then pick the direction)
  E (P2: O)       quaff (then pick the potion)
  F (P2: P)       zap (then pick the wand)
  Start held + A (P2: K)  pick up      Start held + B (P2: L)  search / wait one turn      Start held + C (P2: M)  apply
  These six commands work only while the map is waiting for a command; in a menu or question they do nothing.
  Start alone: nothing.
  The pad is on when the game starts, whatever is plugged in. The first key that is not a cabinet button (any other keyboard key,
  Enter, Space...) switches it off for that run, and every key then goes to the game as on a PC. A USB mouse always works.
  VULTURE_PAD=on|off in the launcher forces it either way. The pointer starts in the middle of the screen.
  HERO mode (press C once; press it again to go back): while the map is waiting for a command the arrows step the hero
  one square, in the direction you push on the screen (up goes up on the screen, diagonals work too). Hold to keep walking.
  Menus and questions always use the pointer, whatever the mode. A and B stay the mouse buttons. The mode is shown in vulture.log.
  Start in hero mode from the start: put VULTURE_PAD_HERO=1 in the launcher.
  Diagonals: the pointer waits a moment (1/30 s) before it starts, so both stick directions can arrive, and keeps a diagonal for
  a moment when one direction is let go first. This evens out a stick that closes its two switches a little apart.

HOW TO LEAVE THE GAME
  Cabinet buttons (also with a keyboard plugged in): hold Start (1, player 2: 2) and press D (player 2: N). The game asks
  "Save and quit?": click yes (A on the yes button) to save and leave, no (or Select) to go on.
  Keyboard: Shift+S, then y. (A plain keyboard 1 held with d does the same as Start + D; avoid it when typing.)
  With the mouse: click the gear/wrench icon at the bottom right of the screen and choose the quit entry.
  Not confirmed on the device yet: the layout above is a proposal.

PICTURE
  The game draws 640x480. On a 1280x720 screen it is scaled on the GPU to 960x720 (aspect kept, black bars).
  Screens under 640x480 (CRT 384x224, 336x240): not supported, the picture would shrink below half size and the text is unreadable.
  The log's "display:" line says what was chosen.

SOUND
  Plays on the box's internal card. Music and effects can be switched off in the game's options.

FILES THE GAME MAKES
  vulture.log        log of the last run (delete any time)
  save/, record, logfile, perm   saves and high scores (delete save/ to start over)
  .vulture/          the game's own settings (resolution, music, ...)
  bones, *.lock      the game's level files

SWITCHES (launcher)
  nointro (empty file)   skip the studio movie
  playername (file)      the hero's name
  VULTURE_PAD            on, off or auto
  VULTURE_PROFILE=1      log screen update times

Built with Linaro GCC 6.3.1 against the device's SDL 2.0.7 through sdl12-compat (SDL 1.2), SDL_mixer 1.2, SDL_ttf 1.2, libtheora, libvorbis.
Licences: see LICENSE.txt and licenses/.
