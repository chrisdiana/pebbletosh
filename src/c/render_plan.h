#pragma once
#include <pebble.h>
/* index is a position in stack (bottom0); stack entries index frames. */
bool render_window_covered(const GRect *frames,const int *stack,int count,int index,GRect screen);
bool render_desktop_covered(const GRect *frames,const int *stack,int count,GRect screen,int menu_height);
