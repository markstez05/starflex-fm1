/* ST@R•FL€X: the synth and its screen (starflex.c), as app.c calls them */
#pragma once
#include "plat.h"
#define SF_POOL PLAT_POOL
#define NBUF 2
#ifndef PLAT_HOST                        /* (the simulator runs a job to its end before it goes on: it cannot follow the voices) */
#define SF_CORE2                         /* the effects on the second core */
#endif
void sf_init(void);
void sf_event(int e, int a, int b);
int sf_get(int w);
int sf_held(int n);
int sf_plays(int n);                    /* the note a key plays: another one in SONG KEY, or while you learn a riff */
unsigned char *sf_user(void);
float *sf_out(int c);
void sf_render(int n);
unsigned short *sf_fb(void);
void sf_draw(void);
short *sf_scope(void);
void sf_uionly(void);
void sf_see(int n, int v, int lv);
void sf_skipboot(int f);
void sf_boot(void);                     /* the boot-up, picture and music, from the next sf_draw */
void sf_bootnow(void);
int sf_bootpos(void);
int sf_job(void);                       /* a loop to keep (1), open (2) or erase (3); its place in the bits above 4 */
int sf_pack(unsigned char *to);
void sf_unpack(const unsigned char *from, int n);
void sf_kept(int slot, int ok);
void sf_gone(int slot);
void sf_used(int slot, int on);
int sf_loop(int w);                     /* the loop, for the tests */
unsigned int sf_lights(int lowest);     /* which of the 27 keys are sounding */
void sf_seed(unsigned int v);           /* noise, to pick the song with */
int sf_song(void);
void sf_setsong(int n);
void sf_bootsync(int f);
void sf_splash(void);                   /* the start-up picture */
int sf_opts(void);                      /* arcade mode, boot song, minutes to wait: to keep */
void sf_setopts(int v);
void sf_shed(void);                     /* one voice fewer: the chip is falling behind */
void sf_cpu(int pct);
void sf_flip(void);                     /* draw the next picture in the other buffer */
void sf_fps(int n);                     /* pictures a second, for the GLO page */
void sf_fps(int n);                     /* pictures a second, for the GLO page */
int sf_cap(void);
enum { SF_KEY, SF_KNOB, SF_BTN, SF_LOAD, SF_VOL, SF_SETP, SF_USER, SF_PRESS };
