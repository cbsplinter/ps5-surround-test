/* SPDX-License-Identifier: GPL-3.0-or-later
 * Sound through the PS5's own audio output, with 8 separate channels.
 * (SDL's PS5 sound driver only has 2, so it is not used for sound.) */
#include "audio.h"
#include <pthread.h>
#include <stdatomic.h>
#include <stdint.h>
#include <stdio.h>

#define USER_SYSTEM 0xFF
#define PORT_MAIN 0
#define FORMAT_FLOAT_8CH_STD 7

typedef struct {
  uint16_t output; uint8_t channel, reserved; int16_t volume; uint16_t reroute;
  uint64_t flag, reserved2[2], spare[16];
} PortState;

int sceAudioOutInit(void);
int sceAudioOutOpen(int user, int type, int index, uint32_t len, uint32_t freq, uint32_t format);
int sceAudioOutOutput(int handle, const void *data);
int sceAudioOutGetPortState(int handle, PortState *state);
int sceAudioOutClose(int handle);
int sceKernelDebugOutText(int channel, const char *text);

static int handle = -1;
static pthread_t thread;
static atomic_int run, outputs;

static void *loop(void *arg) {
  /* The PS5 still reads a block after the call returns, so take turns between several. */
  static float block[4][BLOCK * CHANNELS] __attribute__((aligned(64)));
  int last = -1;
  for (unsigned n = 0; atomic_load(&run); n++) {
    float *b = block[n % 4];
    tone_fill(b, BLOCK);
    sceAudioOutOutput(handle, b);        /* waits until the PS5 wants more */
    if (n % 64 == 0) {
      PortState s = {0};
      int rc = sceAudioOutGetPortState(handle, &s);
      int c = rc ? 0 : s.channel;
      if (c != last) {
        char line[120];
        snprintf(line, sizeof line, "speaker test: sound output: rc %x, %d channels, output %x, volume %d\n", (unsigned)rc, c, s.output, s.volume);
        sceKernelDebugOutText(0, line);
      }
      atomic_store(&outputs, last = c);
    }
  }
  return arg;
}

int audio_open(void) {
  sceAudioOutInit();
  handle = sceAudioOutOpen(USER_SYSTEM, PORT_MAIN, 0, BLOCK, RATE, FORMAT_FLOAT_8CH_STD);
  if (handle < 0) return handle;
  atomic_store(&run, 1);
  if (pthread_create(&thread, NULL, loop, NULL)) { sceAudioOutClose(handle); atomic_store(&run, 0); return -1; }
  return 0;
}

void audio_close(void) {
  if (!atomic_exchange(&run, 0)) return;
  pthread_join(thread, NULL);
  sceAudioOutOutput(handle, NULL);       /* let the last block finish */
  sceAudioOutClose(handle);
}

int audio_outputs(void) { return atomic_load(&outputs); }
