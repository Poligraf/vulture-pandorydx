/* pandorydx: Pandory DX device support: pad as mouse, display log, audio start, profile. */
#ifndef VULTURE_PANDORY_H
#define VULTURE_PANDORY_H
#include "SDL.h"

void vulture_pandory_init(void);                  /* once, after SDL_Init(VIDEO) */
void vulture_pandory_display(SDL_Surface *screen);/* log the display line, once the video mode is set */
int  vulture_pandory_filter(SDL_Event *event);    /* rewrites a cabinet key event into a mouse/escape/quit event; returns 1 if it was changed or used up (event->type 0) */
int  vulture_pandory_open_audio(int freq, Uint16 fmt, int channels, int chunk); /* Mix_OpenAudio with retries; 0 = ok */
extern volatile int vulture_pandory_map_focus;    /* 1 while the map is waiting for a command (set by the event dispatcher) */
void vulture_pandory_refresh_time(Uint32 ms);     /* profile: time spent presenting */
#endif
