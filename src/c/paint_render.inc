/* Exact scanline runs after palette/dither resolution. main supplies pixel_get
 * and paint_color. No framebuffer or retained scene data is allocated here. */
#include <string.h>
static bool paint_render_equal(GColor a, GColor b) {
  return memcmp(&a, &b, sizeof(a)) == 0;
}
static void paint_render(GContext *c, const uint8_t *pixels, GRect image,
                         bool mono) {
  if (image.size.w <= 0 || image.size.h <= 0)
    return;
  const GColor white = GColorWhite;
  bool has_white = false;
  /* Without a white pixel, an extra clear could exceed the original6144 calls.
   * Stop at the first white; blank/sparse documents usually stop immediately.
   */
  for (int y = 0; y < 64 && !has_white; y++)
    for (int x = 0; x < 96; x++)
      if (paint_render_equal(paint_color(pixel_get(pixels, x, y), x, y, mono),
                             white)) {
        has_white = true;
        break;
      }
  if (has_white) {
    graphics_context_set_fill_color(c, white);
    graphics_fill_rect(c, image, 0, GCornerNone);
  }
  for (int y = 0; y < 64; y++) {
    int top = y * image.size.h / 64, bottom = (y + 1) * image.size.h / 64;
    if (top == bottom)
      continue;
    int start = 0;
    GColor color = paint_color(pixel_get(pixels, 0, y), 0, y, mono);
    for (int x = 1; x <= 96; x++) {
      GColor next =
          x < 96 ? paint_color(pixel_get(pixels, x, y), x, y, mono) : color;
      if (x < 96 && paint_render_equal(color, next))
        continue;
      if (!has_white || !paint_render_equal(color, white)) {
        int left = start * image.size.w / 96, right = x * image.size.w / 96;
        if (left < right) {
          graphics_context_set_fill_color(c, color);
          graphics_fill_rect(c,
                             GRect(image.origin.x + left, image.origin.y + top,
                                   right - left, bottom - top),
                             0, GCornerNone);
        }
      }
      start = x;
      color = next;
    }
  }
}
