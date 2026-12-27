#include <assert.h>
#include <pebble.h>
#include <stdio.h>
#include <string.h>
enum { THEME_SYSTEM3, THEME_MACOS9 };
static int theme, speed = 1, pattern, double_ms = 400, theme_scroll;
static bool haptic, time12, theme_chooser;
static uint8_t mac_wallpaper,circle_mark;
static int saves, redraws, buttons, labels;
static GRect mono_text[20];
static int mono_text_count;
static GRect area = {{11, 35}, {154, 154}};
static GRect body(int app) {
  assert(app == 4);
  return area;
}
static int clamp(int x, int low, int high) {
  return x < low ? low : x > high ? high : x;
}
static GPoint center(GRect r) {
  return GPoint(r.origin.x + r.size.w / 2, r.origin.y + r.size.h / 2);
}
static bool inside(GRect r, GPoint p) {
  return p.x >= r.origin.x && p.y >= r.origin.y &&
         p.x < r.origin.x + r.size.w && p.y < r.origin.y + r.size.h;
}
static void redraw(void) { redraws++; }
static void dirty(void) { saves++; }
static void bounds(GRect r) {
  assert(r.origin.x >= area.origin.x && r.origin.y >= area.origin.y &&
         r.origin.x + r.size.w <= area.origin.x + area.size.w &&
         r.origin.y + r.size.h <= area.origin.y + area.size.h);
}
static void button(GContext *c, GRect r, const char *s, bool selected) {
  (void)c;
  (void)s;
  (void)selected;
  bounds(r);
  assert(r.size.h >= 18);
  buttons++;
}
static void text(GContext *c, const char *s, GRect r) {
  (void)c;
  assert(s && *s);
  bounds(r);
  labels++;
  if (theme == THEME_SYSTEM3) {
    assert(mono_text_count < 20);
    mono_text[mono_text_count++] = r;
  }
}
#include "../src/c/control_panel.inc"
static void draw_and_check(void) {
  GContext c;
  buttons = labels = mono_text_count = 0;
  cp_draw(&c);
  assert(buttons == cp_count());
  if (theme == THEME_SYSTEM3) {
    assert(mono_text_count == 15);
    for (int i = 0; i < mono_text_count; i++)
      for (int j = 0; j < i; j++) {
        GRect a = mono_text[i], b = mono_text[j];
        bool overlaps = a.origin.x < b.origin.x + b.size.w &&
                        b.origin.x < a.origin.x + a.size.w &&
                        a.origin.y < b.origin.y + b.size.h &&
                        b.origin.y < a.origin.y + a.size.h;
        assert(!overlaps);
      }
  }

  for (int i = 0; i < cp_count(); i++) {
    GPoint p = cp_target(i);
    bounds(cp_rect(i));
    assert(inside(cp_rect(i), p));
    for (int j = 0; j < cp_count(); j++)
      assert(i == j || !inside(cp_rect(j), p));
  }
}
static void hit(int index) { assert(cp_click(cp_target(index))); }
int main(void) {
  cp_reset();
  assert(cp_count() == 7 && !strcmp(cp_title(), "Control Panel"));
  draw_and_check();
  int initial = saves;
  assert(!cp_click(GPoint(0, 0)) && saves == initial);
  hit(1);
  assert(time12);
  hit(1);
  assert(!time12);
  hit(2);
  assert(pattern == 1);
  hit(2);
  assert(!pattern);
  for (int i = 0; i < 3; i++)
    hit(3);
  assert(speed == 1);
  hit(4);
  assert(double_ms == 600);
  hit(4);
  assert(double_ms == 250);
  hit(4);
  assert(double_ms == 400);
  hit(5);
  assert(haptic);
  hit(6);assert(circle_mark);hit(6);assert(!circle_mark);
  assert(!cp_back());
  theme_chooser = true;
  theme_scroll = 7;
  hit(0);
  assert(theme == THEME_MACOS9 && !theme_chooser && !theme_scroll &&
         cp_page == 0);
  assert(cp_count() == 3 && !strcmp(cp_title(), "Control Panels"));
  draw_and_check();
  assert(labels == 3);
  initial = saves;
  hit(0);
  assert(cp_page == 1 && cp_count() == 6 && !strcmp(cp_title(), "Appearance") &&
         saves == initial);
  draw_and_check();
  for (int i = 0; i < 3; i++) {
    hit(i + 2);
    assert(mac_wallpaper == i);
    draw_and_check();
  }
  hit(5);assert(circle_mark);hit(5);assert(!circle_mark);
  hit(0);
  assert(cp_page == 0);
  hit(1);
  assert(cp_page == 2 && cp_count() == 4 && !strcmp(cp_title(), "Mouse"));
  draw_and_check();
  hit(1);
  assert(speed == 2);
  hit(2);
  assert(double_ms == 600);
  hit(3);
  assert(!haptic);
  assert(cp_back() && cp_page == 0);
  hit(2);
  assert(cp_page == 3 && cp_count() == 2 && !strcmp(cp_title(), "Date & Time"));
  draw_and_check();
  hit(1);
  assert(time12);
  hit(0);
  assert(cp_page == 0);
  hit(0);
  theme_chooser = true;
  theme_scroll = 6;
  hit(1);
  assert(theme == THEME_SYSTEM3 && cp_page == 0 && !theme_chooser &&
         !theme_scroll && mac_wallpaper == 2 && time12);
  draw_and_check();
  assert(cp_target(-1).y == cp_target(0).y &&
         cp_target(999).y == cp_target(6).y);
  assert(redraws > 0 && saves > 0);
  puts("Distinct native control panels: page actions, preference cycles, OS "
       "reset and minimum-size hit bounds passed.");
}
