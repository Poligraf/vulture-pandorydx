VULTURE FOR NETHACK - Community Edition 2.4 (Pandory DX)
=========================================================
NetHack 3.4.3 with the Vulture's Eye isometric graphics. Upstream: Vulture (Clive Crous / DarkArts Studios, NetHack General Public License).
Nothing extra to add: the game, its pictures and its music are all in this folder.

START
  Start "vulture" from the front end. The studio movie plays first (any button skips it); an empty file named
  "nointro" in this folder turns it off. The hero is called "Wanderer": put another name in a file "playername" here.

BEST WAY TO PLAY
  USB keyboard and USB mouse: plug them in before starting, the game behaves exactly like the PC version.

CABINET ONLY (no keyboard plugged in): joystick and buttons are the mouse
  Arrows (player 2: PageUp, PageDown, Home, End)  move the pointer; the longer you hold, the faster it goes.
  A (P2: K)       left mouse button  (walk, choose, push buttons)
  B (P2: L)       right mouse button (the context menu of what is under the pointer)
  Select          Escape
  Start + D       leave the game (it asks "Save and quit?", answer with the pointer)
  C, E, F, Start alone: nothing.
  With a USB keyboard plugged in the pad is off and every key goes to the game. VULTURE_PAD=on|off in the launcher forces it.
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
