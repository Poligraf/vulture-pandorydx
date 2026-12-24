/* Unit test of the pure pad logic (vulture_pandory_pad.h): diagonal assist and the quit chord with a keyboard.
 * cc -I../../../win/vulture [-DMUTANT=n] pad_unit_test.c -o t && ./t     Mutants (compile the header with -DPAD_MUTANT=n) must FAIL. */
#include <stdio.h>
#include <string.h>
#include "vulture_pandory_pad.h"
static int fails;
#define CHECK(c, name) do { if (c) printf("PASS: %s\n", name); else { printf("FAIL: %s\n", name); fails++; } } while (0)
static struct pad_keys K = { .up = 1, .down = 2, .left = 3, .right = 4, .up2 = 11, .down2 = 12, .left2 = 13, .right2 = 14,
	.toggle = 'c', .toggle2 = 'm', .quaff = 'e', .quaff2 = 'o', .zap = 'f', .zap2 = 'p', .a = 'a', .b = 'b', .d = 'd', .a2 = 'k', .b2 = 'l', .d2 = 'n', .start = '1', .start2 = '2', .select = 'i', .select2 = '9' };

/* run the assist for a list of (dx,dy) per tick and return the moves as a string of x/y pairs */
static void run(const int in[][2], int n, int out[][2])
{
	struct pad_assist a; int i; memset(&a, 0, sizeof a);
	for (i = 0; i < n; i++) pad_assist_tick(&a, in[i][0], in[i][1], &out[i][0], &out[i][1]);
}

int main(void)
{
	int o[20][2], i, moved;
	/* 1. a diagonal where the keys arrive one tick apart: no movement along one axis alone */
	{ const int in[][2] = {{1,0},{1,-1},{1,-1},{1,-1}}; run(in, 4, o);
	  CHECK(o[0][0] == 0 && o[0][1] == 0, "first tick of a single key waits");
	  CHECK(o[1][0] == 1 && o[1][1] == -1, "second key one tick later: the move is the diagonal");
	  CHECK(o[3][0] == 1 && o[3][1] == -1, "and stays a diagonal"); }
	/* 2. a plain single direction still moves, after the short wait only */
	{ const int in[][2] = {{0,1},{0,1},{0,1},{0,1}}; run(in, 4, o);
	  CHECK(o[0][1] == 0 && o[1][1] == 0 && o[2][1] == 1 && o[3][1] == 1, "single direction moves after 2 ticks"); }
	/* 3. release: one key of a diagonal lifts first, the diagonal goes on for a moment, then the pointer stops on release of both */
	{ const int in[][2] = {{1,1},{1,1},{1,0},{1,0},{0,0},{0,0}}; run(in, 6, o);
	  CHECK(o[2][0] == 1 && o[2][1] == 1, "one key lifted: still diagonal (no sideways jolt)");
	  CHECK(o[4][0] == 0 && o[4][1] == 0, "both lifted: stops at once"); }
	/* 4. the grace is short: holding the remaining key long enough does go sideways */
	{ int in[12][2]; for (i = 0; i < 12; i++) { in[i][0] = 1; in[i][1] = i < 2 ? 1 : 0; } run((const int (*)[2])in, 12, o);
	  CHECK(o[11][0] == 1 && o[11][1] == 0, "a held single key goes straight again after the grace"); }
	/* 5. reversing is not delayed forever: left after right moves left */
	{ const int in[][2] = {{1,0},{1,0},{1,0},{0,0},{-1,0},{-1,0},{-1,0}}; run(in, 7, o);
	  CHECK(o[6][0] == -1 && o[6][1] == 0, "reversing direction works"); }
	/* 6. the keyboard chord: pad off, Start held + D asks to quit; D alone and other keys pass through */
	{ struct pad_state s; pad_reset(&s, 0);
	  CHECK(pad_key(&s, &K, 'd', 1) == PAD_PASS, "keyboard mode: D alone is the game's key");
	  pad_key(&s, &K, 'd', 0);
	  CHECK(pad_key(&s, &K, 'a', 1) == PAD_PASS && pad_key(&s, &K, 'b', 1) == PAD_PASS, "keyboard mode: A and B are the game's keys");
	  CHECK(pad_key(&s, &K, '1', 1) == PAD_PASS, "keyboard mode: Start passes through");
	  CHECK(pad_key(&s, &K, 'd', 1) == PAD_QUIT, "keyboard mode: Start held + D quits");
	  pad_key(&s, &K, 'd', 0); pad_key(&s, &K, '1', 0);
	  CHECK(pad_key(&s, &K, 'd', 1) == PAD_PASS, "keyboard mode: after Start is let go D is plain again");
	  pad_reset(&s, 0); pad_key(&s, &K, '2', 1);
	  CHECK(pad_key(&s, &K, 'n', 1) == PAD_QUIT, "keyboard mode: player 2 Start + N quits"); }
	/* 7. the pad-on rules are unchanged */
	{ struct pad_state s; pad_reset(&s, 1);
	  CHECK(pad_key(&s, &K, 'a', 1) == PAD_LEFT_DOWN && pad_key(&s, &K, 'a', 0) == PAD_LEFT_UP, "pad on: A is the left button");
	  pad_key(&s, &K, '1', 1);
	  CHECK(pad_key(&s, &K, 'd', 1) == PAD_QUIT, "pad on: Start + D quits"); }
	/* 8. the mode key and the other buttons */
	{ struct pad_state s; pad_reset(&s, 1);
	  CHECK(pad_key(&s, &K, 'c', 1) == PAD_TOGGLE, "pad on: C switches the mode");
	  CHECK(pad_key(&s, &K, 'c', 0) == PAD_NONE, "pad on: C's key-up is used up");
	  CHECK(pad_key(&s, &K, 'm', 1) == PAD_TOGGLE, "pad on: player 2's M switches the mode");
	  pad_key(&s, &K, 'm', 0);
	  pad_reset(&s, 0);
	  CHECK(pad_key(&s, &K, 'c', 1) == PAD_PASS, "keyboard mode: C is the game's key"); }
	/* 9. hero stepping: a step at once, repeat after PAD_HERO_FIRST, then every PAD_HERO_EVERY; a new direction steps at once */
	{ struct pad_hero h; int t, steps = 0, first = -1, second = -1; memset(&h, 0, sizeof h);
	  for (t = 0; t <= 1000; t += 16) if (pad_hero_step(&h, 1, 0, t)) { steps++; if (first < 0) first = t; else if (second < 0) second = t; }
	  CHECK(first == 0, "hero: the first step is at once");
	  CHECK(second >= PAD_HERO_FIRST && second < PAD_HERO_FIRST + 32, "hero: the repeat starts after the first delay");
	  CHECK(steps >= 6 && steps <= 9, "hero: then about one step per 120 ms");
	  CHECK(pad_hero_step(&h, 0, 0, 1010) == 0 && pad_hero_step(&h, 1, 0, 1020) == 1, "hero: letting go and pressing again steps at once");
	  CHECK(pad_hero_step(&h, 1, 1, 1030) == 1, "hero: a new direction steps at once");
	  CHECK(pad_hero_step(&h, 1, 1, 1040) == 0, "hero: and does not step twice in a row"); }
	/* 10. kick, quaff and zap */
	{ struct pad_state s; pad_reset(&s, 1);
	  CHECK(pad_key(&s, &K, 'd', 1) == PAD_CMD_KICK && pad_key(&s, &K, 'd', 0) == PAD_NONE, "D alone kicks, its key-up is used up");
	  CHECK(pad_key(&s, &K, 'e', 1) == PAD_CMD_QUAFF && pad_key(&s, &K, 'e', 0) == PAD_NONE, "E quaffs");
	  CHECK(pad_key(&s, &K, 'f', 1) == PAD_CMD_ZAP && pad_key(&s, &K, 'f', 0) == PAD_NONE, "F zaps");
	  CHECK(pad_key(&s, &K, 'n', 1) == PAD_CMD_KICK && pad_key(&s, &K, 'o', 1) == PAD_CMD_QUAFF && pad_key(&s, &K, 'p', 1) == PAD_CMD_ZAP, "player 2: N kicks, O quaffs, P zaps");
	  pad_reset(&s, 1); pad_key(&s, &K, '1', 1);
	  CHECK(pad_key(&s, &K, 'd', 1) == PAD_QUIT, "Start held + D still quits, it does not kick");
	  pad_reset(&s, 1);
	  CHECK(pad_key(&s, &K, 'e', 1) == PAD_CMD_QUAFF && pad_key(&s, &K, 'e', 1) == PAD_NONE, "a repeat of a held command key does nothing");
	  pad_reset(&s, 0);
	  CHECK(pad_key(&s, &K, 'e', 1) == PAD_PASS && pad_key(&s, &K, 'f', 1) == PAD_PASS, "keyboard mode: E and F are the game's keys"); }
	/* 11. Start chords */
	{ struct pad_state s; pad_reset(&s, 1);
	  CHECK(pad_key(&s, &K, 'a', 1) == PAD_LEFT_DOWN && pad_key(&s, &K, 'a', 0) == PAD_LEFT_UP, "no Start: A is still the left button");
	  pad_key(&s, &K, '1', 1);
	  CHECK(pad_key(&s, &K, 'a', 1) == PAD_CMD_PICKUP && pad_key(&s, &K, 'a', 0) == PAD_NONE, "Start + A picks up");
	  CHECK(pad_key(&s, &K, 'b', 1) == PAD_CMD_SEARCH && pad_key(&s, &K, 'b', 0) == PAD_NONE, "Start + B searches");
	  CHECK(pad_key(&s, &K, 'c', 1) == PAD_CMD_APPLY && pad_key(&s, &K, 'c', 0) == PAD_NONE, "Start + C applies");
	  pad_key(&s, &K, '1', 0);
	  CHECK(pad_key(&s, &K, 'c', 1) == PAD_TOGGLE, "Start let go: C switches the mode again");
	  pad_reset(&s, 1); pad_key(&s, &K, '2', 1);
	  CHECK(pad_key(&s, &K, 'k', 1) == PAD_CMD_PICKUP && pad_key(&s, &K, 'l', 1) == PAD_CMD_SEARCH && pad_key(&s, &K, 'm', 1) == PAD_CMD_APPLY, "player 2: Start + K, L, M");
	  /* a button held before Start keeps the meaning it went down with */
	  pad_reset(&s, 1); pad_key(&s, &K, 'a', 1); pad_key(&s, &K, '1', 1);
	  CHECK(pad_key(&s, &K, 'a', 0) == PAD_LEFT_UP, "A held before Start: its key-up is still the left button's"); }
	(void)moved;
	printf(fails ? "PAD UNIT TEST FAILED (%d)\n" : "PAD UNIT TEST OK\n", fails);
	return fails != 0;
}
