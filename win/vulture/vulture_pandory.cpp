/* pandorydx: Pandory DX device support.  Everything here is compiled only with -DVULTURE_PANDORY. */
#ifdef VULTURE_PANDORY

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "SDL.h"
#include "SDL_mixer.h"
#include "vulture_pandory.h"
#include "vulture_pandory_pad.h"
#include "vulture_opt.h"

static struct pad_keys keys;
static struct pad_state pad;
static SDL_mutex *padlock;
static SDL_TimerID padtimer;
static int ptr_x = 320, ptr_y = 240, ptr_w = 640, ptr_h = 480;
static Uint32 held_since;       /* when the pointer started moving in the current direction */
static int moving;
static int profile_on;

#ifdef VULTURE_TEST
/* host test builds only: say what the filter did, so the button test can check it */
static void vulture_test_note(const char *what, int a, int b) { fprintf(stderr, "TEST: %s %d %d\n", what, a, b); }
#else
#define vulture_test_note(what, a, b) ((void)0)
#endif

static int env_int(const char *name, int def)
{
	const char *v = getenv(name);
	return v && *v ? atoi(v) : def;
}

/* is a USB keyboard (not the cabinet's gpio keys) plugged in?  /proc/bus/input/devices lists every input device */
static int usb_keyboard_present(char *why, size_t whylen)
{
	FILE *f = fopen("/proc/bus/input/devices", "r");
	char line[512], name[256] = "", handlers[256] = "", phys[256] = "";
	int found = 0;

	if (!f) { snprintf(why, whylen, "no /proc/bus/input/devices"); return 0; }
	while (fgets(line, sizeof line, f)) {
		line[strcspn(line, "\n")] = 0;
		if (!strncmp(line, "N: Name=", 8)) snprintf(name, sizeof name, "%s", line + 8);
		else if (!strncmp(line, "P: Phys=", 8)) snprintf(phys, sizeof phys, "%s", line + 8);
		else if (!strncmp(line, "H: Handlers=", 12)) snprintf(handlers, sizeof handlers, "%s", line + 12);
		else if (line[0] == 0) {
			/* end of one device: a keyboard on USB has kbd handlers and a usb- phys path */
			if (strstr(handlers, "kbd") && strstr(phys, "usb") && !strstr(name, "gpio") && !found) {
				snprintf(why, whylen, "usb keyboard: %s", name); found = 1;
			}
			name[0] = handlers[0] = phys[0] = 0;
		}
	}
	fclose(f);
	if (!found) snprintf(why, whylen, "no usb keyboard seen");
	return found;
}

#ifdef VULTURE_TEST
/* host test builds only.  VULTURE_TEST_KEYS="tick:cmd;tick:cmd;..." (a tick is 16 ms), cmd is
 *   d:<key> / u:<key>   a real SDL_KEYDOWN / SDL_KEYUP with the cabinet key (before the pad filter, so the layout is part of the test)
 *   w:<target>          put the pointer on a thing of the game (hero_e, button_y, ...)
 *   s:<file>            save the game's screen as a BMP
 *   x:<code>            exit with this code (the end of a script that did not end the game itself)
 */
#define TEST_EVENT (SDL_USEREVENT + 3)
extern int vulture_test_target(const char *name, int *x, int *y);
extern void vulture_test_state(void);
extern int vulture_test_hero_ready(void);
struct test_cmd { Uint32 tick; char kind; char arg[64]; };
static struct test_cmd test_cmds[512];
static int test_ncmds, test_next;
static Uint32 test_ticks, test_base;
static volatile int test_wait;       /* 0 idle, 1 a warp is being resolved by the main thread, 2 done: found, 3 done: not found */
static int test_tries;

static int test_key(const char *n)
{
	static const struct { const char *n; int k; } t[] = {
		{"up", SDLK_UP}, {"down", SDLK_DOWN}, {"left", SDLK_LEFT}, {"right", SDLK_RIGHT},
		{"pgup", SDLK_PAGEUP}, {"pgdn", SDLK_PAGEDOWN}, {"home", SDLK_HOME}, {"end", SDLK_END},
		{"a", SDLK_a}, {"b", SDLK_b}, {"c", SDLK_c}, {"d", SDLK_d}, {"e", SDLK_e}, {"f", SDLK_f},
		{"k", SDLK_k}, {"l", SDLK_l}, {"m", SDLK_m}, {"n", SDLK_n}, {"o", SDLK_o}, {"p", SDLK_p},
		{"1", SDLK_1}, {"2", SDLK_2}, {"i", SDLK_i}, {"9", SDLK_9}, {"y", SDLK_y}, {"esc", SDLK_ESCAPE}, {0, 0} };
	int i;
	for (i = 0; t[i].n; i++) if (!strcmp(t[i].n, n)) return t[i].k;
	return 0;
}

static void test_load(void)
{
	const char *s = getenv("VULTURE_TEST_KEYS");
	char *copy, *tok, *save = NULL;
	if (!s) return;
	copy = strdup(s);
	for (tok = strtok_r(copy, ";", &save); tok && test_ncmds < 512; tok = strtok_r(NULL, ";", &save)) {
		struct test_cmd *c = &test_cmds[test_ncmds];
		if (sscanf(tok, "%u:%c:%63s", &c->tick, &c->kind, c->arg) == 3) test_ncmds++;
	}
	free(copy);
}

static void test_run(void)
{
	test_ticks++;
	while (test_next < test_ncmds && test_cmds[test_next].tick <= test_ticks - test_base) {
		struct test_cmd *c = &test_cmds[test_next];
		SDL_Event e;
		if (c->kind == 'g') {
			/* a gate: wait until the hero is on the level, then count the following ticks from here */
			if (!vulture_test_hero_ready()) break;
			test_base = test_ticks; test_next++;
			fprintf(stderr, "TEST: gate %s open\n", c->arg);
			continue;
		}
		if (c->kind == 'w') {
			/* a warp waits for its target to exist (a dialog may still be coming up): ask the main thread once a tick */
			if (test_wait == 1) break;
			if (test_wait == 2) { test_wait = 0; test_tries = 0; test_next++; continue; }
			if (test_wait == 3) { test_wait = 0; if (++test_tries > 900) { fprintf(stderr, "TEST: warp target %s never appeared\n", c->arg); test_next++; test_tries = 0; continue; } break; }
			test_wait = 1;
		} else
			test_next++;
		memset(&e, 0, sizeof e);
		if (c->kind == 'd' || c->kind == 'u') {
			e.type = c->kind == 'd' ? SDL_KEYDOWN : SDL_KEYUP;
			e.key.state = c->kind == 'd' ? SDL_PRESSED : SDL_RELEASED;
			e.key.keysym.sym = (SDLKey)test_key(c->arg);
			if (c->arg[1] == 0) e.key.keysym.unicode = c->arg[0];
		} else {
			e.type = TEST_EVENT;
			e.user.code = c->kind;
			e.user.data1 = strdup(c->arg);
		}
		SDL_PushEvent(&e);
	}
}

/* in the main thread: the test events that need the game's own data */
static int test_filter(SDL_Event *e)
{
	int x, y;
	if (e->type != TEST_EVENT) return 0;
	switch (e->user.code) {
	case 'w': {
		char *nm = (char *)e->user.data1;
		if (vulture_test_target(nm, &x, &y)) {
			SDL_LockMutex(padlock); ptr_x = x; ptr_y = y; SDL_UnlockMutex(padlock);
			memset(e, 0, sizeof *e);
			e->type = SDL_MOUSEMOTION; e->motion.x = x; e->motion.y = y;
			fprintf(stderr, "TEST: warp %d %d\n", x, y);
			test_wait = 2;
		} else {
			e->type = 0;
			test_wait = 3;
		}
		free(nm);
		return 1; }
	case 'm':
		fprintf(stderr, "TEST: mark %s\n", (char *)e->user.data1);
		e->type = 0; return 1;
	case 'p':
		fprintf(stderr, "TEST: pointer %d %d\n", ptr_x, ptr_y);
		e->type = 0; return 1;
	case 's': {
		extern SDL_Surface *vulture_screen;
		SDL_SaveBMP(vulture_screen, (char *)e->user.data1);
		fprintf(stderr, "TEST: saved %s\n", (char *)e->user.data1);
		e->type = 0; return 1; }
	case 'x':
		fprintf(stderr, "TEST: script end, exit %s\n", (char *)e->user.data1);
		fflush(stderr);
		_exit(atoi((char *)e->user.data1));
	}
	e->type = 0;
	return 1;
}
#endif

static struct pad_assist assist;
static int auto_off;                        /* VULTURE_PAD=auto: the first non-cabinet key (a real keyboard in use) turns the pad off */
static struct pad_hero hero;
#ifdef VULTURE_TEST
static int mutant;                          /* 4: no diagonal assist, 5: hero mode ignores which window has the focus */
#endif
static volatile int hero_mode;              /* 1: the arrows step the hero while the map has the keyboard focus */
volatile int vulture_pandory_map_focus;     /* set by the event dispatcher: 1 while the map (not a menu or dialog) is waiting for a command */
static const int hero_keys[3][3] = { { SDLK_KP7, SDLK_KP8, SDLK_KP9 }, { SDLK_KP4, 0, SDLK_KP6 }, { SDLK_KP1, SDLK_KP2, SDLK_KP3 } };

static Uint32 pad_tick(Uint32 interval, void *param)
{
	int dx, dy, step, nx, ny;
	Uint32 now = SDL_GetTicks();
#ifdef VULTURE_TEST
	test_run();
#endif

	SDL_LockMutex(padlock);
	pad_direction(&pad, &dx, &dy);
#ifdef VULTURE_TEST
	if (mutant != 4)
#endif
	pad_assist_tick(&assist, dx, dy, &dx, &dy);
	if (hero_mode && (vulture_pandory_map_focus
#ifdef VULTURE_TEST
	                  || mutant == 5
#endif
	    )) {
		/* hero mode: the same direction steps the hero with the keypad key Vulture already understands */
		if (pad_hero_step(&hero, dx, dy, (int)now)) {
			SDL_Event e;
			int sym = hero_keys[dy + 1][dx + 1];
			memset(&e, 0, sizeof e);
			e.type = SDL_KEYDOWN; e.key.state = SDL_PRESSED; e.key.keysym.sym = (SDLKey)sym;
			SDL_PushEvent(&e);
			e.type = SDL_KEYUP; e.key.state = SDL_RELEASED;
			SDL_PushEvent(&e);
		}
		moving = 0;
		SDL_UnlockMutex(padlock);
		return interval;
	}
	pad_hero_step(&hero, 0, 0, 0);
	if (dx || dy) {
		if (!moving) { moving = 1; held_since = now; }
		step = pad_speed((int)(now - held_since));
		nx = ptr_x + dx * step; ny = ptr_y + dy * step;
		if (nx < 0) nx = 0; if (nx > ptr_w - 1) nx = ptr_w - 1;
		if (ny < 0) ny = 0; if (ny > ptr_h - 1) ny = ptr_h - 1;
		if (nx != ptr_x || ny != ptr_y) {
			SDL_Event e;
			memset(&e, 0, sizeof e);
			e.type = SDL_MOUSEMOTION;
			e.motion.x = nx; e.motion.y = ny;
			e.motion.xrel = nx - ptr_x; e.motion.yrel = ny - ptr_y;
			ptr_x = nx; ptr_y = ny;
			SDL_PushEvent(&e);
		}
	} else
		moving = 0;
	SDL_UnlockMutex(padlock);
	return interval;
}

void vulture_pandory_init(void)
{
	char why[300] = "";
	const char *mode = getenv("VULTURE_PAD");
	int on, kb;

	keys.up = SDLK_UP; keys.down = SDLK_DOWN; keys.left = SDLK_LEFT; keys.right = SDLK_RIGHT;
	keys.up2 = SDLK_PAGEUP; keys.down2 = SDLK_PAGEDOWN; keys.left2 = SDLK_HOME; keys.right2 = SDLK_END;
	keys.a = SDLK_a; keys.b = SDLK_b; keys.d = SDLK_d;
	keys.a2 = SDLK_k; keys.b2 = SDLK_l; keys.d2 = SDLK_n;
	keys.toggle = SDLK_c; keys.toggle2 = SDLK_m;
	keys.quaff = SDLK_e; keys.quaff2 = SDLK_o; keys.zap = SDLK_f; keys.zap2 = SDLK_p;
#ifdef VULTURE_TEST
	if (getenv("VULTURE_MUTANT") && atoi(getenv("VULTURE_MUTANT")) == 7) { int t = keys.quaff; keys.quaff = keys.zap; keys.zap = t; }   /* E and F swapped */
#endif
	keys.start = SDLK_1; keys.start2 = SDLK_2; keys.select = SDLK_i; keys.select2 = SDLK_9;

#ifdef VULTURE_TEST
	/* mutants for the button test: the test must fail on each of them */
	mutant = getenv("VULTURE_MUTANT") ? atoi(getenv("VULTURE_MUTANT")) : 0;
	if (getenv("VULTURE_MUTANT") && atoi(getenv("VULTURE_MUTANT")) == 1) { int t = keys.a; keys.a = keys.b; keys.b = t; }   /* A and B swapped */
	if (getenv("VULTURE_MUTANT") && atoi(getenv("VULTURE_MUTANT")) == 2) keys.d = 0;                                          /* quit unmapped */
	if (getenv("VULTURE_MUTANT") && atoi(getenv("VULTURE_MUTANT")) == 3) { int t = keys.left; keys.left = keys.right; keys.right = t; }  /* left/right swapped */
#endif
	kb = usb_keyboard_present(why, sizeof why);
	if (mode && !strcmp(mode, "on")) on = 1;
	else if (mode && !strcmp(mode, "off")) on = 0;
	else { on = 1; auto_off = 1; }       /* auto: on at the start, whatever is plugged in.  A cabinet may always have a keyboard
	                                      * attached (the first auto rule, "off when a USB keyboard exists", left the pointer dead in the corner);
	                                      * the pad switches itself off when a key that is no cabinet button is typed (see the filter). */
#ifdef VULTURE_TEST
	if (mutant == 8 && auto_off) on = 0;           /* auto starts off: the cabinet-only start is dead again */
#endif
	pad_reset(&pad, on);
	profile_on = env_int("VULTURE_PROFILE", 0);

	fprintf(stderr, "pad: %s (VULTURE_PAD=%s; %s)\n", on ? (auto_off ? "on (until a keyboard key is typed): arrows move the pointer, A left click, B right click, Select Escape, Start+D quit" : "on: arrows move the pointer, A left click, B right click, Select Escape, Start+D quit") :
	        "off: keys go to the game as they are", mode ? mode : "auto", why);

	padlock = SDL_CreateMutex();
#ifdef VULTURE_TEST
	test_load();
#endif
	if (getenv("VULTURE_PAD_HERO") && atoi(getenv("VULTURE_PAD_HERO")) == 1) hero_mode = 1;
	padtimer = SDL_AddTimer(16, pad_tick, NULL);
}

void vulture_pandory_display(SDL_Surface *screen)
{
	const SDL_VideoInfo *vi = SDL_GetVideoInfo();
	int dw = vi ? vi->current_w : 0, dh = vi ? vi->current_h : 0;

	if (screen) { ptr_w = screen->w; ptr_h = screen->h; ptr_x = ptr_w / 2; ptr_y = ptr_h / 2; SDL_WarpMouse((Uint16)ptr_x, (Uint16)ptr_y); }   /* the pointer starts in the middle, not in the corner */
	/* sdl12-compat puts the window on the whole display and scales the game's picture (aspect kept) when the sizes differ.
	 * The game keeps its own size: nothing is drawn bigger on the CPU. */
	if (dw > 0 && dh > 0 && screen) {
		double fit = (double)dw / screen->w < (double)dh / screen->h ? (double)dw / screen->w : (double)dh / screen->h;
		if (dw == screen->w && dh == screen->h)
			fprintf(stderr, "display: %dx%d, game %dx%d, 1:1\n", dw, dh, screen->w, screen->h);
		else if (fit < 1.0)
			fprintf(stderr, "display: %dx%d, game %dx%d, not supported: the picture would shrink to %.2fx and the text is unreadable\n",
			        dw, dh, screen->w, screen->h, fit);
		else
			fprintf(stderr, "display: %dx%d, game %dx%d, fit %.2fx (%dx%d)\n", dw, dh, screen->w, screen->h, fit,
			        (int)(screen->w * fit), (int)(screen->h * fit));
	}
}

/* returns 1 when the event was rewritten or used up */
int vulture_pandory_filter(SDL_Event *e)
{
	enum pad_action act;
	int x, y;

#ifdef VULTURE_TEST
	if (test_filter(e)) return 1;
	vulture_test_state();
#endif
	if (e->type == SDL_MOUSEMOTION) {
		/* a real mouse (or our own timer): the pointer is where the event says */
		SDL_LockMutex(padlock);
		ptr_x = e->motion.x; ptr_y = e->motion.y;
		SDL_UnlockMutex(padlock);
		return 0;
	}
	if (e->type != SDL_KEYDOWN && e->type != SDL_KEYUP)
		return 0;

	SDL_LockMutex(padlock);
	act = pad_key(&pad, &keys, (int)e->key.keysym.sym, e->type == SDL_KEYDOWN);
	x = ptr_x; y = ptr_y;
	SDL_UnlockMutex(padlock);

	switch (act) {
	case PAD_PASS:
		if (auto_off && pad.active && e->type == SDL_KEYDOWN) {
			/* a key that is no cabinet button, typed by a person (not our own hero keys, which are keypad keys): a real keyboard is in use */
			int s = (int)e->key.keysym.sym;
			if (!(s >= SDLK_KP0 && s <= SDLK_KP9)) {
				SDL_LockMutex(padlock); pad_reset(&pad, 0); SDL_UnlockMutex(padlock);
				hero_mode = 0;
				fprintf(stderr, "pad: off, a keyboard key (%d) was typed; the keys go to the game as they are\n", s);
			}
		}
		return 0;
	case PAD_NONE:
		vulture_test_note("used", e->key.keysym.sym, e->type == SDL_KEYDOWN);
		e->type = 0;
		return 1;
	case PAD_LEFT_DOWN: case PAD_RIGHT_DOWN: case PAD_LEFT_UP: case PAD_RIGHT_UP:
		memset(e, 0, sizeof *e);
		e->type = (act == PAD_LEFT_DOWN || act == PAD_RIGHT_DOWN) ? SDL_MOUSEBUTTONDOWN : SDL_MOUSEBUTTONUP;
		e->button.button = (act == PAD_LEFT_DOWN || act == PAD_LEFT_UP) ? SDL_BUTTON_LEFT : SDL_BUTTON_RIGHT;
		e->button.state = e->type == SDL_MOUSEBUTTONDOWN ? SDL_PRESSED : SDL_RELEASED;
		e->button.x = x; e->button.y = y;
		vulture_test_note(e->type == SDL_MOUSEBUTTONDOWN ? "button down" : "button up", e->button.button, x * 10000 + y);
		return 1;
	case PAD_ESC_DOWN: case PAD_ESC_UP:
		e->type = act == PAD_ESC_DOWN ? SDL_KEYDOWN : SDL_KEYUP;
		e->key.state = act == PAD_ESC_DOWN ? SDL_PRESSED : SDL_RELEASED;
		e->key.keysym.sym = SDLK_ESCAPE; e->key.keysym.unicode = 27; e->key.keysym.mod = KMOD_NONE;
		vulture_test_note("escape", act == PAD_ESC_DOWN, 0);
		return 1;
	case PAD_CMD_KICK: case PAD_CMD_QUAFF: case PAD_CMD_ZAP: case PAD_CMD_PICKUP: case PAD_CMD_SEARCH: case PAD_CMD_APPLY: {
		/* the command is the key NetHack knows it by: Ctrl-D, q, z.  Only while the map waits for a command; elsewhere it is used up. */
		int ch = act == PAD_CMD_KICK ? 'd' : act == PAD_CMD_QUAFF ? 'q' : act == PAD_CMD_ZAP ? 'z' :
		         act == PAD_CMD_PICKUP ? ',' : act == PAD_CMD_SEARCH ? 's' : 'a';
		if (!vulture_pandory_map_focus
#ifdef VULTURE_TEST
		    && mutant != 6
#endif
		    ) {
			vulture_test_note("used", e->key.keysym.sym, 1);
			e->type = 0;
			return 1;
		}
		memset(e, 0, sizeof *e);
		e->type = SDL_KEYDOWN; e->key.state = SDL_PRESSED;
		e->key.keysym.sym = (SDLKey)ch; e->key.keysym.unicode = ch;      /* ASCII: SDLK_d, q, z, comma, s, a are the same numbers */
		e->key.keysym.mod = act == PAD_CMD_KICK ? KMOD_LCTRL : KMOD_NONE;
		vulture_test_note("command", ch, 0);
		return 0;                              /* rewritten, and still given to the game */
	}
	case PAD_TOGGLE:
		hero_mode = !hero_mode;
		fprintf(stderr, "pad: %s mode\n", hero_mode ? "hero (arrows step the hero)" : "pointer (arrows move the pointer)");
		vulture_test_note("mode", hero_mode, 0);
		e->type = 0;
		return 1;
	case PAD_QUIT:
		memset(e, 0, sizeof *e);
		e->type = SDL_QUIT;
		vulture_test_note("quit", 0, 0);
		return 1;
	}
	return 0;
}

/* the game's own audio open, with the device's rules (CLAUDE.md 8.1): a busy card is retried, then the other device name */
int vulture_pandory_open_audio(int freq, Uint16 fmt, int channels, int chunk)
{
	int tries, rc = -1;
	for (tries = 0; tries < 6; tries++) {
		rc = Mix_OpenAudio(freq, fmt, channels, chunk);
		if (rc == 0) break;
		fprintf(stderr, "audio: open failed (try %d, AUDIODEV=%s): %s\n", tries + 1, getenv("AUDIODEV") ? getenv("AUDIODEV") : "unset", Mix_GetError());
		if (tries == 3 && getenv("AUDIODEV")) { fprintf(stderr, "audio: trying without AUDIODEV\n"); unsetenv("AUDIODEV"); }
		SDL_Delay(250);
	}
	if (rc == 0) {
		int f, c; Uint16 fm;
		Mix_QuerySpec(&f, &fm, &c);
		fprintf(stderr, "audio: opened, %d Hz, %d channels, %s, %d frames a buffer (%s)\n", f, c, fm == AUDIO_S16SYS ? "S16" : "other format",
		        chunk, getenv("AUDIODEV") ? getenv("AUDIODEV") : "default device");
	}
	return rc;
}

void vulture_pandory_refresh_time(Uint32 ms)
{
	static Uint32 total, n, worst;
	if (!profile_on) return;
	total += ms; if (ms > worst) worst = ms;
	if (++n >= 120) {
		fprintf(stderr, "profile: %u screen updates, %.2f ms each, worst %u ms\n", n, (double)total / n, worst);
		total = n = worst = 0;
	}
}

#endif
