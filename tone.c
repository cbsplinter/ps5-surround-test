/* SPDX-License-Identifier: GPL-3.0-or-later
 * The test sound: 1 second of soft pink noise, which the ear can place well.
 * The subwoofer only plays deep sound, so it gets a 50 Hz hum instead. */
#include "audio.h"
#include <math.h>
#include <stdatomic.h>
#include <stdint.h>
#include <string.h>

#define FADE (RATE / 100)                /* 10 ms, so it starts and stops without a click */
static atomic_int wanted = -1, playing = -1;
static int now = -1, pos;
static uint32_t seed = 1;
static float b0, b1, b2;

void tone_start(int channel) { atomic_store(&playing, channel); atomic_store(&wanted, channel); }
int tone_channel(void) { return atomic_load(&playing); }

static float pink(void) {
  seed ^= seed << 13; seed ^= seed >> 17; seed ^= seed << 5;
  float w = (float)(int32_t)seed / 2147483648.0f;
  b0 = 0.99765f * b0 + w * 0.0990460f;
  b1 = 0.96300f * b1 + w * 0.2965164f;
  b2 = 0.57000f * b2 + w * 1.0526913f;
  return (b0 + b1 + b2 + w * 0.1848f) * 0.06f;
}

void tone_fill(float *out, int frames) {
  int next = atomic_exchange(&wanted, -1);
  if (next >= 0) { now = next; pos = 0; }
  memset(out, 0, sizeof(float) * frames * CHANNELS);
  for (int i = 0; i < frames && now >= 0; i++) {
    float gain = 1.0f;
    if (pos < FADE) gain = (float)pos / FADE;
    else if (pos > RATE - FADE) gain = (float)(RATE - pos) / FADE;
    float s = now == LFE ? 0.25f * sinf(2 * (float)M_PI * 50 * pos / RATE) : pink();
    if (s > 0.9f) s = 0.9f; else if (s < -0.9f) s = -0.9f;
    out[i * CHANNELS + now] = s * gain;
    if (++pos >= RATE) {
      int was = now; now = -1;
      if (atomic_load(&wanted) < 0) atomic_compare_exchange_strong(&playing, &was, -1);
    }
  }
}
