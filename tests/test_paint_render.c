/* Software-raster equivalence against the original6144-rectangle renderer. */
#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#ifdef PAINT_TEST_INT_COLOR
typedef int GColor;
#define COLOR(n) (n)
static uint8_t color_byte(GColor c) { return (uint8_t)c; }
#else
typedef struct {
  uint8_t argb;
} GColor;
#define COLOR(n) ((GColor){n})
static uint8_t color_byte(GColor c) { return c.argb; }
#endif
#define GColorWhite COLOR(255)
#define GColorBlack COLOR(192)
#define GColorLightGray COLOR(234)
#define GColorDarkGray COLOR(213)
#define GColorRed COLOR(240)
#define GColorOrange COLOR(248)
#define GColorYellow COLOR(252)
#define GColorGreen COLOR(204)
#define GColorCobaltBlue COLOR(195)
#define GColorPurple COLOR(243)
#define GCornerNone 0
typedef struct {
  int16_t x, y;
} GPoint;
typedef struct {
  int16_t w, h;
} GSize;
typedef struct {
  GPoint origin;
  GSize size;
} GRect;
#define GRect(x, y, w, h) ((GRect){{x, y}, {w, h}})
typedef struct {
  GColor fill;
  uint32_t calls;
} GContext;
static uint8_t expected[160][220], actual[160][220];
static uint8_t (*raster)[220];
static GRect viewport;
static void graphics_context_set_fill_color(GContext *c, GColor color) {
  c->fill = color;
}
static void graphics_fill_rect(GContext *c, GRect r, int radius, int corners) {
  assert(!radius && !corners);
  assert(r.origin.x >= viewport.origin.x && r.origin.y >= viewport.origin.y &&
         r.origin.x + r.size.w <= viewport.origin.x + viewport.size.w &&
         r.origin.y + r.size.h <= viewport.origin.y + viewport.size.h);
  assert(r.size.w > 0 && r.size.h > 0);
  c->calls++;
  for (int y = r.origin.y; y < r.origin.y + r.size.h; y++)
    for (int x = r.origin.x; x < r.origin.x + r.size.w; x++)
      raster[y][x] = color_byte(c->fill);
}
static uint8_t pixel_get(const uint8_t *p, int x, int y) {
  int i = y * 96 + x;
  return (p[i / 2] >> ((i & 1) * 4)) & 15;
}
static void pixel_set(uint8_t *p, int x, int y, int value) {
  int i = y * 96 + x, shift = (i & 1) * 4;
  p[i / 2] = (uint8_t)((p[i / 2] & ~(15 << shift)) | (value << shift));
}
static GColor paint_color(uint8_t index, int x, int y, bool mono) {
  static const bool dark[11] = {false, true,  false, true, true, true,
                                false, false, false, true, true};
  if (index >= 11)
    index = 0;
  if (mono)
    return dark[index] ? GColorBlack : GColorWhite;
  bool alt = (x + y) & 1;
  switch (index) {
  case 1:
    return GColorBlack;
  case 2:
    return alt ? GColorWhite : GColorLightGray;
  case 3:
    return alt ? GColorLightGray : GColorDarkGray;
  case 4:
    return alt ? GColorDarkGray : GColorBlack;
  case 5:
    return GColorRed;
  case 6:
    return GColorOrange;
  case 7:
    return GColorYellow;
  case 8:
    return GColorGreen;
  case 9:
    return GColorCobaltBlue;
  case 10:
    return GColorPurple;
  default:
    return GColorWhite;
  }
}
#include "../src/c/paint_render.inc"
static uint32_t compare(const uint8_t *p, int width, int height, bool mono) {
  viewport = GRect(7, 9, width, height);
  memset(expected, 85, sizeof expected);
  memset(actual, 85, sizeof actual);
  GContext old = {0}, runs = {0};
  raster = expected;
  for (int y = 0; y < 64; y++)
    for (int x = 0; x < 96; x++) {
      int left = x * width / 96, right = (x + 1) * width / 96,
          top = y * height / 64, bottom = (y + 1) * height / 64;
      graphics_context_set_fill_color(
          &old, paint_color(pixel_get(p, x, y), x, y, mono));
      graphics_fill_rect(
          &old, GRect(7 + left, 9 + top, right - left, bottom - top), 0, 0);
    }
  raster = actual;
  paint_render(&runs, p, viewport, mono);
  assert(old.calls == 6144 && runs.calls <= old.calls);
  assert(!memcmp(expected, actual, sizeof expected));
  return runs.calls;
}
int main(void) {
  static uint8_t pixels[3072];
  static const int sizes[][2] = {{96, 64}, {97, 65}, {150, 100}, {180, 120}};
  for (int mono = 0; mono < 2; mono++)
    for (unsigned scale = 0; scale < 4; scale++) {
      int w = sizes[scale][0], h = sizes[scale][1];
      memset(pixels, 0, sizeof pixels);
      assert(compare(pixels, w, h, mono) == 1);
      for (int ink = 0; ink < 11; ink++) {
        memset(pixels, ink | (ink << 4), sizeof pixels);
        compare(pixels, w, h, mono);
      }
      memset(pixels, 0, sizeof pixels);
      for (int y = 10; y < 20; y++)
        for (int x = 20; x < 24; x++)
          pixel_set(pixels, x, y, 1);
      uint32_t sparse = compare(pixels, w, h, mono);
      assert(sparse == 11);
      uint32_t state = 0x12345678;
      for (unsigned i = 0; i < sizeof pixels; i++) {
        state = state * 1664525 + 1013904223;
        pixels[i] = (uint8_t)(state >> 24);
      }
      uint32_t noise = compare(pixels, w, h, mono);
      for (int y = 0; y < 64; y++)
        for (int x = 0; x < 96; x++)
          pixel_set(pixels, x, y, (x + y) % 2 ? 1 : 5);
      uint32_t worst = compare(pixels, w, h, mono);
      if (!mono)
        assert(worst == 6144);
      pixel_set(pixels, 0, 0, 0);
      compare(pixels, w, h, mono);
      if (w == 180)
        printf("Paint RLE %s: blank1 sparse%u noise%u worst%u fills "
               "(original6144).\n",
               mono ? "mono" : "color", sparse, noise, worst);
    }
  puts("Exact Paint RLE raster equivalence, dithering, fractional scaling, "
       "bounds and fill budgets passed.");
}
