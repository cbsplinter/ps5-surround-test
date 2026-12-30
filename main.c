/* SPDX-License-Identifier: GPL-3.0-or-later
 * Speaker test for the PS5 and the PC: choose a speaker, press Cross, hear 1 second from only that one. */
#include "audio.h"
#include <SDL2/SDL.h>
#include <SDL2/SDL2_gfxPrimitives.h>
#include <SDL2/SDL_ttf.h>
#include <stdio.h>
#include <stdlib.h>

#ifdef __PROSPERO__
#define HERE "PS5"
#define SETTINGS "Settings, Sound, Audio Output"
#define KEYS "D-pad: choose a speaker      Cross: play 1 second      Circle: close"
/* The fonts are in the app's own folder. */
#define REGULAR(size) TTF_OpenFont("/app0/assets/DejaVuSans.ttf", size)
#define BOLD(size) TTF_OpenFont("/app0/assets/DejaVuSans-Bold.ttf", size)
#else
#define HERE "PC"
#define SETTINGS "Windows Settings, System, Sound"
#define KEYS "Arrow keys: choose a speaker      Enter: play 1 second      Esc: close"
/* The fonts are inside the program (fonts.S). */
extern const char font_regular[], font_regular_end[], font_bold[], font_bold_end[];
#define REGULAR(size) TTF_OpenFontRW(SDL_RWFromConstMem(font_regular, (int)(font_regular_end - font_regular)), 1, size)
#define BOLD(size) TTF_OpenFontRW(SDL_RWFromConstMem(font_bold, (int)(font_bold_end - font_bold)), 1, size)
#endif

/* The room from above: the TV at the top, you in the middle. */
typedef struct { const char *name; int x, y, up, down, left, right; } Speaker;
static const Speaker sp[CHANNELS] = {
  [FL]  = {"Front left",   430, 330, FL,  SL, FL,  FC},
  [FC]  = {"Center",       960, 330, FC,  SL, FL,  LFE},
  [LFE] = {"Subwoofer",   1225, 330, LFE, SR, FC,  FR},
  [FR]  = {"Front right", 1490, 330, FR,  SR, LFE, FR},
  [SL]  = {"Side left",    430, 580, FL,  BL, SL,  SR},
  [SR]  = {"Side right",  1490, 580, FR,  BR, SL,  SR},
  [BL]  = {"Back left",    630, 830, SL,  BL, BL,  BR},
  [BR]  = {"Back right",  1290, 830, SR,  BR, BL,  BR},
};

static SDL_Renderer *ren;
static TTF_Font *big, *mid, *small;

static void text(TTF_Font *f, int cx, int cy, SDL_Color c, const char *s) {
  SDL_Surface *t = TTF_RenderUTF8_Blended(f, s, c);
  if (!t) return;
  SDL_Texture *x = SDL_CreateTextureFromSurface(ren, t);
  SDL_Rect r = {cx - t->w / 2, cy - t->h / 2, t->w, t->h};
  SDL_RenderCopy(ren, x, NULL, &r);
  SDL_DestroyTexture(x); SDL_FreeSurface(t);
}

/* Does the PS5 or PC send this speaker its own sound? */
static int separate(int s, int outputs) {
  if (outputs == 2) return s == FL || s == FR;
  if (outputs == 6) return s != BL && s != BR;
  return 1;
}

static void draw(int sel, int error) {
  static const SDL_Color white = {240, 243, 250, 255}, grey = {150, 160, 180, 255}, amber = {255, 196, 87, 255};
  int out = audio_outputs(), on = tone_channel();
  char line[200];

  SDL_SetRenderDrawColor(ren, 13, 17, 28, 255);
  SDL_RenderClear(ren);
  text(big, 960, 80, white, "Speaker test");
#ifndef __PROSPERO__
  if (audio_name()[0]) text(small, 960, 138, grey, audio_name());
#endif
  roundedBoxRGBA(ren, 760, 170, 1160, 190, 8, 70, 80, 105, 255);
  text(small, 960, 214, grey, "TV");
  filledCircleRGBA(ren, 960, 580, 46, 45, 54, 76, 255);
  text(small, 960, 580, grey, "You");

  for (int i = 0; i < CHANNELS; i++) {
    int x = sp[i].x, y = sp[i].y, w = 120, h = 75, own = separate(i, out);
    if (i == sel) {
      roundedBoxRGBA(ren, x - w - 10, y - h - 10, x + w + 10, y + h + 10, 26, 90, 160, 255, 255);
      roundedBoxRGBA(ren, x - w - 5, y - h - 5, x + w + 5, y + h + 5, 22, 13, 17, 28, 255);
    }
    if (i == on) roundedBoxRGBA(ren, x - w, y - h, x + w, y + h, 18, 34, 160, 90, 255);
    else roundedBoxRGBA(ren, x - w, y - h, x + w, y + h, 18, 30, 38, 58, 255);
    text(mid, x, own ? y : y - 14, own || i == on ? white : grey, sp[i].name);
    if (!own) text(small, x, y + 26, i == on ? white : amber, out != 2 ? "goes to side" : i == LFE ? "silent in stereo" : "goes to front");
  }

  if (error) snprintf(line, sizeof line, "The " HERE " refused to open the sound output (0x%08x).", (unsigned)error);
  else if (out == 8) snprintf(line, sizeof line, "The " HERE " is sending 7.1: every speaker gets its own sound.");
  else if (out == 6) snprintf(line, sizeof line, "The " HERE " is sending 5.1: side and back play from the same pair of speakers.");
  else if (out == 2) snprintf(line, sizeof line, "The " HERE " is only sending stereo: sounds come from the front left and right, and the subwoofer stays silent.");
  else snprintf(line, sizeof line, "The " HERE " does not say how many speakers it is set up for.");
  text(small, 960, 948, error || out != 8 ? amber : grey, line);
  if (!error && out == 2) text(small, 960, 984, amber, "To change that: " SETTINGS ".");
  text(small, 960, 1034, grey, KEYS);
  SDL_RenderPresent(ren);
}

#ifdef __PROSPERO__
int sceSystemServiceHideSplashScreen(void);
int sceSystemServiceLoadExec(const char *path, char *const argv[]);
int sceKernelDebugOutText(int channel, const char *text);
void memory_setup(void);      /* native.c */

/* An app may not simply end: it has to ask the PS5 to go back to the home screen. */
static int leave(void) {
  sceSystemServiceLoadExec("exit", NULL);
  for (;;) SDL_Delay(1000);
}
#else
static int leave(void) { return 0; }
#endif

/* Messages go to the PS5's own log. */
static void note(const char *what, const char *detail) {
  char line[300];
  snprintf(line, sizeof line, "speaker test: %s %s\n", what, detail);
#ifdef __PROSPERO__
  sceKernelDebugOutText(0, line);
#else
  fputs(line, stdout); fflush(stdout);
#endif
}

int main(int argc, char *argv[]) {
  SDL_Event e;
  int sel = FL, quit = 0, stick = 0;
#ifdef __PROSPERO__
  (void)argc; (void)argv;
  memory_setup();
#else
  if (argc > 1) audio_choose(argv[1]);
  SDL_SetHint(SDL_HINT_WINDOWS_DPI_AWARENESS, "permonitorv2");
#endif

  if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMECONTROLLER) || TTF_Init()) { note("start failed:", SDL_GetError()); return leave(); }
#ifdef __PROSPERO__
  SDL_Window *win = SDL_CreateWindow("Speaker test", 0, 0, 1920, 1080, 0);
  ren = win ? SDL_CreateRenderer(win, -1, SDL_RENDERER_SOFTWARE) : NULL;
#else
  /* A window of about two thirds of the screen; the picture grows and shrinks with it. */
  SDL_Rect screen = {0, 0, 1920, 1080};
  SDL_GetDisplayUsableBounds(0, &screen);
  int width = screen.w * 2 / 3;
  if (width * 9 / 16 > screen.h * 9 / 10) width = screen.h * 9 / 10 * 16 / 9;
  SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "linear");
  SDL_Window *win = SDL_CreateWindow("Speaker test", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, width, width * 9 / 16, SDL_WINDOW_RESIZABLE);
  ren = win ? SDL_CreateRenderer(win, -1, SDL_RENDERER_PRESENTVSYNC) : NULL;
  if (ren) SDL_RenderSetLogicalSize(ren, 1920, 1080);
#endif
  big = BOLD(52); mid = BOLD(30); small = REGULAR(26);
  if (!ren || !big || !mid || !small) { note("screen failed:", SDL_GetError()); return leave(); }

#ifdef __PROSPERO__
  sceSystemServiceHideSplashScreen();
#endif
  int error = audio_open();
  note("started", error ? "without sound" : "");

  while (!quit) {
    while (SDL_PollEvent(&e)) {
      int b = -1;
      if (e.type == SDL_QUIT) quit = 1;
      else if (e.type == SDL_CONTROLLERDEVICEADDED) SDL_GameControllerOpen(e.cdevice.which);
      else if (e.type == SDL_CONTROLLERBUTTONDOWN) b = e.cbutton.button;
      else if (e.type == SDL_CONTROLLERAXISMOTION && e.caxis.axis <= SDL_CONTROLLER_AXIS_LEFTY) {
        /* One step per push of the left stick; it has to come back before the next. */
        int bit = 1 << e.caxis.axis, v = e.caxis.value, x = e.caxis.axis == SDL_CONTROLLER_AXIS_LEFTX;
        if (v > -8000 && v < 8000) stick &= ~bit;
        else if ((v < -20000 || v > 20000) && !(stick & bit)) {
          stick |= bit;
          b = x ? (v < 0 ? SDL_CONTROLLER_BUTTON_DPAD_LEFT : SDL_CONTROLLER_BUTTON_DPAD_RIGHT)
                : (v < 0 ? SDL_CONTROLLER_BUTTON_DPAD_UP : SDL_CONTROLLER_BUTTON_DPAD_DOWN);
        }
      }
#ifndef __PROSPERO__
      else if (e.type == SDL_KEYDOWN && !e.key.repeat) switch (e.key.keysym.sym) {
        case SDLK_UP:    b = SDL_CONTROLLER_BUTTON_DPAD_UP; break;
        case SDLK_DOWN:  b = SDL_CONTROLLER_BUTTON_DPAD_DOWN; break;
        case SDLK_LEFT:  b = SDL_CONTROLLER_BUTTON_DPAD_LEFT; break;
        case SDLK_RIGHT: b = SDL_CONTROLLER_BUTTON_DPAD_RIGHT; break;
        case SDLK_RETURN: case SDLK_KP_ENTER: case SDLK_SPACE: b = SDL_CONTROLLER_BUTTON_A; break;
        case SDLK_ESCAPE: b = SDL_CONTROLLER_BUTTON_B; break;
      }
      else if (e.type == SDL_MOUSEBUTTONDOWN)
        for (int i = 0; i < CHANNELS; i++)
          if (abs(e.button.x - sp[i].x) <= 120 && abs(e.button.y - sp[i].y) <= 75) { sel = i; b = SDL_CONTROLLER_BUTTON_A; }
#endif
      switch (b) {
        case SDL_CONTROLLER_BUTTON_DPAD_UP:    sel = sp[sel].up; break;
        case SDL_CONTROLLER_BUTTON_DPAD_DOWN:  sel = sp[sel].down; break;
        case SDL_CONTROLLER_BUTTON_DPAD_LEFT:  sel = sp[sel].left; break;
        case SDL_CONTROLLER_BUTTON_DPAD_RIGHT: sel = sp[sel].right; break;
        case SDL_CONTROLLER_BUTTON_A:
          if (!error) { tone_start(sel); note("play", sp[sel].name); }
          break;
        case SDL_CONTROLLER_BUTTON_B:          quit = 1; break;
      }
    }
    draw(sel, error);
    SDL_Delay(10);
  }
  audio_close();
  note("closed", "");
  TTF_Quit(); SDL_Quit();
  return leave();
}
