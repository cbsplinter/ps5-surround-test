/* SPDX-License-Identifier: GPL-3.0-or-later
 * Sound on a PC. Follows the default output of the system, or the one named at the start.
 * With fewer than 8 speakers it mixes the way the PS5 does: center, side and back go to the
 * nearest speakers there are, and in stereo the subwoofer is silent. */
#include "audio.h"
#include <SDL2/SDL.h>
#include <stdio.h>
#include <string.h>

static const char *chosen;              /* NULL = the default output */
static SDL_AudioDeviceID dev;
static int outputs;
static char name[200];

void audio_choose(const char *device) { chosen = device; }
const char *audio_name(void) { return name; }

static void SDLCALL fill(void *arg, Uint8 *bytes, int len) {
  static float in[BLOCK * CHANNELS];
  float *out = (float *)bytes;
  int ch = (int)(size_t)arg, frames = len / (int)sizeof(float) / ch;
  while (frames > 0) {
    int n = frames < BLOCK ? frames : BLOCK;
    tone_fill(in, n);
    for (int i = 0; i < n; i++, out += ch) {
      const float *s = in + i * CHANNELS;
      if (ch == 8) memcpy(out, s, sizeof(float) * 8);
      else if (ch == 6) {
        memcpy(out, s, sizeof(float) * 4);
        out[4] = s[SL] + s[BL]; out[5] = s[SR] + s[BR];
      } else {
        out[0] = s[FL] + 0.707f * (s[FC] + s[SL] + s[BL]);
        out[1] = s[FR] + 0.707f * (s[FC] + s[SR] + s[BR]);
      }
    }
    frames -= n;
  }
}

/* What is the output now, and how many speakers is it set up for? */
static int look(char *to, size_t size) {
  SDL_AudioSpec s; char *n = NULL; int ch = 0;
  if (chosen) {
    SDL_snprintf(to, size, "%s", chosen);
    for (int i = 0; i < SDL_GetNumAudioDevices(0); i++)
      if (!strcmp(SDL_GetAudioDeviceName(i, 0), chosen) && !SDL_GetAudioDeviceSpec(i, 0, &s)) ch = s.channels;
  } else if (!SDL_GetDefaultAudioInfo(&n, &s, 0)) {
    SDL_snprintf(to, size, "%s", n ? n : "");
    ch = s.channels; SDL_free(n);
  } else to[0] = 0;
  return ch >= 8 ? 8 : ch >= 6 ? 6 : 2;
}

static int start(void) {
  SDL_AudioSpec want = {0};
  outputs = look(name, sizeof name);
  want.freq = RATE; want.format = AUDIO_F32SYS; want.channels = (Uint8)outputs; want.samples = 1024;
  want.callback = fill; want.userdata = (void *)(size_t)outputs;
  dev = SDL_OpenAudioDevice(chosen, 0, &want, NULL, 0);
  if (!dev) return -1;
  SDL_PauseAudioDevice(dev, 0);
  printf("speaker test: %d channels to %s\n", outputs, name); fflush(stdout);
  return 0;
}

int audio_open(void) { return SDL_InitSubSystem(SDL_INIT_AUDIO) ? -1 : start(); }

void audio_close(void) { if (dev) SDL_CloseAudioDevice(dev); dev = 0; }

int audio_outputs(void) {               /* asked for every picture; looks for a change once a second */
  static Uint32 last; char now[sizeof name];
  if (SDL_GetTicks() - last >= 1000) {
    last = SDL_GetTicks();
    if (look(now, sizeof now) != outputs || strcmp(now, name)) { audio_close(); start(); }
  }
  return outputs;
}
