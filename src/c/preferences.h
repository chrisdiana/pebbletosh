#pragma once
#include <stdbool.h>
#include <stdint.h>
enum { PREFS_TEAL_FINE, PREFS_TEAL_COARSE, PREFS_CLASSIC_BLUE };
typedef struct {
 uint32_t generation,active_paint_id;
 uint16_t double_ms;
 uint8_t speed,pattern,haptic,trash,theme,ink,brush,editor_dark,editor_mono,time12,mac_wallpaper,editor_font,terminal_font,editor_size,terminal_size,circle_mark;
 bool source_legacy;
 int8_t bank;
} Prefs;
bool prefs_load(Prefs *,char legacy_note[513],uint8_t legacy_paint[3072]);
bool prefs_save(Prefs *);
