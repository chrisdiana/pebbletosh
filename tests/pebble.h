#include <string.h>
#pragma once
#include <assert.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <time.h>
#include <math.h>
#define PBL_TOUCH 1
#define APP_LOG(...) ((void)0)
#define APP_LOG_LEVEL_DEBUG 0
#define FONT_KEY_GOTHIC_18 "gothic18"
#define FONT_KEY_GOTHIC_24 "gothic24"
#define FONT_KEY_GOTHIC_14 "font"
#define FONT_KEY_GOTHIC_24_BOLD "large"
#define TRIG_MAX_ANGLE 65536
#define TRIG_MAX_RATIO 65535
#define MINUTE_UNIT 2
typedef int TimeUnits;
static int subscribed_tick_units;
static inline void tick_timer_service_subscribe(TimeUnits u,void(*f)(struct tm*,TimeUnits)){(void)f;subscribed_tick_units=u;}
static inline void tick_timer_service_unsubscribe(void){subscribed_tick_units=0;}
static inline int32_t sin_lookup(int32_t a){return (int32_t)lround(sin(a*6.283185307179586/65536)*65535);}
static inline int32_t cos_lookup(int32_t a){return (int32_t)lround(cos(a*6.283185307179586/65536)*65535);}
#define FONT_KEY_GOTHIC_14_BOLD "bold"
#define GColorOxfordBlue 11
#define GColorWhite 1
#define GColorBlack 0
typedef int GColor;
#define GColorLightGray 2
#define GColorDarkGray 3
#define GColorCobaltBlue 4
#define GColorCadetBlue 5
#define GColorGreen 6
#define GColorYellow 7
#define GColorOrange 8
#define GColorRed 9
#define GColorPurple 10
#define GCornerNone 0
#define GTextOverflowModeTrailingEllipsis 0
#define GTextAlignmentLeft 0
#define GTextAlignmentCenter 1
#define GTextAlignmentRight 2
#define BUTTON_ID_UP 0
#define BUTTON_ID_DOWN 1
#define BUTTON_ID_SELECT 2
#define BUTTON_ID_BACK 3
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
#define GPoint(x, y) ((GPoint){x, y})
#define GRect(x, y, w, h) ((GRect){{x, y}, {w, h}})
typedef struct {
} Layer;
typedef struct {
} Window;
typedef struct {
} GContext;
typedef struct {
  bool active;
  void (*callback)(void *);
  void *context;
  uint32_t due_ms;
} AppTimer;
typedef void *ClickRecognizerRef;
typedef struct {
  void (*load)(Window *);
  void (*unload)(Window *);
  void (*disappear)(Window *);
} WindowHandlers;
typedef enum {
  TouchEvent_Touchdown,
  TouchEvent_Liftoff,
  TouchEvent_PositionUpdate
} TouchEventType;
typedef struct {
  TouchEventType type;
  bool non_navigational;
  int16_t x, y;
} TouchEvent;
#ifdef APP_SHARED_STORAGE
extern uint8_t storage[4096][256];extern int lengths[4096];extern int fail_after,writes;extern size_t storage_capacity;
#else
static uint8_t storage[4096][256];static int lengths[4096];static int fail_after=-1,writes;static size_t storage_capacity=1048576;
#endif
static inline size_t persist_get_max_size(void) { return storage_capacity; }
static bool touch_enabled = true;
static uint32_t clock_ms = 1000;
static AppTimer timers[64];
static int timer_count;
static inline bool grect_contains_point(GRect *r, GPoint *p) {
  return p->x >= r->origin.x && p->y >= r->origin.y &&
         p->x < r->origin.x + r->size.w && p->y < r->origin.y + r->size.h;
}
static inline bool persist_exists(int k) {
  return k >= 0 && k < 4096 && lengths[k] > 0;
}
static inline int persist_get_size(int k) {
  return persist_exists(k) ? lengths[k] : -1;
}
static inline int persist_delete(int k) {
  if (k < 0 || k >= 4096)
    return -1;
  lengths[k] = 0;
  return 0;
}
static inline int persist_read_data(int k, void *p, int n) {
  if (lengths[k] != n && !(k>=3500&&k<3509&&lengths[k]>=n))
    return -1;
  __builtin_memcpy(p, storage[k], n);
  return n;
}
static inline int persist_write_data(int k, const void *p, int n) {
  if (fail_after >= 0 && writes++ >= fail_after)
    return -1;
  size_t used = 0;
  for (int i = 0; i < 4096; i++)
    used += lengths[i];
  if (used - lengths[k] + n > storage_capacity)
    return -1;
  __builtin_memcpy(storage[k], p, n);
  lengths[k] = n;
  return n;
}
static int timer_fail_ms=-1;
static inline AppTimer *app_timer_register(int ms, void (*f)(void *), void *c) {
  if(ms==timer_fail_ms){timer_fail_ms=-1;return NULL;}
  AppTimer *t=NULL;
  for(int i=0;i<64;i++)if(!timers[i].active){t=&timers[i];break;}
  assert(t);timer_count++;
  *t = (AppTimer){.active=true,.callback=f,.context=c,.due_ms=clock_ms+(uint32_t)ms};
  return t;
}
static inline void app_timer_cancel(AppTimer *t) { t->active = false; }
static inline void time_ms(time_t *s, uint16_t *m) {
  *s = clock_ms / 1000;
  *m = clock_ms % 1000;
}
static inline int click_recognizer_get_button_id(void *r) {
  return (int)(intptr_t)r;
}
static inline void layer_mark_dirty(Layer *l) { (void)l; }
static inline bool touch_service_is_enabled(void) { return touch_enabled; }
#define NOOP(name, args)                                                       \
  static inline void name args {}
NOOP(graphics_draw_text,
     (GContext * c, const char *s, void *f, GRect r, int o, int a, void *t))
static inline void *fonts_get_system_font(const char *f) { return (void *)f; }
static int color_hits[11];
static inline void graphics_context_set_fill_color(GContext *c, int col) {
  (void)c;
  if (col >= 0 && col < 11)
    color_hits[col]++;
}
static inline void graphics_context_set_stroke_color(GContext *c, int col) {
  (void)c;
  if (col >= 0 && col < 11)
    color_hits[col]++;
}
NOOP(graphics_context_set_text_color, (GContext * c, int col))
static bool check_fill_bounds;
static GRect fill_bounds;
static unsigned fill_calls;
static inline void graphics_fill_rect(GContext*c,GRect r,int radius,int corners) {
  (void)c;(void)radius;(void)corners;
  if(check_fill_bounds) {
    assert(r.origin.x>=fill_bounds.origin.x && r.origin.y>=fill_bounds.origin.y);
    assert(r.origin.x+r.size.w<=fill_bounds.origin.x+fill_bounds.size.w);
    assert(r.origin.y+r.size.h<=fill_bounds.origin.y+fill_bounds.size.h);
    assert(r.size.w>=0&&r.size.h>=0);fill_calls++;
  }
}
NOOP(graphics_draw_rect, (GContext * c, GRect r))
NOOP(graphics_draw_line, (GContext * c, GPoint a, GPoint b))
NOOP(graphics_draw_pixel, (GContext * c, GPoint p))
NOOP(graphics_fill_circle, (GContext * c, GPoint p, int r))
NOOP(vibes_short_pulse, (void))
NOOP(window_stack_pop_all, (bool b))
NOOP(window_set_click_config_provider, (Window * w, void (*f)(void *)))
NOOP(window_single_click_subscribe, (int b, void (*f)(void *, void *)))
NOOP(window_single_repeating_click_subscribe,
     (int b, int ms, void (*f)(void *, void *)))
NOOP(layer_set_update_proc, (Layer * l, void (*f)(Layer *, GContext *)))
NOOP(layer_add_child, (Layer * a, Layer *b))
NOOP(layer_destroy, (Layer * l))
NOOP(window_destroy, (Window * w))
NOOP(window_set_window_handlers, (Window * w, WindowHandlers h))
NOOP(window_set_touch_bridge_disabled, (Window * w, bool b))
NOOP(app_touch_navigation_enable, (bool b))
NOOP(touch_service_subscribe, (void (*f)(const TouchEvent *, void *), void *c))
NOOP(touch_service_unsubscribe, (void))
NOOP(window_stack_push, (Window * w, bool b))
NOOP(app_event_loop, (void))
static inline Window *window_create(void) {
  static Window w;
  return &w;
}
static inline Layer *window_get_root_layer(Window *w) {
  static Layer l;
  (void)w;
  return &l;
}
static inline Layer *layer_create(GRect r) {
  static Layer l;
  (void)r;
  return &l;
}
static inline GRect layer_get_bounds(Layer *l) {
  (void)l;
  return GRect(0, 0, 200, 228);
}

static inline GSize graphics_text_layout_get_content_size(const char *s,
                                                          void *f, GRect r,
                                                          int overflow,
                                                          int align) {
  (void)f;
  (void)r;
  (void)overflow;
  (void)align;
  int w = 0;
  while (*s) {
    w += (*s == 'm' || *s == 'w' || *s == 'W' || *s == 'M') ? 9
         : *s == 'i' || *s == 'l'                           ? 3
                                                            : 6;
    s++;
  }
  int height=14;
  if(f&&!strcmp((const char*)f,FONT_KEY_GOTHIC_18))height=18;
  if(f&&!strcmp((const char*)f,FONT_KEY_GOTHIC_24))height=24;
  return (GSize){(w*height+13)/14, height};
}

#define GColorFromRGB(r,g,b) (192|(((uint8_t)(r)>>6)<<4)|(((uint8_t)(g)>>6)<<2)|((uint8_t)(b)>>6))

#ifndef GCornersAll
#define GCornersAll 15
#endif
