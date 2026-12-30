/* SPDX-License-Identifier: GPL-3.0-or-later
 * Two functions the text library asks for that a normal PS5 app does not get from the system. */
char *nl_langinfo(int item);
int ___mb_cur_max(void);

char *nl_langinfo(int item) { (void)item; return (char *)"UTF-8"; }
int ___mb_cur_max(void) { return 4; }

#include <stddef.h>
#include <string.h>
#include <strings.h>
char *strcasestr(const char *text, const char *find);
char *strcasestr(const char *text, const char *find) {
  size_t n = strlen(find);
  for (;; text++) {
    if (!strncasecmp(text, find, n)) return (char *)text;
    if (!*text) return NULL;
  }
}

/* SDL also looks for a keyboard, but a normal app is started without those system parts.
 * This app has no use for one, so answer "not there" and "no dialog open". */
int sceKeyboardInit(void);
int sceKeyboardOpen(int user, int type, int index, const void *param);
int sceKeyboardReadState(int handle, void *state);
int sceKeyboardClose(int handle);
int sceImeDialogInit(const void *param, const void *extra);
int sceImeDialogGetStatus(void);
int sceImeDialogGetResult(void *result);
int sceImeDialogTerm(void);

int sceKeyboardInit(void) { return -1; }
int sceKeyboardOpen(int user, int type, int index, const void *param) { (void)user; (void)type; (void)index; (void)param; return -1; }
int sceKeyboardReadState(int handle, void *state) { (void)handle; (void)state; return -1; }
int sceKeyboardClose(int handle) { (void)handle; return -1; }
int sceImeDialogInit(const void *param, const void *extra) { (void)param; (void)extra; return -1; }
int sceImeDialogGetStatus(void) { return 0; }
int sceImeDialogGetResult(void *result) { (void)result; return -1; }
int sceImeDialogTerm(void) { return -1; }

/* A normal app gets a small memory pool (about 20 MB), too little for the picture.
 * Large blocks therefore come straight from the system. Every block starts with its size. */
#include <stdlib.h>
#include <sys/mman.h>
#include <SDL2/SDL.h>
#define HEAD 64                 /* keeps the alignment SDL expects */
#define LARGE (256 * 1024)

static void *mem_alloc(size_t n) {
  if (n > (size_t)-1 - HEAD) return NULL;
  size_t *p;
  if (n < LARGE) p = malloc(n + HEAD);
  else if ((p = mmap(NULL, n + HEAD, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANON, -1, 0)) == MAP_FAILED) p = NULL;
  if (!p) return NULL;
  *p = n;
  return (char *)p + HEAD;
}
static void mem_free(void *b) {
  if (!b) return;
  size_t *p = (size_t *)((char *)b - HEAD);
  if (*p < LARGE) free(p); else munmap(p, *p + HEAD);
}
static void *mem_calloc(size_t a, size_t b) {
  if (b && a > (size_t)-1 / b) return NULL;
  void *p = mem_alloc(a * b);
  return p ? memset(p, 0, a * b) : NULL;
}
static void *mem_realloc(void *b, size_t n) {
  if (!b) return mem_alloc(n);
  size_t old = *(size_t *)((char *)b - HEAD);
  void *p = mem_alloc(n);
  if (p) { memcpy(p, b, old < n ? old : n); mem_free(b); }
  return p;
}
void memory_setup(void);
void memory_setup(void) { SDL_SetMemoryFunctions(mem_alloc, mem_calloc, mem_realloc, mem_free); }
