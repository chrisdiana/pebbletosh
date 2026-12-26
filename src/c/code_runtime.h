#pragma once
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#define CR_HEAP_SIZE 8192
#define CR_OUTPUT_SIZE 1024
#define CR_GFX_MAX 32
#define CR_GFX_WIDTH 128
#define CR_GFX_HEIGHT 96
#define CR_GFX_TEXT_MAX 23
enum { CR_GFX_CLEAR, CR_GFX_RECT, CR_GFX_CIRCLE, CR_GFX_LINE, CR_GFX_TEXT };
typedef struct {
  uint8_t type, color;
  int16_t x, y, w, h;
  char text[24];
} CRGfxCommand;
typedef struct {
  union { uint64_t align; unsigned char bytes[CR_HEAP_SIZE]; } heap;
  struct js *js;
  char output[CR_OUTPUT_SIZE];
  size_t output_len;
  bool running, error, truncated;
  bool animating, script_done;
  uint8_t command_count;
  uint32_t scene_revision;
  CRGfxCommand commands[CR_GFX_MAX];
} CodeRuntime;
void cr_start(CodeRuntime *, const char *, size_t);
bool cr_step(CodeRuntime *);
void cr_stop(CodeRuntime *);

void cr_continue(CodeRuntime *, const char *, size_t);
