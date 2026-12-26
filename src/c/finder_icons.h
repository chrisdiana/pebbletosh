#pragma once
#include <pebble.h>
typedef enum {
  FINDER_ICON_FOLDER,
  FINDER_ICON_TEXT,
  FINDER_ICON_JS,
  FINDER_ICON_PAINT,
  FINDER_ICON_CALC,
  FINDER_ICON_NOTES,
  FINDER_ICON_CONTROLS,
  FINDER_ICON_CODE,
  FINDER_ICON_CALENDAR,
  FINDER_ICON_CLOCK,
  FINDER_ICON_TERMINAL
} FinderIconKind;
/* All pixels lie within an 18x18 box at origin. Uses caller stroke/fill colors.
 */
void finder_draw_icon(GContext *ctx, GPoint origin, int kind);
