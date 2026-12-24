/* pandorydx: the cabinet's joystick and buttons as a mouse (pure logic, no SDL calls, so it can be unit-tested).
 *
 * Cabinet buttons arrive as keyboard keys (arrows, A-F, 1/2 = Start, I/9 = Select; player 2: PageUp/PageDown/Home/End,
 * K-P).  In "pad mode" this layout stands in for a mouse:
 *   arrows (P2: PgUp/PgDn/Home/End)  move the pointer, faster the longer they are held
 *   A (P2: K)       left mouse button         B (P2: L)   right mouse button
 *   Select I/9      Escape key
 *   Start 1/2 held + D (P2: N)   leave the game (the game asks "Save and quit?")
 *   C (P2: M)       switch between "pointer" and "hero" mode (hero mode: the arrows step the hero, see pad_hero below)
 *   D (P2: N)       kick     E (P2: O)  quaff     F (P2: P)  zap     (NetHack's own commands, sent only while the map waits for one)
 *   Start held + A (P2: K) pick up   + B (P2: L) search/wait   + C (P2: M) apply     (a chord is decided when the key goes down)
 *   Start alone: nothing
 * A key keeps the meaning it had when it went down until it comes up again (a held key never sticks).
 */
#ifndef VULTURE_PANDORY_PAD_H
#define VULTURE_PANDORY_PAD_H

/* key codes used here are the SDL 1.2 SDLK_* values, passed in so this header needs no SDL */
struct pad_keys {
	int up, down, left, right, up2, down2, left2, right2;
	int a, b, a2, b2, d, d2, start, start2, select, select2;
	int toggle, toggle2;               /* C, M: pointer mode <-> hero mode */
	int quaff, quaff2, zap, zap2;      /* E, F: quaff, zap (D alone kicks) */
	int unused[6];                     /* any keys listed here are used up, they do nothing (none now) */
};

enum pad_action {
	PAD_NONE = 0,       /* the key is used up: the game must not see it */
	PAD_PASS,           /* not a cabinet key (or pad mode is off): give it to the game unchanged */
	PAD_LEFT_DOWN, PAD_LEFT_UP, PAD_RIGHT_DOWN, PAD_RIGHT_UP,
	PAD_ESC_DOWN, PAD_ESC_UP,
	PAD_QUIT,
	PAD_TOGGLE,         /* C / M: switch between pointer mode and hero mode */
	PAD_CMD_KICK, PAD_CMD_QUAFF, PAD_CMD_ZAP,  /* D alone, E, F (P2: N, O, P): a NetHack command for the map */
	PAD_CMD_PICKUP, PAD_CMD_SEARCH, PAD_CMD_APPLY  /* Start held + A, B, C */
};

#define PAD_MAXKEYS 32

struct pad_state {
	int active;                         /* pad mode on */
	int dirs[4];                        /* number of keys currently holding up, down, left, right */
	int down[PAD_MAXKEYS][2];           /* {key, meaning} while the key is down; meaning is a pad_action or a direction code */
	int ndown;
	int start_held;                     /* number of Start keys down */
};

#define PAD_DIR_BASE 100                /* down[][1] = PAD_DIR_BASE + 0..3 for up/down/left/right */
#define PAD_START_MARK 200

static inline void pad_reset(struct pad_state *s, int active)
{
	int i;
	s->active = active; s->ndown = 0; s->start_held = 0;
	for (i = 0; i < 4; i++) s->dirs[i] = 0;
}

static inline int pad_find(const struct pad_state *s, int key)
{
	int i;
	for (i = 0; i < s->ndown; i++) if (s->down[i][0] == key) return i;
	return -1;
}

static inline int pad_is_unused(const struct pad_keys *k, int key)
{
	int i;
	for (i = 0; i < 6; i++) if (k->unused[i] && key == k->unused[i]) return 1;
	return 0;
}

static inline int pad_dir_of(const struct pad_keys *k, int key)
{
	if (key == k->up    || key == k->up2)    return 0;
	if (key == k->down  || key == k->down2)  return 1;
	if (key == k->left  || key == k->left2)  return 2;
	if (key == k->right || key == k->right2) return 3;
	return -1;
}

/* one key event in, what to do out.  down: 1 = key down, 0 = key up. */
static inline enum pad_action pad_key(struct pad_state *s, const struct pad_keys *k, int key, int down)
{
	int idx, dir, meaning;

	if (!s->active) {
		/* keyboard mode: every key is the game's own, except that Start held + D still asks to quit, so the cabinet can always be left */
		if (key == k->start || key == k->start2) {
			if (down) s->start_held++; else if (s->start_held > 0) s->start_held--;
			return PAD_PASS;
		}
		if (down && (key == k->d || key == k->d2) && s->start_held > 0)
			return PAD_QUIT;
		return PAD_PASS;
	}

	idx = pad_find(s, key);

	if (!down) {
		/* key up: whatever the key meant when it went down ends now, whatever the other keys are doing */
		if (idx < 0) {
			/* a key we never saw go down: if it is a cabinet key keep it away from the game, else pass it */
			if (pad_dir_of(k, key) >= 0 || key == k->a || key == k->a2 || key == k->b || key == k->b2 || key == k->d ||
			    key == k->d2 || key == k->toggle || key == k->toggle2 || key == k->quaff || key == k->quaff2 || key == k->zap || key == k->zap2 || pad_is_unused(k, key) || key == k->start || key == k->start2 || key == k->select || key == k->select2)
				return PAD_NONE;
			return PAD_PASS;
		}
		meaning = s->down[idx][1];
		s->down[idx][0] = s->down[s->ndown - 1][0]; s->down[idx][1] = s->down[s->ndown - 1][1]; s->ndown--;
		if (meaning >= PAD_DIR_BASE && meaning < PAD_DIR_BASE + 4) { if (s->dirs[meaning - PAD_DIR_BASE] > 0) s->dirs[meaning - PAD_DIR_BASE]--; return PAD_NONE; }
		if (meaning == PAD_START_MARK) { if (s->start_held > 0) s->start_held--; return PAD_NONE; }
		if (meaning == PAD_LEFT_DOWN) return PAD_LEFT_UP;
		if (meaning == PAD_RIGHT_DOWN) return PAD_RIGHT_UP;
		if (meaning == PAD_ESC_DOWN) return PAD_ESC_UP;
		return PAD_NONE;
	}

	/* key down.  A repeat of a key that is already down changes nothing (SDL's key repeat must not click again). */
	if (idx >= 0)
		return PAD_NONE;

	dir = pad_dir_of(k, key);
	if (dir >= 0)             meaning = PAD_DIR_BASE + dir;
	else if (key == k->a || key == k->a2)             meaning = PAD_LEFT_DOWN;
	else if (key == k->b || key == k->b2)             meaning = PAD_RIGHT_DOWN;
	else if (key == k->select || key == k->select2)   meaning = PAD_ESC_DOWN;
	else if (key == k->start || key == k->start2)     meaning = PAD_START_MARK;
	else if (key == k->d || key == k->d2)             meaning = PAD_QUIT;
	else if (key == k->toggle || key == k->toggle2)   meaning = PAD_TOGGLE;
	else if (key == k->quaff || key == k->quaff2)     meaning = PAD_CMD_QUAFF;
	else if (key == k->zap || key == k->zap2)         meaning = PAD_CMD_ZAP;
	else if (pad_is_unused(k, key))                   meaning = PAD_NONE;
	else return PAD_PASS;

	if (s->ndown >= PAD_MAXKEYS)
		return PAD_NONE;

	if (meaning == PAD_NONE) {
		/* a button with no job: used up, and its key-up too */
		s->down[s->ndown][0] = key; s->down[s->ndown][1] = PAD_NONE; s->ndown++;
		return PAD_NONE;
	}

	if (meaning == PAD_QUIT && !s->start_held) {
		/* D without Start kicks; its key-up is used up quietly */
		s->down[s->ndown][0] = key; s->down[s->ndown][1] = PAD_NONE; s->ndown++;
		return PAD_CMD_KICK;
	}
	if (s->start_held > 0) {
		/* Start held: A, B and C are commands instead of their usual jobs (decided now, so a held key never changes meaning) */
		if (meaning == PAD_LEFT_DOWN)  meaning = PAD_CMD_PICKUP;
		else if (meaning == PAD_RIGHT_DOWN) meaning = PAD_CMD_SEARCH;
		else if (meaning == PAD_TOGGLE)     meaning = PAD_CMD_APPLY;
	}
	if (meaning == PAD_CMD_QUAFF || meaning == PAD_CMD_ZAP || meaning == PAD_CMD_PICKUP || meaning == PAD_CMD_SEARCH || meaning == PAD_CMD_APPLY) {
		s->down[s->ndown][0] = key; s->down[s->ndown][1] = PAD_NONE; s->ndown++;
		return (enum pad_action)meaning;
	}

	s->down[s->ndown][0] = key; s->down[s->ndown][1] = meaning; s->ndown++;

	if (meaning >= PAD_DIR_BASE) {
		if (meaning == PAD_START_MARK) { s->start_held++; return PAD_NONE; }
		s->dirs[meaning - PAD_DIR_BASE]++;
		return PAD_NONE;
	}
	if (meaning == PAD_QUIT) {
		/* the quit has been given; its key-up is used up quietly */
		s->down[s->ndown - 1][1] = PAD_NONE;
		return PAD_QUIT;
	}
	if (meaning == PAD_TOGGLE) {
		s->down[s->ndown - 1][1] = PAD_NONE;     /* its key-up is used up quietly too */
		return PAD_TOGGLE;
	}
	return (enum pad_action)meaning;
}

/* the direction the pointer is being pushed in, -1 / 0 / 1 for x and y (opposite keys cancel) */
static inline void pad_direction(const struct pad_state *s, int *dx, int *dy)
{
	*dx = (s->dirs[3] > 0) - (s->dirs[2] > 0);
	*dy = (s->dirs[1] > 0) - (s->dirs[0] > 0);
}

/* Diagonal assist.  A cabinet stick closes and opens its two switches a few milliseconds apart, which makes a staircase when the
 * pointer starts and a sideways jolt when it stops.  So: a single direction waits PAD_ASSIST_START ticks before moving (a second key
 * arriving in that time makes it a diagonal), and a diagonal that loses one key keeps going diagonally for PAD_ASSIST_END ticks.
 * Called once per tick with the keys' direction; returns the direction to move in. */
#define PAD_ASSIST_START 2   /* ticks of 16 ms: 32 ms */
#define PAD_ASSIST_END   3   /* 48 ms */
struct pad_assist { int ldx, ldy, wait, grace, gdx, gdy; };

static inline void pad_assist_tick(struct pad_assist *a, int dx, int dy, int *ox, int *oy)
{
	int diag = dx && dy, was_diag = a->ldx && a->ldy;

	if (!dx && !dy) {                       /* everything released: stop at once, forget the grace */
		a->wait = a->grace = 0;
	} else if (diag) {
		a->wait = 0; a->grace = PAD_ASSIST_END; a->gdx = dx; a->gdy = dy;
	} else {
		if (!a->ldx && !a->ldy)             /* a fresh single direction: give the second key time to arrive */
			a->wait = PAD_ASSIST_START;
		if (was_diag) a->grace = PAD_ASSIST_END;
	}
	a->ldx = dx; a->ldy = dy;

	*ox = dx; *oy = dy;
	if ((dx || dy) && a->wait > 0) { a->wait--; *ox = *oy = 0; return; }
	if (dx != 0 && dy == 0 && a->grace > 0 && a->gdx == dx) { a->grace--; *ox = a->gdx; *oy = a->gdy; }
	else if (dy != 0 && dx == 0 && a->grace > 0 && a->gdy == dy) { a->grace--; *ox = a->gdx; *oy = a->gdy; }
	else if (a->grace > 0 && (dx || dy)) a->grace = 0;   /* the other axis was let go and another taken: a new direction */
}

/* Hero mode (carried over from GnollHack's pad design, "aim and confirm" stepping): the assisted direction steps the hero one square
 * at once, goes on stepping after PAD_HERO_FIRST ms while it is held, then every PAD_HERO_EVERY ms.  A new direction (another
 * sector) steps at once and restarts the delay; letting go stops.  Returns 1 when a step is due now. */
#define PAD_HERO_FIRST 320
#define PAD_HERO_EVERY 120
struct pad_hero { int dx, dy; int due; };

static inline int pad_hero_step(struct pad_hero *h, int dx, int dy, int now_ms)
{
	if (!dx && !dy) { h->dx = h->dy = 0; return 0; }
	if (dx != h->dx || dy != h->dy) {            /* a new direction: step now */
		h->dx = dx; h->dy = dy; h->due = now_ms + PAD_HERO_FIRST;
		return 1;
	}
	if (now_ms - h->due >= 0) { h->due = now_ms + PAD_HERO_EVERY; return 1; }
	return 0;
}

/* pointer speed in pixels per 16 ms tick after the arrows were held for held_ms: slow to place it exactly, fast to cross the screen */
static inline int pad_speed(int held_ms)
{
	int v = 2 + held_ms / 50;
	return v > 14 ? 14 : v;
}

#endif
