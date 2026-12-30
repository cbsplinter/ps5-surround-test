/* SPDX-License-Identifier: GPL-3.0-or-later */
#pragma once
/* Channel order of the PS5's 8-channel "standard" sound format (the WAV order). */
enum { FL, FR, FC, LFE, BL, BR, SL, SR, CHANNELS };
#define RATE 48000
#define BLOCK 256

/* Fills one block of 8-channel sound. Silent except for the speaker being tested. */
void tone_start(int channel);            /* 1 second on this speaker only */
int  tone_channel(void);                 /* the speaker that sounds now, or -1 */
void tone_fill(float *out, int frames);

int  audio_open(void);                   /* 0 = fine, otherwise the PS5's error code */
void audio_close(void);
int  audio_outputs(void);                /* channels the PS5 sends out: 2, 6, 8; 0 = unknown */

/* PC only (audio_pc.c) */
void audio_choose(const char *device);
const char *audio_name(void);
