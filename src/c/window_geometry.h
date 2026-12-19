#pragma once
#include <pebble.h>
GSize wg_minimum(int app);
GRect wg_resize(int app,GRect frame,int width,int height);
GRect wg_close(GRect frame);
GRect wg_zoom(GRect frame);
GRect wg_grip(GRect frame);
GRect wg_maximize(void);
GRect wg_scrollbar(GRect viewport);
GRect wg_thumb(GRect bar,int total,int visible,int offset);
int wg_scroll_offset(GRect bar,int total,int visible,int mouse_y);
