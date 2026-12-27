#include "window_geometry.h"
#include "preferences.h"
#include "alarms.h"
#include "world_time.h"
#include "text_edit.h"
#include "calendar.h"
#include "code_runtime.h"
#include "editor_themes.h"
#include "file_transfer.h"
#include "finder_icons.h"
#include "syntax.h"
#include "syntax_cache.h"
#include "render_plan.h"
#include "text_fs.h"
#include "terminal.h"
#include <ctype.h>
#include <pebble.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define N 9
#define MENU_APPS 8
static const uint8_t menu_apps[MENU_APPS]={1,2,3,4,5,8,6,7};
static Window *window;
static Layer *canvas;
static const char *names[] = {"System Disk", "Calculator",    "Note Pad",
                              "Paint",       "Control Panel", "Code Editor", "Calendar", "Clock", "Terminal"};
static GRect frames[N];
static int stack[N], count, menu = -1, folder, selection = -1, focus;
static int desktop_selection = -1;
static uint32_t directory_id, active_paint_id;
static bool paint_dirty;
static TextEditMemory text_edit;
static Prefs preferences;
static uint32_t active_paint_revision;
static GPoint mouse = {100, 110};
static char note[TF_CONTENT_MAX + 1], number[24] = "0", message[180];
static TextFS documents;
static bool documents_ready, documents_dirty, document_dirty, documents_loading,
    documents_initialized;
static uint32_t active_file_id, active_file_revision, pending_file_id;
static int text_view = 2, finder_scroll;
static bool theme_chooser;
static int theme_scroll;
static uint8_t editor_mono;
static uint8_t editor_typeface, terminal_typeface = 1;
static uint8_t editor_size, terminal_size;
static uint8_t circle_mark;
static uint8_t editor_dark; /* palette index, preserving legacy 0/1 */
static bool code_output_view;
static CodeRuntime code_runtime;
static Terminal terminal;
static AppTimer *terminal_timer;
static bool terminal_dispatching;
static void terminal_cancel(void);
static GRect terminal_tool(int);
static void terminal_send(void);
static SyntaxCache syntax_cache;
static uint32_t note_generation;
#ifndef PBL_SDK_3
static unsigned syntax_relex_count,note_borrow_violations,perf_draw_apps,perf_wallpapers,perf_desktop_items;
#endif
static void note_changed(void);

static AppTimer *code_timer;
static int output_scroll;
static bool code_stopped;
static int name_dialog; /* 1 new text, 2 new JS, 3 rename */
static char filename[TF_NAME_MAX + 1];
static int filename_caret;
static void editor_stop(void);
static bool flush_document(void);
/* Built-in text lives in resources to preserve the watch's working RAM. */
static size_t load_builtin(unsigned which,char *out,size_t cap){
#if defined(PBL_SDK_3)
 static const uint32_t ids[]={RESOURCE_ID_DEMO_BOUNCE,RESOURCE_ID_DEMO_HELLO,RESOURCE_ID_WELCOME_TEXT};
 return resource_load_byte_range(resource_get_handle(ids[which]),0,(uint8_t*)out,cap);
#else
 static const char *paths[]={"resources/data/demo-bounce.js","resources/data/demo-hello.js","resources/data/welcome.txt"};
 FILE *f=fopen(paths[which],"rb");if(!f)return 0;
 size_t n=fread(out,1,cap,f);fclose(f);return n;
#endif
}
static TFResult create_builtin(bool graphics,uint32_t *id){
 char source[512];size_t n=load_builtin(graphics?0:1,source,sizeof source);
 if(!n||n>=sizeof source)return TF_IO;
 return tf_create(&documents,graphics?"Bounce.js":"Hello.js",source,n,id);
}
static void documents_init(void);

static int caret, scroll;
static bool keyboard, shift, symbols, symbols_extra, erase, haptic;
static int speed = 1, pattern, double_ms = 400, confirm_action;
typedef enum { THEME_SYSTEM3, THEME_MACOS9 } DesktopTheme;
static DesktopTheme theme = THEME_SYSTEM3;
static uint8_t trash;
#define PAINT_WIDTH 96
#define PAINT_HEIGHT 64
#define PAINT_BYTES (PAINT_WIDTH * PAINT_HEIGHT / 2)
#define PALETTE_COUNT 11
static uint8_t paint[PAINT_BYTES], undo[PAINT_BYTES];
static uint8_t ink = 1, brush_size = 1;
static const uint8_t brush_sizes[] = {1, 2, 3, 5};
static bool valid_brush(uint8_t size) {
  return size == 1 || size == 2 || size == 3 || size == 5;
}
static const char *ink_names[PALETTE_COUNT] = {
    "White",  "Black",  "Light gray", "Gray", "Dark gray", "Red",
    "Orange", "Yellow", "Green",      "Blue", "Purple"};
static uint8_t pixel_get(const uint8_t *pixels, int x, int y) {
  int i = y * PAINT_WIDTH + x;
  return (pixels[i / 2] >> ((i & 1) * 4)) & 15;
}
static void pixel_set(uint8_t *pixels, int x, int y, uint8_t value) {
  int i = y * PAINT_WIDTH + x, shift = (i & 1) * 4;
  pixels[i / 2] = (pixels[i / 2] & ~(15 << shift)) | ((value & 15) << shift);
}
static GColor paint_color(uint8_t index, int x, int y, bool monochrome) {
  static const bool dark[PALETTE_COUNT] = {
      false, true, false, true, true, true, false, false, false, true, true};
  if (index >= PALETTE_COUNT)
    index = 0;
  if (monochrome)
    return dark[index] ? GColorBlack : GColorWhite;
  bool alternate = (x + y) & 1;
  switch (index) {
  case 1:
    return GColorBlack;
  /* Emery has only two native intermediate grays; ordered dithering gives
     three distinct neutral shades without reducing canvas resolution. */
  case 2:
    return alternate ? GColorWhite : GColorLightGray;
  case 3:
    return alternate ? GColorLightGray : GColorDarkGray;
  case 4:
    return alternate ? GColorDarkGray : GColorBlack;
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
static bool undo_valid;
static void undo_paint(void) {
  if (!undo_valid)
    return;
  paint_dirty=true;
  for (unsigned i = 0; i < sizeof(paint); i++) {
    uint8_t p = paint[i];
    paint[i] = undo[i];
    undo[i] = p;
  }
}

static int op;
static int64_t accumulator;
static bool fresh = true;
static bool contact, moved, held, painting_contact, paint_armed;
static bool about_dialog,time12;
static uint8_t mac_wallpaper;
#include "time_format.h"
#ifndef APP_VERSION
#define APP_VERSION "2.6.0"
#endif
static GPoint last, start, anchor;
static int dragging = -1,title_drag_candidate=-1;
static AppTimer *hold_timer, *save_timer;
static uint32_t last_click;
static bool last_click_valid,paint_pen_down,paint_candidate;
static AppTimer *tap_timer;
static int tap_zoom_app=-1,tap_resize_app=-1,tap_title_app=-1;
static uint32_t paint_candidate_id;
static bool saver_active,saver_consuming;
static AppTimer *saver_timer;
static void saver_stop(void);
static void saver_start(void);
static bool paint_gesture_allowed(void),window_gesture_allowed(void);
static void window_mode_cancel(void);
static void tap_cancel(void){if(tap_timer)app_timer_cancel(tap_timer);tap_timer=NULL;last_click_valid=false;tap_zoom_app=tap_resize_app=tap_title_app=-1;}
static void tap_expire(void *unused){(void)unused;tap_timer=NULL;last_click_valid=false;tap_zoom_app=tap_resize_app=tap_title_app=-1;paint_candidate=false;}
static void title_drag_cancel(void){if(title_drag_candidate>=0||dragging>=0){title_drag_candidate=dragging=-1;if(contact)held=true;}}
static void paint_candidate_cancel(void){paint_candidate=false;}
static void paint_mode_reset(void){paint_candidate=false;paint_pen_down=false;painting_contact=false;tap_cancel();}

static GPoint click_point;
static int clamp(int x, int a, int b) { return x < a ? a : x > b ? b : x; }
static void redraw(void) {
  if (canvas)
    layer_mark_dirty(canvas);
}
static uint32_t ms(void) {
  time_t s;
  uint16_t m;
  time_ms(&s, &m);
  return (uint32_t)s * 1000 + m;
}
static bool inside(GRect r, GPoint p) { return grect_contains_point(&r, &p); }
static uint32_t checksum(const uint8_t *p, int n) {
  uint32_t h = 2166136261u;
  while (n--)
    h = (h ^ *p++) * 16777619u;
  return h;
}
static TextFile *file_by_id(uint32_t id) { return tf_by_id(&documents,id); }
static const TextFile *document_at(int ordinal) {
  for(int i=0;i<TF_MAX_FILES;i++) if(documents.files[i].id && ((folder==3)?(documents.files[i].flags&TF_FLAG_TRASH)!=0:!(documents.files[i].flags&TF_FLAG_TRASH)&&documents.files[i].parent==directory_id) && ordinal--==0) return &documents.files[i];
  return NULL;
}
static int document_count(void) {
  int n=0;for(int i=0;i<TF_MAX_FILES;i++)n+=documents.files[i].id && ((folder==3)?(documents.files[i].flags&TF_FLAG_TRASH)!=0:!(documents.files[i].flags&TF_FLAG_TRASH)&&documents.files[i].parent==directory_id);return n;
}
static int kind_count(int kind){int n=0;for(int i=0;i<TF_MAX_FILES;i++)n+=documents.files[i].id&&documents.files[i].kind==kind;return n;}
static const TextFile *first_text(void){for(int i=0;i<TF_MAX_FILES;i++)if(documents.files[i].id&&documents.files[i].kind==TF_TEXT&&!(documents.files[i].flags&TF_FLAG_TRASH))return &documents.files[i];return NULL;}
static const char *active_filename(void) {
  TextFile *f = file_by_id(active_file_id);
  return f ? f->name : "No document";
}
static void file_error(TFResult result) {
  snprintf(
      message, sizeof(message),
      "%s.\nCurrent document is kept in memory.\nRetry Save before changing files.",
      tf_result_str(result));
  redraw();
}
static bool flush_document(void) {
  if (documents_loading || !documents_ready)
    return true;
  if (document_dirty) {
    TextFile *f = file_by_id(active_file_id);
    if (!f) {
      file_error(TF_NOT_FOUND);
      return false;
    }
    TFResult result =
        tf_write_id(&documents, f->id, active_file_revision, note, strlen(note));
    if (result != TF_OK) {
      file_error(result);
      return false;
    }
    active_file_revision = f->revision;
    document_dirty = false;
    documents_dirty = true;
  }
  if (documents_dirty) {
    TFResult result = tf_save(&documents);
    if (result != TF_OK) {
      file_error(result);
      return false;
    }
    documents_dirty = false;
  }
  return true;
}
static bool flush_paint(void){
 if(!documents_ready)return !paint_dirty;
 if(!paint_dirty)return flush_document();
 if(!active_paint_id){file_error(TF_NOT_FOUND);return false;}
 TextFile*f=file_by_id(active_paint_id);if(!f||f->kind!=TF_PAINT)return false;
 TFResult r=tf_write_id(&documents,f->id,active_paint_revision,paint,PAINT_BYTES);
 if(r!=TF_OK){file_error(r);return false;}active_paint_revision=f->revision;paint_dirty=false;documents_dirty=true;
 return flush_document();
}
static bool open_painting(uint32_t id){
 paint_mode_reset();
 if(!flush_paint()||!flush_document())return false;
 TextFile*f=file_by_id(id);if(!f||f->kind!=TF_PAINT)return false;
 if(f->flags&TF_FLAG_TRASH){snprintf(message,sizeof(message),"Restore this painting from Trash first.");return false;}
 /* The stopped VM has no resume path; Run recreates it before evaluation.
  * Reuse its inactive arena to avoid a 3KB transient watch-heap allocation. */
 editor_stop();code_runtime.js=NULL;uint8_t*staging=code_runtime.heap.bytes;
 TFResult r=tf_read_bytes(&documents,id,f->revision,0,staging,PAINT_BYTES);
 if(r!=TF_OK){file_error(r);return false;}memcpy(paint,staging,PAINT_BYTES);
 active_paint_id=id;active_paint_revision=f->revision;paint_dirty=false;undo_valid=false;return true;
}
static bool has_trash(void){for(int i=0;i<TF_MAX_FILES;i++)if(documents.files[i].id&&(documents.files[i].flags&TF_FLAG_TRASH))return true;return false;}
static bool select_document(uint32_t id) {
  TextFile*f=file_by_id(id);const char*content=NULL;
  if(id){TFResult r=f&&f->kind==TF_TEXT?tf_content(&documents,id,&content):TF_NOT_FOUND;if(r!=TF_OK){file_error(r);return false;}editor_stop();memcpy(note,content,f->length+1);active_file_id=id;active_file_revision=f->revision;}
  else{editor_stop();note[0]=0;active_file_id=active_file_revision=0;}
  note_changed();
  caret=strlen(note);scroll=0;document_dirty=false;code_output_view=false;
  te_bind(&text_edit,active_file_id,caret);text_edit.selecting=false;return true;
}
static bool open_document(uint32_t id, int app) {
  if (!documents_ready) {
    file_error(TF_CORRUPT);
    return false;
  }
  if (!flush_document())
    return false;
  editor_stop();
  (void)app;
  return select_document(id);
}
static void documents_init(void) {
  documents_initialized = true;
  documents_loading = true;
  documents_ready = false;
  documents_dirty = false;
  document_dirty = false;
  TFResult result = tf_load(&documents);
  if (result == TF_NOT_FOUND) {
    uint32_t first = 0;
    tf_create(&documents, "Note Pad.txt", note, strlen(note), &first);
    uint32_t demo_id;
    create_builtin(false,&demo_id);
    create_builtin(true,&demo_id);
    documents_ready = true;
    documents_dirty = true;
    active_file_id = first;
  } else if (result == TF_OK) {
    documents_ready = true;
    const TextFile *f = NULL;
    if (tf_read(&documents, "Note Pad.txt", &f) != TF_OK)
      f = first_text();
    active_file_id = f ? f->id : 0;
  } else {
    snprintf(message, sizeof(message),
             "Documents could not be loaded.\nExisting saves are "
             "protected.\nLegacy note remains viewable.");
    active_file_id = 0;
  }
  if(documents_ready){
    uint32_t migrated=0;TFResult r=tf_legacy_paint(&documents,paint,(trash&2)!=0,&migrated);
    if(r!=TF_OK){documents_ready=false;file_error(r);}
    else {TextFile*p=file_by_id(active_paint_id);if(!p||p->kind!=TF_PAINT)active_paint_id=migrated;
      p=file_by_id(active_paint_id);if(p){r=tf_read_bytes(&documents,p->id,p->revision,0,paint,PAINT_BYTES);if(r==TF_OK)active_paint_revision=p->revision;else{documents_ready=false;file_error(r);}}
      paint_dirty=false;undo_valid=false;
      select_document(active_file_id);
    }
  }
  documents_loading = false;
  if (documents_ready && documents_dirty)
    flush_document();
}
static void save_now(void *unused) {
 (void)unused;if(save_timer)app_timer_cancel(save_timer);save_timer=NULL;
 if(documents_initialized&&!documents_ready)return;
 if(!flush_document()||!flush_paint())return;
 preferences.speed=speed;preferences.pattern=pattern;preferences.haptic=haptic;preferences.trash=trash;
 preferences.mac_wallpaper=mac_wallpaper;preferences.time12=time12;preferences.theme=theme;preferences.ink=ink;preferences.brush=brush_size;preferences.editor_dark=editor_dark;preferences.editor_mono=editor_mono;preferences.editor_font=editor_typeface;preferences.terminal_font=terminal_typeface;preferences.editor_size=editor_size;preferences.terminal_size=terminal_size;preferences.circle_mark=circle_mark;preferences.double_ms=double_ms;preferences.active_paint_id=active_paint_id;
 if(!prefs_save(&preferences)){snprintf(message,sizeof(message),"Settings save failed.\nRetry Save; documents remain protected.");redraw();}
}
static void save_callback(void *unused) {
  save_timer = NULL;
  save_now(unused);
}
static void dirty(void) {
  if (save_timer)
    app_timer_cancel(save_timer);
  save_timer = app_timer_register(700, save_callback, NULL);
  redraw();
}
static int top(void) { return count ? stack[count - 1] : -1; }
static int calendar_year, calendar_month, today_year, today_month, today_day;
static void report_heap(const char *stage) {
#if defined(PBL_SDK_3)
  APP_LOG(APP_LOG_LEVEL_INFO, "%s free heap: %lu", stage, (unsigned long)heap_bytes_free());
#else
  (void)stage;
#endif
}
static void calendar_refresh(void) {
  time_t now = time(NULL); struct tm *local = localtime(&now);
  today_year = local->tm_year + 1900; today_month = local->tm_mon + 1; today_day = local->tm_mday;
  calendar_year = today_year; calendar_month = today_month;
  report_heap("Calendar");
}
static void minute_tick(struct tm *local, TimeUnits units) {
  (void)units;
  bool day_changed=today_year!=local->tm_year+1900||today_month!=local->tm_mon+1||today_day!=local->tm_mday;
  today_year=local->tm_year+1900;today_month=local->tm_mon+1;today_day=local->tm_mday;
  for(int i=0;i<count;i++) if(stack[i]==7||(day_changed&&stack[i]==6)){redraw();break;}
}
static void raise_app(int a) {
  if (a == 2 || a == 5)
    text_view = a;
  bool changed = top() != a;
  if(changed){title_drag_cancel();paint_mode_reset();window_mode_cancel();}
  if (changed && top() == 5) editor_stop();
  if(changed&&top()==8)terminal_cancel();
  if (a == 6 && changed) calendar_refresh();
  if(a==8&&changed)report_heap("Terminal");
  if (a != 2 && a != 5 && a != 8)
    keyboard = false;
  int j = -1;
  for (int i = 0; i < count; i++)
    if (stack[i] == a)
      j = i;
  if (j >= 0) {
    for (int i = j; i < count - 1; i++)
      stack[i] = stack[i + 1];
    count--;
  }
  stack[count++] = a;
  if (changed)
    focus = 0;
  redraw();
}
static void close_app(void) {
  if(top()==8)terminal_cancel();
  if((top()==2||top()==5)&&!flush_document())return;
  if(top()==3&&!flush_paint())return;
  if(top()==3)paint_mode_reset();
  window_mode_cancel();title_drag_cancel();
  if (top() == 5)
    editor_stop();
  if (count)
    count--;
  keyboard = false;
  save_now(NULL);
  redraw();
}
static void text(GContext *c, const char *s, GRect r) {
  graphics_draw_text(c, s, fonts_get_system_font(FONT_KEY_GOTHIC_14), r,
                     GTextOverflowModeTrailingEllipsis, GTextAlignmentLeft,
                     NULL);
}
static void panel(GContext *c, GRect r, GColor fill, bool bevel) {
  graphics_context_set_fill_color(c, fill);
  graphics_fill_rect(c, r, 0, GCornerNone);
  graphics_context_set_stroke_color(c, GColorBlack);
  graphics_draw_rect(c, r);
  if (theme == THEME_MACOS9 && bevel && r.size.w > 4 && r.size.h > 4) {
    int x = r.origin.x, y = r.origin.y, right = x + r.size.w - 2,
        bottom = y + r.size.h - 2;
    graphics_context_set_stroke_color(c, GColorWhite);
    graphics_draw_line(c, GPoint(x + 1, y + 1), GPoint(right, y + 1));
    graphics_draw_line(c, GPoint(x + 1, y + 1), GPoint(x + 1, bottom));
    graphics_context_set_stroke_color(c, GColorDarkGray);
    graphics_draw_line(c, GPoint(x + 2, bottom), GPoint(right, bottom));
    graphics_draw_line(c, GPoint(right, y + 2), GPoint(right, bottom));
    graphics_context_set_stroke_color(c, GColorBlack);
  }
}
static void box(GContext *c, GRect r, const char *s) {
  panel(c, r, theme == THEME_MACOS9 ? GColorLightGray : GColorWhite, true);
  text(c, s, GRect(r.origin.x + 3, r.origin.y - 1, r.size.w - 4, r.size.h));
}
static void document_box(GContext *c, GRect r, const char *s) {
  panel(c, r, GColorWhite, false);
  text(c, s, GRect(r.origin.x + 3, r.origin.y - 1, r.size.w - 4, r.size.h));
}
static const char *keys = "789/456*123-0.=+C~";
static GRect body(int a) {
  GRect r = frames[a];
  r.origin.x += 4;
  r.origin.y += 20;
  r.size.w -= 8;
  r.size.h -= 24;
  return r;
}
static GRect default_frame(int a) {
  switch (a) {
  case 0:
    return GRect(5, 28, 188, 178);
  case 1:
    return GRect(19, 30, 162, 184);
  case 2:
    return GRect(3, 24, 194, 200);
  case 3:
    return GRect(2, 20, 194, 204);
  case 5: case 8:
    return GRect(3, 24, 194, 200);
  case 6:
    return GRect(6, 24, 188, 198);
  case 7:
    return GRect(10, 24, 180, 198);
  default:
    return GRect(12, 28, 176, 180);
  }
}
static GPoint center(GRect r) {
  return GPoint(r.origin.x + r.size.w / 2, r.origin.y + r.size.h / 2);
}
static GRect paint_tool(int i){GRect b=body(3);int x=i*b.size.w/5,right=(i+1)*b.size.w/5;return GRect(b.origin.x+x,b.origin.y,right-x-2,18);}
static GRect paint_canvas(void){GRect b=body(3);int w=b.size.w-4;if(w>182)w=182;int h=(w-2)*64/96+2,maxh=b.size.h-58;if(maxh>122)maxh=122;if(h>maxh){h=maxh;w=(h-2)*96/64+2;}return GRect(b.origin.x+(b.size.w-w)/2,b.origin.y+39,w,h);}
static GRect paint_image(void) {
  GRect r = paint_canvas();
  return GRect(r.origin.x + 1, r.origin.y + 1, r.size.w - 2, r.size.h - 2);
}
static GRect paint_swatch(int i){GRect b=body(3);int x=theme==THEME_SYSTEM3?i*17:i*b.size.w/PALETTE_COUNT,right=theme==THEME_SYSTEM3?x+17:(i+1)*b.size.w/PALETTE_COUNT;return GRect(b.origin.x+x,b.origin.y+21,right-x-1,15);}
static GPoint paint_point(int x, int y) {
  GRect r = paint_image();
  return GPoint(r.origin.x + (2 * x + 1) * r.size.w / (2 * PAINT_WIDTH),
                r.origin.y + (2 * y + 1) * r.size.h / (2 * PAINT_HEIGHT));
}
static GRect calc_display(void) {
  GRect b = body(1);
  return GRect(b.origin.x, b.origin.y, b.size.w, 24);
}
static GRect calc_key(int i) {
  GRect b = body(1);
  int w = (b.size.w - 9) / 4;
  return GRect(b.origin.x + (i % 4) * (w + 3), b.origin.y + 30 + (i / 4) * 25,
               w, 23);
}
static GRect control_row(int i) {
  GRect b = body(4);
  return GRect(b.origin.x, b.origin.y + 4 + i * 25, b.size.w, 23);
}
static GRect finder_row(int i) {
  GRect b = body(0);
  return GRect(b.origin.x, b.origin.y + 24 + i * 26, b.size.w - 12, 24);
}
#define KEYBOARD_TOP 156
#define KEYBOARD_ROW_HEIGHT 18
#define KEYBOARD_KEYS 37
static GRect keyboard_panel(void) {
  return GRect(0, KEYBOARD_TOP, 200, 228 - KEYBOARD_TOP);
}
static GRect keyboard_key(int i) {
  if (i < 30)
    return GRect((i % 10) * 20, KEYBOARD_TOP + (i / 10) * KEYBOARD_ROW_HEIGHT, 20, KEYBOARD_ROW_HEIGHT);
  static const uint8_t x[] = {0, 29, 55, 89, 116, 142, 173},
                       w[] = {29, 26, 34, 27, 26, 31, 27};
  return GRect(x[i - 30], KEYBOARD_TOP + 3 * KEYBOARD_ROW_HEIGHT, w[i - 30], KEYBOARD_ROW_HEIGHT);
}
static int keyboard_hit(GPoint p) {
  for (int i = 0; i < KEYBOARD_KEYS; i++)
    if (inside(keyboard_key(i), p))
      return i;
  return -1;
}
static GRect note_tool(int i) {
  GRect b = body(2);
  return i == 0 ? GRect(b.origin.x, b.origin.y, 32, 18)
                : GRect(b.origin.x + b.size.w - 42 + (i - 1) * 22, b.origin.y,
                        20, 18);
}
static GRect note_area(void) {
  GRect b = body(text_view);
  int y = b.origin.y + 20, bottom = b.origin.y + b.size.h - 2;
  if (keyboard && bottom > KEYBOARD_TOP - 3)
    bottom = KEYBOARD_TOP - 3;
  return GRect(b.origin.x + 2, y, b.size.w - 14, bottom > y ? bottom - y : 0);
}
/* Font handles are shared between apps; size selection is per app. */
static const uint8_t content_sizes[2][3] = {{14,18,24},{12,14,18}};
#if defined(PBL_SDK_3)
static GFont mono_fonts[3];
#endif
static int content_pixels(int mono, int size) { return content_sizes[!!mono][size]; }
static int content_height(int mono, int size) { return content_pixels(mono,size)+(mono?2:0); }
static void *content_font(int mono, int size) {
  static const char *gothic[] = {FONT_KEY_GOTHIC_14,FONT_KEY_GOTHIC_18,FONT_KEY_GOTHIC_24};
  if (!mono) return fonts_get_system_font(gothic[size]);
#if defined(PBL_SDK_3)
  static const uint32_t ids[] = {RESOURCE_ID_TERMINAL_MONO_12,RESOURCE_ID_TERMINAL_MONO_14,RESOURCE_ID_TERMINAL_MONO_18};
  if (!mono_fonts[size]) {
    mono_fonts[size] = fonts_load_custom_font(resource_get_handle(ids[size]));
    report_heap(mono_fonts[size] ? "Fira Mono" : "Font unavailable");
  }
  return mono_fonts[size] ? mono_fonts[size] : fonts_get_system_font(gothic[size]);
#else
  return fonts_get_system_font("FIRA_MONO");
#endif
}
static void content_font_unload(void) {
#if defined(PBL_SDK_3)
  for(int i=0;i<3;i++)if(mono_fonts[i]){fonts_unload_custom_font(mono_fonts[i]);mono_fonts[i]=NULL;}
#endif
}
static int gothic_advance(char ch, int font_size) {
  if(ch=='\t')return 4*gothic_advance(' ',font_size);
  static uint8_t widths[128],cached_size=255;
  if(cached_size!=font_size){memset(widths,0,sizeof widths);cached_size=font_size;}
  unsigned c=(unsigned char)ch;if(c>=128)c='?';
  if(!widths[c]){
    char text[2]={(char)c,0};
    GSize size=graphics_text_layout_get_content_size(text,content_font(0,font_size),GRect(0,0,60,32),GTextOverflowModeTrailingEllipsis,GTextAlignmentLeft);
    widths[c]=c==' '?4+font_size:clamp(size.w+1,3,28);
  }
  return widths[c];
}
static int content_advance(char ch,int mono,int size){
  static const uint8_t cells[]={7,8,11};
  return mono?cells[size]*(ch=='\t'?4:1):gothic_advance(ch,size);
}
static int note_height(void){return text_view==5?content_height(editor_typeface,editor_size):14;}
static int note_advance(char ch){return content_advance(ch,text_view==5&&editor_typeface,text_view==5?editor_size:0);}
static int note_rows(void) {
  return note_area().size.h / note_height() > 0 ? note_area().size.h / note_height() : 1;
}
static int note_next_line(int index) {
  int width = 0, limit = note_area().size.w;
  while (note[index]) {
    if (note[index] == '\n')
      return index + 1;
    int advance = note_advance(note[index]);
    if (width + advance > limit)
      return index;
    width += advance;
    index++;
  }
  return index;
}
static int note_previous_line(int index) {
  int prev = 0, next = 0;
  while (next < index) {
    prev = next;
    int n = note_next_line(next);
    if (n >= index || n == next)
      break;
    next = n;
  }
  return prev;
}
static GPoint note_position(int index) {
  int row = 0, x = 0, width = note_area().size.w;
  for (int i = scroll; i < index && note[i]; i++) {
    if (note[i] == '\n') {
      row++;
      x = 0;
    } else {
      int advance = note_advance(note[i]);
      if (x + advance > width) {
        row++;
        x = 0;
      }
      x += advance;
    }
  }
  if ((note[index] && note[index] != '\n' &&
       x + note_advance(note[index]) > width) ||
      x >= width) {
    row++;
    x = 0;
  }
  return GPoint(x, row);
}
static void note_ensure_caret(void) {
  if (keyboard && frames[text_view].origin.y > 31)
    frames[text_view].origin.y = 31;
  caret = clamp(caret, 0, strlen(note));
  if (caret < scroll)
    scroll = caret;
  for (int i = 0; i < TF_CONTENT_MAX + 1 && note_position(caret).y >= note_rows(); i++) {
    int next = note_next_line(scroll);
    if (next == scroll)
      break;
    scroll = next;
  }
}
static int note_hit(GPoint p) {
  GRect r = note_area();
  int row = clamp((p.y - r.origin.y) / note_height(), 0, note_rows() - 1),
      target = clamp(p.x - r.origin.x, 0, r.size.w - 1), index = scroll, x = 0;
  while (row-- > 0 && note[index])
    index = note_next_line(index);
  while (note[index] && note[index] != '\n') {
    int advance = note_advance(note[index]);
    if (x + advance > r.size.w || target < x + advance / 2)
      break;
    x += advance;
    index++;
  }
  return index;
}
static GRect menu_bar_item(int i) {
  static const uint8_t x[] = {0, 26, 62, 98}, w[] = {26, 36, 36, 74};
  return GRect(x[i], 0, w[i], 18);
}
static int menu_bar_hit(GPoint p) {
  for (int i = 0; i < 4; i++)
    if (inside(menu_bar_item(i), p))
      return i;
  return -1;
}
static int menu_left(int kind) {
  return clamp(menu_bar_item(kind>=4?1:kind).origin.x, 2, 44);
}
static GRect menu_row(int kind, int i) {
  return GRect(menu_left(kind) + 2, 20 + i * 18, 150, 18);
}
static GRect desktop_item(int i) {
  return i == 0 ? GRect(123, 26, 75, 60) : GRect(135, 173, 62, 53);
}
static GRect desktop_label(int i) {
  GRect r = desktop_item(i);
  return GRect(r.origin.x, r.origin.y + r.size.h - 17, r.size.w, 17);
}
static void button(GContext *c, GRect r, const char *s, bool active) {
  panel(c, r,
        active ? (theme == THEME_MACOS9 ? GColorCobaltBlue : GColorBlack)
               : (theme == THEME_MACOS9 ? GColorLightGray : GColorWhite),
        !active);
  graphics_context_set_text_color(c, active ? GColorWhite : GColorBlack);
  graphics_draw_text(c, s, fonts_get_system_font(FONT_KEY_GOTHIC_14),
                     GRect(r.origin.x + 2, r.origin.y + (r.size.h - 14) / 2 - 2,
                           r.size.w - 4, 16),
                     GTextOverflowModeTrailingEllipsis, GTextAlignmentCenter,
                     NULL);
  graphics_context_set_text_color(c, GColorBlack);
}
static GColor theme_color(int index, int role) {
  uint8_t c = et_color(index, role);
  return GColorFromRGB(((c >> 4) & 3) * 85, ((c >> 2) & 3) * 85, (c & 3) * 85);
}
static int editor_theme_count(void) { return theme == THEME_SYSTEM3 ? 2 : et_count(); }
static int editor_theme_selected(void) { return theme == THEME_SYSTEM3 ? editor_mono : editor_dark; }
static const char *editor_theme_name(int index) {
  return theme == THEME_SYSTEM3 ? (index ? "Dark" : "Light") : et_name(index);
}
static GColor choice_color(int index, int role) {
  if (theme == THEME_SYSTEM3)
    return (role == 0) == (index == 0) ? GColorWhite : GColorBlack;
  return theme_color(index, role);
}
static GColor editor_color(int role) { return choice_color(editor_theme_selected(), role); }
static GRect code_tool(int i);
#define THEME_VISIBLE 6
static GRect theme_row(int slot) { return GRect(9, 94 + slot * 18, 182, 18); }
static int theme_visible(void) { return editor_theme_count() < THEME_VISIBLE ? editor_theme_count() : THEME_VISIBLE; }
static int theme_max_scroll(void) { return editor_theme_count() - theme_visible(); }
static GRect theme_footer(int i) { return GRect(9 + i * 61, 98 + theme_visible() * 18, 58, 18); }
static GRect theme_font_button(int i) { return GRect(i ? 121 : 49, 49, i ? 70 : 68, 20); }
static GRect theme_size_button(int i){return GRect(49+i*48,72,46,18);}
static int theme_size_selected(void){return top()==8?terminal_size:editor_size;}
static int theme_font_selected(void) { return top() == 8 ? terminal_typeface : editor_typeface; }
static void select_typeface(int font) {
  if (top() == 8) terminal_typeface = font;
  else { editor_typeface = font; note_ensure_caret(); }
  focus = font;
  dirty();
}
static void select_font_size(int size){
  if(top()==8)terminal_size=size;
  else{editor_size=size;note_ensure_caret();}
  focus=size+2;dirty();
}
static void reveal_theme(int index) {
  if (index < theme_scroll)
    theme_scroll = index;
  if (index >= theme_scroll + THEME_VISIBLE)
    theme_scroll = index - (THEME_VISIBLE - 1);
  theme_scroll = clamp(theme_scroll, 0, theme_max_scroll());
}
static void open_theme_chooser(void) {
  theme_chooser = true;
  keyboard = false;
  menu = -1;
  focus = editor_theme_selected() + 5;
  reveal_theme(focus - 5);
  mouse = center(theme_row(focus - 5 - theme_scroll));
  redraw();
}
static void select_editor_theme(int index) {
  if (index >= 0 && index < editor_theme_count()) {
    if (theme == THEME_SYSTEM3) editor_mono = index;
    else editor_dark = index;
    theme_chooser = false;
    focus = 2;
    mouse = center(top()==8?terminal_tool(2):code_tool(2));
    dirty();
  }
}
static void draw_note(GContext *c) {
  bool colored = text_view == 5;
  if(colored){bool lexed=syntax_cache_update(&syntax_cache,note,strlen(note),note_generation);
#ifndef PBL_SDK_3
    syntax_relex_count+=lexed;
#else
    (void)lexed;
#endif
  }
  GRect r = note_area();
  int row = 0, x = 0, rows = note_rows(), selected_a, selected_b, line_height = note_height();
  te_range(&text_edit,note,caret,&selected_a,&selected_b);
  for (int i = scroll;; i++) {
    char ch = note[i];
    int advance = ch && ch != '\n' ? note_advance(ch) : 0;
    if (ch && ch != '\n' && x + advance > r.size.w) {
      row++;
      x = 0;
    }
    bool selected=i>=selected_a&&i<selected_b;
    GColor selection_ink=colored&&theme==THEME_SYSTEM3?editor_color(0):GColorWhite;
    GColor selection_bg=theme==THEME_MACOS9?GColorCobaltBlue:colored?editor_color(1):GColorBlack;
    if(selected&&ch&&row<rows){graphics_context_set_fill_color(c,selection_bg);graphics_fill_rect(c,GRect(r.origin.x+x,r.origin.y+row*line_height,ch=='\n'?r.size.w-x:advance,line_height),0,GCornerNone);}
    graphics_context_set_stroke_color(c,selected?selection_ink:colored?editor_color(1):GColorBlack);
    if (i == caret) {
      int cr = row, cx = x;
      if (cx >= r.size.w) {
        cr++;
        cx = 0;
      }
      if (cr < rows)
        graphics_draw_line(c, GPoint(r.origin.x + cx, r.origin.y + cr * line_height + 2),
                           GPoint(r.origin.x + cx, r.origin.y + cr * line_height + line_height - 2));
    }
    if (!ch || row >= rows)
      break;
    if (ch == '\n') {
      row++;
      x = 0;
      continue;
    }
    if (ch == '\t') { x += advance; continue; }
    char label[2] = {ch, 0};
    graphics_context_set_text_color(c,selected?selection_ink:colored?editor_color(1+syntax_cache_get(&syntax_cache,i)):GColorBlack);
    graphics_draw_text(c, label, content_font(colored && editor_typeface, colored ? editor_size : 0),
         GRect(r.origin.x + x, r.origin.y + row * line_height - 2, advance + 3, line_height + 2),
         GTextOverflowModeTrailingEllipsis, GTextAlignmentLeft, NULL);
    x += advance;
  }
}
static int finder_count(void) {
  return folder == 0 ? 2 : folder == 1 ? N - 1 : document_count();
}
static int finder_visible(void) { return (body(0).size.h - 24) / 26; }
static void finder_reveal(int index) {
  if (index < finder_scroll)
    finder_scroll = index;
  if (index >= finder_scroll + finder_visible())
    finder_scroll = index - finder_visible() + 1;
  finder_scroll = clamp(finder_scroll, 0,
                        finder_count() > finder_visible()
                            ? finder_count() - finder_visible()
                            : 0);
}
static GRect finder_parent(void) { GRect b=body(0); return GRect(b.origin.x,b.origin.y,20,20); }
static void finder_go_parent(void) {
  if (!folder) return;
  if(folder==2&&directory_id){TextFile*f=file_by_id(directory_id);directory_id=f?f->parent:0;}else{folder=0;directory_id=0;}selection=-1;finder_scroll=0;focus=0;
}
static GRect finder_arrow(int i) {
  GRect b = body(0);
  return GRect(b.origin.x + b.size.w - 38 + i * 20, b.origin.y, 18, 20);
}
static GRect code_tool(int i){GRect b=body(5);int x=i*b.size.w/6,right=(i+1)*b.size.w/6;return GRect(b.origin.x+x,b.origin.y,right-x-2,18);}
/* Small native pixel icons retain full touch/button hit rectangles. */
static void icon_button(GContext *c, GRect r, int i, bool active) {
  button(c, r, "", active);
  GColor ink = active ? GColorWhite : GColorBlack;
  graphics_context_set_stroke_color(c, ink);
  graphics_context_set_fill_color(c, ink);
  int x = r.origin.x + (r.size.w - 12) / 2, y = r.origin.y + (r.size.h - 10) / 2;
  if (i == 0) {
    graphics_draw_rect(c, GRect(x - 1, y, 14, 10));
    for (int row = 0; row < 2; row++)
      for (int col = 0; col < 4; col++)
        graphics_fill_rect(c, GRect(x + col * 3, y + 2 + row * 3, 2, 1), 0, GCornerNone);
    graphics_draw_line(c, GPoint(x + 3, y + 8), GPoint(x + 8, y + 8));
  } else if (i == 1) {
    if (code_runtime.running) graphics_fill_rect(c, GRect(x + 2, y + 1, 8, 8), 0, GCornerNone);
    else for (int row = 0; row < 11; row++) {
      int width = row <= 5 ? row + 1 : 11 - row;
      graphics_draw_line(c, GPoint(x + 3, y + row - 1), GPoint(x + 3 + width, y + row - 1));
    }
  } else if (i == 2) {
    graphics_draw_rect(c, GRect(x - 1, y - 1, 14, 12));
    for (int row = 0; row < 2; row++) for (int col = 0; col < 3; col++) {
      if (theme == THEME_MACOS9) graphics_context_set_fill_color(c, theme_color(editor_dark, 2 + row * 3 + col));
      graphics_fill_rect(c, GRect(x + col * 4, y + row * 5 + 1, 3, 3), 0, GCornerNone);
    }
  } else if (i == 3) {
    graphics_draw_rect(c, GRect(x - 1, y - 1, 14, 12));
    graphics_draw_line(c, GPoint(x + 1, y + 2), GPoint(x + 3, y + 4));
    graphics_draw_line(c, GPoint(x + 3, y + 4), GPoint(x + 1, y + 6));
    graphics_draw_line(c, GPoint(x + 5, y + 7), GPoint(x + 10, y + 7));
  } else if (i == 4 || i == 5) {
    int cy = y + (i == 4 ? 2 : 7), d = i == 4 ? 1 : -1;
    graphics_draw_line(c, GPoint(x + 2, cy + 4 * d), GPoint(x + 6, cy));
    graphics_draw_line(c, GPoint(x + 6, cy), GPoint(x + 10, cy + 4 * d));
  }
  else if (i == 6) { /* Pencil */
    for (int d = 0; d < 3; d++)
      graphics_draw_line(c, GPoint(x + 2 + d, y + 9), GPoint(x + 10 + d, y + 1));
    graphics_draw_line(c, GPoint(x + 1, y + 10), GPoint(x + 4, y + 9));
  } else if (i == 7) { /* Eraser */
    graphics_draw_rect(c, GRect(x + 1, y + 2, 11, 7));
    graphics_draw_line(c, GPoint(x + 6, y + 2), GPoint(x + 6, y + 8));
    graphics_draw_line(c, GPoint(x, y + 10), GPoint(x + 12, y + 10));
  } else if (i == 8) { /* Brush with exact numeric size */
    graphics_fill_rect(c, GRect(x - 6, y + 2, 4, 5), 0, GCornerNone);
    graphics_draw_line(c, GPoint(x - 4, y + 7), GPoint(x - 4, y + 10));
    char label[2] = {(char)('0' + brush_size), 0};
    graphics_context_set_text_color(c, ink);
    text(c, label, GRect(x + 3, y - 4, 14, 18));
    graphics_context_set_text_color(c, GColorBlack);
  } else if (i == 9) { /* Undo */
    graphics_draw_line(c, GPoint(x + 2, y + 3), GPoint(x + 11, y + 3));
    graphics_draw_line(c, GPoint(x + 11, y + 3), GPoint(x + 11, y + 9));
    graphics_draw_line(c, GPoint(x + 11, y + 9), GPoint(x + 6, y + 9));
    graphics_draw_line(c, GPoint(x + 2, y + 3), GPoint(x + 5, y));
    graphics_draw_line(c, GPoint(x + 2, y + 3), GPoint(x + 5, y + 6));
  } else if (i == 10) { /* Trash / clear */
    graphics_draw_line(c, GPoint(x, y + 1), GPoint(x + 12, y + 1));
    graphics_draw_rect(c, GRect(x + 2, y + 3, 9, 8));
    graphics_draw_line(c, GPoint(x + 4, y - 1), GPoint(x + 8, y - 1));
    for (int dx = 4; dx <= 8; dx += 2)
      graphics_draw_line(c, GPoint(x + dx, y + 5), GPoint(x + dx, y + 9));
  } else if (i == 11) { /* Floppy / save */
    graphics_draw_rect(c, GRect(x, y - 1, 13, 13));
    graphics_draw_rect(c, GRect(x + 3, y, 7, 4));
    graphics_draw_rect(c, GRect(x + 3, y + 7, 7, 4));
  } else if (i == 13) {
    graphics_draw_line(c,GPoint(x+8,y+1),GPoint(x+3,y+5));
    graphics_draw_line(c,GPoint(x+3,y+5),GPoint(x+8,y+9));
    graphics_draw_line(c,GPoint(x+3,y+5),GPoint(x+12,y+5));
  } else if (i == 12) {
    graphics_draw_line(c, GPoint(x + 2, y + 1), GPoint(x + 10, y + 9));
    graphics_draw_line(c, GPoint(x + 10, y + 1), GPoint(x + 2, y + 9));
  }
  graphics_context_set_stroke_color(c, GColorBlack);
}
static GRect graphics_viewport(GRect a){int w=a.size.w-4,h=a.size.h-20;if(h<1)h=1;if(w*96>h*128)w=h*128/96;h=w*96/128;return GRect(a.origin.x+(a.size.w-w)/2,a.origin.y+20,w,h);}
static void scene_rect(GContext*c,GRect v,int x,int y,int w,int h){int x0=clamp(x,0,128),x1=clamp(x+w,0,128),y0=clamp(y,0,96),y1=clamp(y+h,0,96);if(x1<=x0||y1<=y0)return;int l=x0*v.size.w/128,r=x1*v.size.w/128,t=y0*v.size.h/96,b=y1*v.size.h/96;graphics_fill_rect(c,GRect(v.origin.x+l,v.origin.y+t,r-l,b-t),0,GCornerNone);}
static void scene_line(GContext*c,GRect v,int x,int y,int ex,int ey){int dx=abs(ex-x),sx=x<ex?1:-1,dy=-abs(ey-y),sy=y<ey?1:-1,e=dx+dy;for(;;){scene_rect(c,v,x,y,1,1);if(x==ex&&y==ey)break;int t=2*e;if(t>=dy){e+=dy;x+=sx;}if(t<=dx){e+=dx;y+=sy;}}}
static void scene_circle(GContext*c,GRect v,int cx,int cy,int r){int x=r,y=0,e=1-r;while(x>=y){scene_rect(c,v,cx-x,cy+y,2*x+1,1);scene_rect(c,v,cx-x,cy-y,2*x+1,1);scene_rect(c,v,cx-y,cy+x,2*y+1,1);scene_rect(c,v,cx-y,cy-x,2*y+1,1);y++;if(e<0)e+=2*y+1;else{x--;e+=2*(y-x)+1;}}}
static uint16_t scene_glyph(char ch){static const uint16_t p[]={0x2bed,0x6bae,0x3923,0x6b6e,0x79a7,0x79a4,0x396b,0x5bed,0x7497,0x126a,0x5bad,0x4927,0x5fed,0x5ffd,0x2b6a,0x6ba4,0x2b7b,0x6bad,0x388e,0x7492,0x5b6f,0x5b6a,0x5bfd,0x5aad,0x5a92,0x72a7,0x7b6f,0x2c97,0x6287,0x628e,0x5bc9,0x798e,0x39aa,0x7292,0x2aaa,0x2acb};ch=toupper((unsigned char)ch);if(ch>='A'&&ch<='Z')return p[ch-'A'];if(ch>='0'&&ch<='9')return p[26+ch-'0'];return ch==' '?0:ch=='.'?2:ch=='-'?448:ch==':'?1040:0x6202;}
static void draw_scene(GContext*c,GRect a){GRect v=graphics_viewport(a);graphics_context_set_fill_color(c,paint_color(0,0,0,theme==THEME_SYSTEM3));scene_rect(c,v,0,0,128,96);for(unsigned i=0;i<code_runtime.command_count;i++){const CRGfxCommand*q=&code_runtime.commands[i];graphics_context_set_fill_color(c,paint_color(q->color,0,0,theme==THEME_SYSTEM3));switch(q->type){case CR_GFX_CLEAR:scene_rect(c,v,0,0,128,96);break;case CR_GFX_RECT:scene_rect(c,v,q->x,q->y,q->w,q->h);break;case CR_GFX_CIRCLE:scene_circle(c,v,q->x,q->y,q->w);break;case CR_GFX_LINE:scene_line(c,v,q->x,q->y,q->w,q->h);break;case CR_GFX_TEXT:for(int j=0;j<CR_GFX_TEXT_MAX&&q->text[j];j++){uint16_t p=scene_glyph(q->text[j]);for(int r=0;r<5;r++)for(int col=0;col<3;col++)if(p&(1<<(14-r*3-col)))scene_rect(c,v,q->x+j*4+col,q->y+r,1,1);}break;}}graphics_context_set_stroke_color(c,theme==THEME_SYSTEM3?GColorBlack:GColorDarkGray);graphics_draw_rect(c,GRect(v.origin.x-1,v.origin.y-1,v.size.w+2,v.size.h+2));}
static GRect calendar_tool(int i){GRect b=body(6);return i<2?GRect(b.origin.x+i*28,b.origin.y,24,18):GRect(b.origin.x+b.size.w-72,b.origin.y,72,18);}
static GRect calendar_cell(int col,int row){GRect b=body(6);int x=col*b.size.w/7,right=(col+1)*b.size.w/7;return GRect(b.origin.x+x,b.origin.y+58+row*18,right-x,18);}
static void draw_calendar(GContext*c){
 static const char*months[]={"January","February","March","April","May","June","July","August","September","October","November","December"};
 static const char*week[]={"Su","Mo","Tu","We","Th","Fr","Sa"};GRect b=body(6);
 for(int i=0;i<2;i++){GRect r=calendar_tool(i);button(c,r,"",false);int x=r.origin.x+10,y=r.origin.y+5,d=i?-1:1;
 graphics_draw_line(c,GPoint(x+3*d,y),GPoint(x,y+4));graphics_draw_line(c,GPoint(x,y+4),GPoint(x+3*d,y+8));}
 button(c,calendar_tool(2),"Today",false);char label[32];snprintf(label,sizeof(label),"%s %d",months[calendar_month-1],calendar_year);text(c,label,GRect(b.origin.x,b.origin.y+20,b.size.w,18));
 for(int col=0;col<7;col++)text(c,week[col],GRect(b.origin.x+col*b.size.w/7,b.origin.y+39,b.size.w/7,18));
 int first=calendar_weekday(calendar_year,calendar_month,1),days=calendar_month_days(calendar_year,calendar_month);
 for(int day=1;day<=days;day++){int index=first+day-1;GRect r=calendar_cell(index%7,index/7);bool today=calendar_year==today_year&&calendar_month==today_month&&day==today_day;
 if(today){graphics_context_set_fill_color(c,theme==THEME_MACOS9?GColorCobaltBlue:GColorBlack);graphics_fill_rect(c,r,0,GCornerNone);}
 graphics_context_set_text_color(c,today?GColorWhite:GColorBlack);snprintf(label,sizeof(label),"%d",day);graphics_draw_text(c,label,fonts_get_system_font(FONT_KEY_GOTHIC_14),r,GTextOverflowModeTrailingEllipsis,GTextAlignmentCenter,NULL);}
 graphics_context_set_text_color(c,GColorBlack);
}
static void app_alarm_ring(int slot);
#define CLOCK_EXTRAS_RING_CALLBACK app_alarm_ring
#define CLOCK_TIME12 time12
#include "clock_extras.inc"
#undef CLOCK_EXTRAS_RING_CALLBACK
static GPoint clock_endpoint(GPoint o,int units,int total,int length){int32_t a=(int32_t)units*TRIG_MAX_ANGLE/total;return GPoint(o.x+sin_lookup(a)*length/TRIG_MAX_RATIO,o.y-cos_lookup(a)*length/TRIG_MAX_RATIO);}
static void clock_pixel_line(GContext*c,GPoint p,GPoint end,bool thick){int x=p.x,y=p.y,dx=abs(end.x-x),sx=x<end.x?1:-1,dy=-abs(end.y-y),sy=y<end.y?1:-1,e=dx+dy;for(;;){graphics_draw_pixel(c,GPoint(x,y));if(thick){graphics_draw_pixel(c,GPoint(x+1,y));graphics_draw_pixel(c,GPoint(x,y+1));}if(x==end.x&&y==end.y)break;int t=2*e;if(t>=dy){e+=dy;x+=sx;}if(t<=dx){e+=dx;y+=sy;}}}
static void clock_circle(GContext*c,GPoint p,int r){int x=r,y=0,e=1-r;while(x>=y){graphics_draw_pixel(c,GPoint(p.x+x,p.y+y));graphics_draw_pixel(c,GPoint(p.x+y,p.y+x));graphics_draw_pixel(c,GPoint(p.x-x,p.y+y));graphics_draw_pixel(c,GPoint(p.x-y,p.y+x));graphics_draw_pixel(c,GPoint(p.x+x,p.y-y));graphics_draw_pixel(c,GPoint(p.x+y,p.y-x));graphics_draw_pixel(c,GPoint(p.x-x,p.y-y));graphics_draw_pixel(c,GPoint(p.x-y,p.y-x));y++;if(e<0)e+=2*y+1;else{x--;e+=2*(y-x)+1;}}}
static void clock_strings(const struct tm*t,char*out,size_t n,char*date,size_t dn){static const char*w[]={"Sun","Mon","Tue","Wed","Thu","Fri","Sat"};static const char*m[]={"Jan","Feb","Mar","Apr","May","Jun","Jul","Aug","Sep","Oct","Nov","Dec"};format_time(out,n,t->tm_hour,t->tm_min,time12);snprintf(date,dn,"%s %d %s %d",w[clamp(t->tm_wday,0,6)],t->tm_mday,m[clamp(t->tm_mon,0,11)],t->tm_year+1900);}
static GPoint clock_center(void){GRect b=body(7);return GPoint(b.origin.x+b.size.w/2,b.origin.y+69);}
static bool clock_heap_reported;
static void draw_clock(GContext*c){if(clock_extras_draw(c))return;time_t now=time(NULL);struct tm*t=localtime(&now);GRect b=body(7);GPoint p=clock_center();graphics_context_set_stroke_color(c,GColorBlack);clock_circle(c,p,44);for(int i=0;i<12;i++)clock_pixel_line(c,clock_endpoint(p,i,12,39),clock_endpoint(p,i,12,42),false);text(c,"12",GRect(p.x-8,p.y-40,20,16));text(c,"3",GRect(p.x+28,p.y-8,12,16));text(c,"6",GRect(p.x-3,p.y+24,12,16));text(c,"9",GRect(p.x-34,p.y-8,12,16));graphics_context_set_stroke_color(c,theme==THEME_MACOS9?GColorCobaltBlue:GColorBlack);clock_pixel_line(c,p,clock_endpoint(p,(t->tm_hour%12)*60+t->tm_min,720,23),true);graphics_context_set_stroke_color(c,GColorBlack);clock_pixel_line(c,p,clock_endpoint(p,t->tm_min,60,35),false);graphics_context_set_fill_color(c,GColorBlack);graphics_fill_rect(c,GRect(p.x-1,p.y-1,3,3),0,GCornerNone);char out[16],date[32];clock_strings(t,out,sizeof(out),date,sizeof(date));graphics_draw_text(c,out,fonts_get_system_font(FONT_KEY_GOTHIC_24_BOLD),GRect(b.origin.x,b.origin.y+117,b.size.w,28),GTextOverflowModeTrailingEllipsis,GTextAlignmentCenter,NULL);graphics_draw_text(c,date,fonts_get_system_font(FONT_KEY_GOTHIC_14),GRect(b.origin.x,b.origin.y+150,b.size.w,20),GTextOverflowModeTrailingEllipsis,GTextAlignmentCenter,NULL);if(!clock_heap_reported){report_heap("Clock");clock_heap_reported=true;}}
static void editor_step(void *unused) {
  (void)unused;
  code_timer = NULL;
  bool first_frame = !code_runtime.command_count;
  if (cr_step(&code_runtime))
    code_timer = app_timer_register(code_runtime.animating && code_runtime.script_done ? 100 : 30, editor_step, NULL);
  if (first_frame && code_runtime.command_count) report_heap("Graphics");
  redraw();
}
static void editor_stop(void) {
  if(terminal.busy&&!terminal_dispatching)terminal_cancel();
  if (code_timer) {
    app_timer_cancel(code_timer);
    code_timer = NULL;
  }
  if (code_runtime.running) {
    cr_stop(&code_runtime);
    code_stopped = true;
  }
  redraw();
}
static void editor_run(void) {
  if (code_runtime.running) {
    editor_stop();
    return;
  }
  if (!active_file_id || !flush_document())
    return;
  code_stopped = false;
  output_scroll = 0;
  code_output_view = true;
  keyboard = false;
  cr_start(&code_runtime,note,strlen(note));
  if (code_runtime.running)
    code_timer = app_timer_register(code_runtime.animating && code_runtime.script_done ? 100 : 30, editor_step, NULL);
  redraw();
}
static void open_graphics_example(void) {
  if (!documents_ready || !flush_document()) return;
  editor_stop();
  const TextFile *existing;
  uint32_t id;
  TFResult result = tf_read(&documents, "Bounce.js", &existing);
  if (result == TF_OK) id = existing->id;
  else if (result == TF_NOT_FOUND) {
    result = create_builtin(true,&id);
    if (result != TF_OK) { file_error(result); return; }
    documents_dirty = true;
    if (!flush_document()) return;
  } else { file_error(result); return; }
  if (open_document(id, 5)) raise_app(5);
}
#include "file_dialogs.inc"
static void cancel(void);
static void app_alarm_ring(int slot){terminal_cancel();saver_stop();saver_consuming=false;cancel();title_drag_cancel();paint_mode_reset();window_mode_cancel();about_dialog=false;menu=-1;theme_chooser=false;keyboard=false;name_dialog=0;move_dialog=false;clock_alarm_ring(slot);}
#include "window_controls.inc"
static bool transfer_before(void) {
  terminal_cancel();
  if (!documents_ready)
    return false;
  editor_stop();
  return flush_document()&&flush_paint();
}
static void transfer_after(uint32_t id) {
  documents_dirty = false;
  if (id == active_file_id) {
    editor_stop();
    select_document(id);text_edit.undo_valid=false;
  }
  if(id==active_paint_id){TextFile*f=file_by_id(id);undo_valid=false;if(f&&!(f->flags&TF_FLAG_TRASH))open_painting(id);}
  if(directory_id&&!file_by_id(directory_id)){directory_id=0;folder=2;}
  selection = -1;
  finder_scroll = 0;
  redraw();
}
#if defined(PBL_SDK_3)
static FTResponse transfer_reply;
static bool transfer_reply_pending;
static unsigned transfer_send_attempts;
static AppTimer *transfer_reply_timer;
static void transfer_send(void *unused) {
  (void)unused;
  transfer_reply_timer = NULL;
  if (!transfer_reply_pending)
    return;
  DictionaryIterator *out = NULL;
  if (app_message_outbox_begin(&out) == APP_MSG_OK && out) {
    dict_write_uint32(out, FT_KEY_OP, transfer_reply.op);
    dict_write_uint32(out, FT_KEY_SEQ, transfer_reply.seq);
    dict_write_uint32(out, FT_KEY_STATUS, transfer_reply.status);
    dict_write_uint32(out, FT_KEY_ID, transfer_reply.id);
    dict_write_uint32(out, FT_KEY_REV, transfer_reply.revision);
    dict_write_uint32(out, FT_KEY_LENGTH, transfer_reply.length);
    dict_write_uint32(out, FT_KEY_CRC, transfer_reply.crc);
    dict_write_uint32(out, FT_KEY_OFFSET, transfer_reply.offset);
    dict_write_uint32(out,FT_KEY_KIND,transfer_reply.kind);dict_write_uint32(out,FT_KEY_FLAGS,transfer_reply.flags);
    if (transfer_reply.name[0])
      dict_write_cstring(out, FT_KEY_NAME, transfer_reply.name);
    if (transfer_reply.data_length)
      dict_write_data(out, FT_KEY_DATA, (const uint8_t *)transfer_reply.data,
                      transfer_reply.data_length);
    dict_write_end(out);
    if (app_message_outbox_send() == APP_MSG_OK) {
      transfer_reply_pending = false;
      return;
    }
  }
  if (++transfer_send_attempts < 10)
    transfer_reply_timer = app_timer_register(100, transfer_send, NULL);
}
static uint32_t transfer_integer(DictionaryIterator *in, uint32_t key) {
  Tuple *t = dict_find(in, key);
  if (!t || (t->type != TUPLE_UINT && t->type != TUPLE_INT))
    return 0;
  if (t->length == 1)
    return t->value->uint8;
  if (t->length == 2)
    return t->value->uint16;
  return t->length == 4 ? t->value->uint32 : 0;
}
static void transfer_receive(DictionaryIterator *in, void *context) {
  (void)context;
  FTRequest q;
  memset(&q, 0, sizeof(q));
  q.op = transfer_integer(in, FT_KEY_OP);
  q.seq = transfer_integer(in, FT_KEY_SEQ);
  q.id = transfer_integer(in, FT_KEY_ID);
  q.revision = transfer_integer(in, FT_KEY_REV);
  q.length = transfer_integer(in, FT_KEY_LENGTH);
  q.crc = transfer_integer(in, FT_KEY_CRC);
  q.offset = transfer_integer(in, FT_KEY_OFFSET);
  q.overwrite = transfer_integer(in, FT_KEY_OVERWRITE) != 0;
  q.kind=transfer_integer(in,FT_KEY_KIND);q.flags=transfer_integer(in,FT_KEY_FLAGS);
  bool valid = true;
  Tuple *t = dict_find(in, FT_KEY_NAME);
  if (t) {
    if (t->type != TUPLE_CSTRING || !t->length || t->length > sizeof(q.name))
      valid = false;
    else {
      memcpy(q.name, t->value->cstring, t->length);
      if (q.name[t->length - 1]) valid = false;
    }
  }
  t = dict_find(in, FT_KEY_DATA);
  if (t) {
    size_t n = t->length;
    if (t->type == TUPLE_CSTRING) {
      if (!n || n > sizeof(q.data)) valid = false;
      else {
        memcpy(q.data, t->value->data, n);
        if (q.data[n - 1]) valid = false;
        else q.data_length = n - 1;
      }
    } else if (t->type == TUPLE_BYTE_ARRAY && n <= FT_CHUNK_SIZE) {
      memcpy(q.data, t->value->data, n);
      q.data_length = n;
    } else valid = false;
  }
  if (valid)
    ft_handle(&q, &transfer_reply);
  else {
    memset(&transfer_reply, 0, sizeof(transfer_reply));
    transfer_reply.op = q.op;
    transfer_reply.seq = q.seq;
    transfer_reply.status = TF_CORRUPT + 1;
  }
  if (transfer_reply_timer) {
    app_timer_cancel(transfer_reply_timer);
    transfer_reply_timer = NULL;
  }
  transfer_reply_pending = true;
  transfer_send_attempts = 0;
  transfer_send(NULL);
}
static void transfer_failed(DictionaryIterator *iterator,
                            AppMessageResult reason, void *context) {
  (void)iterator;
  (void)reason;
  (void)context;
  transfer_reply_pending = true;
  if (!transfer_reply_timer && transfer_send_attempts < 10)
    transfer_reply_timer = app_timer_register(100, transfer_send, NULL);
}
static void transfer_setup(void) {
  ft_init(&documents, transfer_before, transfer_after);
  app_message_register_inbox_received(transfer_receive);
  app_message_register_outbox_failed(transfer_failed);
  AppMessageResult result = app_message_open(512, 512);
  if (result != APP_MSG_OK)
    APP_LOG(APP_LOG_LEVEL_ERROR, "Phone file transfer unavailable: %d", result);
}
static void transfer_shutdown(void) {
  if (transfer_reply_timer)
    app_timer_cancel(transfer_reply_timer);
  transfer_reply_timer = NULL;
  ft_cancel();
  app_message_deregister_callbacks();
}
#else
static void transfer_setup(void) {}
static void transfer_shutdown(void) {}
#endif

#include "paint_render.inc"
#include "control_panel.inc"
#include "terminal_ui.inc"
static bool window_title_hit(int a,GPoint p){GRect f=frames[a];return inside(GRect(f.origin.x,f.origin.y,f.size.w,18),p)&&!inside(wg_close(f),p)&&!inside(wg_zoom(f),p);}
static void draw_app(GContext *c, int a) {
#ifndef PBL_SDK_3
 perf_draw_apps++;
#endif
  GRect r = frames[a], b = body(a);
  graphics_context_set_fill_color(c, GColorBlack);
  graphics_fill_rect(c,
                     GRect(r.origin.x + 2, r.origin.y + 2, r.size.w, r.size.h),
                     0, GCornerNone);
  panel(c, r, theme == THEME_MACOS9 ? GColorLightGray : GColorWhite, true);
  if (a == 0 || a == 2 || a == 3) {
    graphics_context_set_fill_color(c, GColorWhite);
    graphics_fill_rect(
        c, GRect(r.origin.x + 3, r.origin.y + 19, r.size.w - 6, r.size.h - 22),
        0, GCornerNone);
  }
  graphics_context_set_stroke_color(c, theme == THEME_MACOS9 ? GColorDarkGray
                                                             : GColorBlack);
  if (a == top())
    for (int y = r.origin.y + 4; y < r.origin.y + 15; y += 2)
      graphics_draw_line(c, GPoint(r.origin.x + 4, y),
                         GPoint(r.origin.x + r.size.w - 5, y));
  panel(c, GRect(r.origin.x + 4, r.origin.y + 3, 12, 12),
        theme == THEME_MACOS9 ? GColorLightGray : GColorWhite, true);
  char title_name[48];
  const char *window_name = a==4?cp_title():names[a];
  if(a==3){TextFile*f=file_by_id(active_paint_id);snprintf(title_name,sizeof(title_name),"Paint: %s",f?f->name:"No painting");window_name=title_name;}
  if (a == 2 || a == 5) {
    snprintf(title_name, sizeof(title_name), "%s: %s", a == 5 ? "Code" : "Note",
             active_filename());
    window_name = title_name;
  }
  int tw = strlen(window_name) * 6 + 10;
  if (tw > r.size.w - 42)
    tw = r.size.w - 42;
  GRect title = GRect(r.origin.x + (r.size.w - tw) / 2, r.origin.y + 1, tw, 16);
  graphics_context_set_fill_color(c, theme == THEME_MACOS9 ? GColorLightGray
                                                           : GColorWhite);
  graphics_fill_rect(c, title, 0, GCornerNone);
  graphics_context_set_text_color(c, GColorBlack);
  graphics_draw_text(
      c, window_name, fonts_get_system_font(FONT_KEY_GOTHIC_14_BOLD),
      GRect(title.origin.x, title.origin.y - 1, title.size.w, 17),
      GTextOverflowModeTrailingEllipsis, GTextAlignmentCenter, NULL);
  graphics_context_set_stroke_color(
      c, theme == THEME_MACOS9 && a == top() ? GColorCobaltBlue : GColorBlack);
  graphics_draw_line(c, GPoint(r.origin.x + 1, r.origin.y + 17),
                     GPoint(r.origin.x + r.size.w - 2, r.origin.y + 17));
  graphics_context_set_stroke_color(c, GColorBlack);
  if(a==8){terminal_draw(c);return;}
  if (a == 0) {
    char heading[40];
    snprintf(heading, sizeof(heading), "%s | %d",
             folder == 0   ? "System Disk"
             : folder == 1 ? "Applications"
             : folder == 3 ? "Trash"
             : directory_id && file_by_id(directory_id) ? file_by_id(directory_id)->name : "Documents",
             finder_count());
    text(c, heading, GRect(b.origin.x + 24, b.origin.y - 1, b.size.w - 66, 20));
    icon_button(c, finder_parent(), 13, false);
    if (!folder) { GPoint mid=center(finder_parent()); for(int d=-6;d<=6;d++) graphics_draw_pixel(c,GPoint(mid.x+d,mid.y-d)); }
    icon_button(c, finder_arrow(0), 4, false);
    icon_button(c, finder_arrow(1), 5, false);
    graphics_draw_line(c, GPoint(b.origin.x, b.origin.y + 21),
                       GPoint(b.origin.x + b.size.w - 1, b.origin.y + 21));
    for (int slot = 0;
         slot < finder_visible() && slot + finder_scroll < finder_count();
         slot++) {
      int i = slot + finder_scroll;
      GRect row = finder_row(slot);
      bool active = selection == i;
      graphics_context_set_fill_color(
          c, active ? (theme == THEME_MACOS9 ? GColorCobaltBlue : GColorBlack)
                    : GColorWhite);
      graphics_fill_rect(c, row, 0, GCornerNone);
      graphics_context_set_stroke_color(c, active ? GColorWhite : GColorBlack);
      graphics_context_set_text_color(c, active ? GColorWhite : GColorBlack);
      const TextFile*f=folder>=2?document_at(i):NULL;
      static const uint8_t app_icons[]={FINDER_ICON_CALC,FINDER_ICON_NOTES,FINDER_ICON_PAINT,FINDER_ICON_CONTROLS,FINDER_ICON_CODE,FINDER_ICON_CALENDAR,FINDER_ICON_CLOCK,FINDER_ICON_TERMINAL};
      int icon=folder==0?FINDER_ICON_FOLDER:folder==1?app_icons[i]:f&&f->kind==TF_FOLDER?FINDER_ICON_FOLDER:f&&f->kind==TF_PAINT?FINDER_ICON_PAINT:f&&strlen(f->name)>3&&!strcmp(f->name+strlen(f->name)-3,".js")?FINDER_ICON_JS:FINDER_ICON_TEXT;
      finder_draw_icon(c,GPoint(row.origin.x+3,row.origin.y+3),icon);
      const char*name=folder==0?(i==0?"Applications":"Documents"):folder==1?names[i+1]:f?f->name:"";
      text(c, name,
           GRect(row.origin.x + 26, row.origin.y + 3, row.size.w - 28, 20));
    }
    graphics_context_set_stroke_color(c, GColorBlack);
    graphics_context_set_text_color(c, GColorBlack);
  }
  if (a == 1) {
    GRect display = calc_display();
    document_box(c, display, "");
    graphics_draw_text(
        c, number, fonts_get_system_font(FONT_KEY_GOTHIC_14_BOLD),
        GRect(display.origin.x + 4, display.origin.y + 3, display.size.w - 8,
              18),
        GTextOverflowModeTrailingEllipsis, GTextAlignmentRight, NULL);
    for (int i = 0; i < 18; i++) {
      char label[2] = {keys[i], 0};
      button(c, calc_key(i), keys[i] == '~' ? "+/-" : label,
             op == keys[i] && op != 0);
    }
  }
  if (a == 2) {
    int saved_view = text_view;
    text_view = 2;
    icon_button(c, note_tool(0), 0, keyboard);
    icon_button(c, note_tool(1), 4, false);
    icon_button(c, note_tool(2), 5, false);
    draw_note(c);
    text_view = saved_view;
  }
  if (a == 5) {
    int saved_view = text_view;
    text_view = 5;
    for (int i = 0; i < 6; i++)
      icon_button(c, code_tool(i), i, (i == 0 && keyboard) || (i == 1 && code_runtime.running) || (i == 3 && code_output_view));
    GRect area = note_area();
    graphics_context_set_fill_color(c, editor_color(0));
    graphics_fill_rect(
        c,
        GRect(area.origin.x - 1, area.origin.y, area.size.w + 2, area.size.h),
        0, GCornerNone);
    graphics_context_set_text_color(c, editor_color(1));
    graphics_context_set_stroke_color(c, editor_color(1));
    if (code_output_view) {
      const char *state = code_runtime.running ? "Running (Stop available)"
                          : code_stopped       ? "Stopped"
                          : code_runtime.error ? "JavaScript error"
                                               : "Output";
      text(c, state,
           GRect(area.origin.x + 2, area.origin.y, area.size.w - 4, 16));
      if (code_runtime.command_count && !code_runtime.error) draw_scene(c, area);
      else {
      const char *out = code_runtime.output[0]
                            ? code_runtime.output
                            : "No output. Use print() or console.log().";
      int offset = clamp(output_scroll, 0, strlen(out));
      graphics_draw_text(c, out + offset, content_font(editor_typeface, editor_size),
           GRect(area.origin.x + 2, area.origin.y + 19, area.size.w - 4,
                 area.size.h - 19), GTextOverflowModeTrailingEllipsis,
                 GTextAlignmentLeft, NULL);
      }
    } else
      draw_note(c);
    graphics_context_set_text_color(c, GColorBlack);
    graphics_context_set_stroke_color(c, GColorBlack);
    text_view = saved_view;
  }
  if (a == 3) {
    static const int paint_icons[] = {6, 8, 9, 10, 11};
    for (int i = 0; i < 5; i++)
      icon_button(c, paint_tool(i), i == 0 && erase ? 7 : paint_icons[i], i == 0 && erase);
    int n = theme == THEME_MACOS9 ? PALETTE_COUNT : 2;
    for (int i = 0; i < n; i++) {
      GRect sw = paint_swatch(i);
      for (int yy = 0; yy < sw.size.h; yy++)
        for (int xx = 0; xx < sw.size.w; xx++) {
          graphics_context_set_stroke_color(c, paint_color(i, xx, yy, false));
          graphics_draw_pixel(c, GPoint(sw.origin.x + xx, sw.origin.y + yy));
        }
      bool active = theme == THEME_MACOS9 ? (!erase && ink == i)
                                          : (erase ? i == 0 : i == 1);
      graphics_context_set_stroke_color(
          c, active && theme == THEME_MACOS9 ? GColorCobaltBlue : GColorBlack);
      graphics_draw_rect(c, sw);
      if (active)
        graphics_draw_rect(c, GRect(sw.origin.x + 1, sw.origin.y + 1,
                                    sw.size.w - 2, sw.size.h - 2));
    }
    graphics_context_set_stroke_color(c, GColorBlack);
    if (theme == THEME_SYSTEM3)
      text(c, "Black & white",
           GRect(b.origin.x + 40, b.origin.y + 20, b.size.w - 40, 17));
    GRect outer = paint_canvas(), image = paint_image();
    document_box(c, outer, "");
    paint_render(c,paint,image,theme==THEME_SYSTEM3);
    graphics_context_set_stroke_color(c, GColorBlack);
    graphics_draw_line(c, GPoint(b.origin.x, paint_canvas().origin.y + paint_canvas().size.h + 2),
                       GPoint(b.origin.x + b.size.w - 1, paint_canvas().origin.y + paint_canvas().size.h + 2));
    char status[48];
    snprintf(status, sizeof(status), "%s %s / %s / %upx",
             paint_pen_down?"DRAW":"MOVE",erase ? "Eraser" : "Pencil",
             erase                    ? "White"
             : theme == THEME_SYSTEM3 ? "Black"
                                      : ink_names[ink],
             brush_size);
    text(c, status, GRect(b.origin.x + 2, paint_canvas().origin.y + paint_canvas().size.h + 2, b.size.w - 4, 16));
  }
  if (a == 6) draw_calendar(c);
  if (a == 7) draw_clock(c);
  if(a==4)cp_draw(c);

  window_draw_scrollbar(c,a);window_draw_controls(c,a);
}
static void edit(char k);
static void calculate(char k);
#define MENU_ROW_HEIGHT 18
/* Canonical edit commands retain one meaning across labels, enabled state and
 * actions. */
static int edit_command_for_row(int row) {
  if (row < 0)
    return -1;
  switch (top()) {
  case 2:
  case 5:
    {static const int commands[]={0,7,8,9,10,11,12,1,2,3};return row<10?commands[row]:-1;}
  case 3:
    return row < 2 ? row + 4 : -1;
  case 1:
    return row == 0 ? 6 : -1;
  default:
    return -1;
  }
}
static void open_selected(void);
enum {FC_OPEN,FC_NEW,FC_SAVE,FC_SAVE_AS,FC_RENAME,FC_DUPLICATE,FC_MOVE,FC_DELETE,FC_RESTORE,FC_PARENT,FC_CLOSE,FC_CODE,FC_GRAPHICS,FC_TEXT,FC_JS,FC_FOLDER,FC_PAINT};
static int file_command_for_row(int row){if(row<0)return-1;static const uint8_t finder[]={0,1,4,5,6,7,8,9,11,10},paint_menu[]={1,2,3,4,5,6,7,10},text_menu[]={1,2,4,5,6,7,11,10},other[]={1,10};const uint8_t*items=other;int n=2;if(top()==0){items=finder;n=10;}else if(top()==3){items=paint_menu;n=8;}else if(top()==2||top()==5){items=text_menu;n=8;}return row<n?items[row]:-1;}
static int new_command_for_row(int row){static const uint8_t commands[]={FC_TEXT,FC_JS,FC_FOLDER,FC_PAINT,FC_GRAPHICS};return row>=0&&row<5?commands[row]:-1;}
static const char*file_command_label(int cmd){static const char*labels[]={"Open selected","New...","Save","Save painting as...","Rename","Duplicate...","Move to folder...","Delete","Restore from Trash","Parent folder","Close window","Open as code","Graphics example","Text file","JavaScript file","Folder","Painting"};return cmd>=0&&cmd<17?labels[cmd]:NULL;}
static bool file_command_enabled(int cmd){uint32_t id=selected_file_id();TextFile*f=file_by_id(id);switch(cmd){case FC_OPEN:return top()==0&&selection>=0;case FC_NEW:return documents_ready;case FC_SAVE:return documents_ready;case FC_SAVE_AS:return active_paint_id&&kind_count(TF_PAINT)<TF_PAINT_MAX;case FC_RENAME:case FC_MOVE:case FC_DELETE:return f!=NULL;case FC_DUPLICATE:return f&&f->kind!=TF_FOLDER&&kind_count(f->kind)<(f->kind==TF_TEXT?TF_TEXT_MAX:TF_PAINT_MAX);case FC_RESTORE:return f&&(f->flags&TF_FLAG_TRASH);case FC_PARENT:return top()==0&&folder>0;case FC_CLOSE:return count>0;case FC_CODE:return f&&f->kind==TF_TEXT;case FC_TEXT:case FC_JS:case FC_GRAPHICS:return documents_ready&&kind_count(TF_TEXT)<TF_TEXT_MAX;case FC_FOLDER:return documents_ready&&kind_count(TF_FOLDER)<TF_FOLDER_MAX;case FC_PAINT:return documents_ready&&kind_count(TF_PAINT)<TF_PAINT_MAX;default:return false;}}
static void file_command_action(int cmd){uint32_t id=selected_file_id();switch(cmd){case FC_OPEN:open_selected();break;case FC_NEW:menu=4;focus=0;mouse=center(menu_row(4,0));break;case FC_SAVE:save_now(NULL);break;case FC_SAVE_AS:begin_filename(7,active_paint_id);break;case FC_RENAME:begin_filename(3,id);break;case FC_DUPLICATE:begin_filename(6,id);break;case FC_MOVE:begin_move(id);break;case FC_DELETE:request_delete();break;case FC_RESTORE:restore_selected_paint();break;case FC_PARENT:finder_go_parent();break;case FC_CLOSE:close_app();break;case FC_CODE:if(open_document(id,5))raise_app(5);break;case FC_GRAPHICS:open_graphics_example();break;case FC_TEXT:begin_filename(1,0);break;case FC_JS:begin_filename(2,0);break;case FC_FOLDER:begin_filename(4,0);break;case FC_PAINT:begin_filename(5,0);break;}}
static const char *menu_label(int i) {
  static const char *desktop_menu[] = {
      "About Pebbletosh", "Calculator", "Note Pad", "Paint", "Control Panel",
      "Code Editor", "Terminal", "Calendar", "Clock", "Screensaver", "Exit"};
  static const char *edit_menu[] = {
      "Keyboard",      "Backspace",      "New line",        "Clear text",
      "Undo painting", "Clear painting", "Clear calculator", "Select range", "Select all", "Copy", "Cut", "Paste", "Undo"};
  if (menu == 0)
    return i >= 0 && i < MENU_APPS + 3 ? desktop_menu[i] : NULL;
  if(menu==1)return file_command_label(file_command_for_row(i));
  if(menu==4)return file_command_label(new_command_for_row(i));
  if(menu==2&&top()==8){static const char*items[]={"Keyboard","Run / Return","Previous command","Clear output","Stop"};return i>=0&&i<5?items[i]:NULL;}
  if (menu == 2) {
    int command = edit_command_for_row(i);
    return command==7 && text_edit.selecting ? "End selection" : command>=0 ? edit_menu[command]
           : i == 0 && edit_command_for_row(0) < 0 ? "No edit actions"
                                                   : NULL;
  }
  return count    ? (i < count ? names[stack[count - 1 - i]] : NULL)
         : i == 0 ? "No open windows"
                  : NULL;
}
static void open_selected(void) {
 if(top()!=0||selection<0)return;
 if(folder==0){folder=selection+1;directory_id=0;selection=-1;finder_scroll=0;focus=0;return;}
 if(folder==1){raise_app(selection+1);return;}
 const TextFile*f=document_at(selection);if(!f)return;
 if(f->kind==TF_FOLDER){directory_id=f->id;folder=2;selection=-1;finder_scroll=0;focus=0;}
 else if(f->kind==TF_PAINT){if(open_painting(f->id))raise_app(3);}
 else {int app=strlen(f->name)>3&&!strcmp(f->name+strlen(f->name)-3,".js")?5:2;if(open_document(f->id,app))raise_app(app);}
}
static void request_clear(int action) {
  confirm_action = action;
  snprintf(message, sizeof(message),
           action == 1   ? "Clear this painting?\nUndo can restore it."
           : action == 2 ? "Permanently empty Trash?\nThis cannot be undone."
                         : "Clear this note?\nThis cannot be undone.");
}
static void note_changed(void){
#ifndef PBL_SDK_3
 if(code_runtime.running)note_borrow_violations++;
#endif
 if(++note_generation==0){note_generation=1;syntax_cache.valid=false;}
}
static void text_result(int result){
 if(result==TE_FULL){snprintf(message,sizeof(message),"File limit:2048 characters.\nCurrent text is unchanged.");redraw();return;}
 if(result==TE_CHANGED){note_changed();editor_stop();document_dirty=documents_ready;code_output_view=false;note_ensure_caret();dirty();}else redraw();
}
static void menu_action(int kind, int i) {
  title_drag_cancel();paint_mode_reset();window_mode_cancel();
  if (kind == 0) {
    if (i == 0){saver_stop();about_dialog=true;}
    else if (i <= MENU_APPS)
      raise_app(menu_apps[i - 1]);
    else if (i == MENU_APPS + 1)
      saver_start();
    else if(i == MENU_APPS + 2 && flush_document()&&flush_paint())
      window_stack_pop_all(false);
  } else if(kind==1||kind==4){
    file_command_action(kind==4?new_command_for_row(i):file_command_for_row(i));
  } else if(kind==2&&top()==8){if(i==0)terminal_keyboard();else if(i==1)terminal_send();else if(i==2){if(!terminal.busy)strcpy(terminal.input,terminal.history);}else if(i==3){terminal.output[0]=0;terminal.output_len=0;terminal.truncated=false;}else terminal_interrupt();
  } else if (kind == 2) {
    switch (edit_command_for_row(i)) {
    case 0:
      if (top() != 5)
        raise_app(2);
      keyboard = true;
      code_output_view = false;
      note_ensure_caret();
      break;
    case 1:
      if (top() == 2 || top() == 5)
        edit(8);
      break;
    case 2:
      if (top() == 2 || top() == 5)
        edit('\n');
      break;
    case 3:
      request_clear(3);
      break;
    case 4:
      if (undo_valid) {
        undo_paint();
        dirty();
      }
      break;
    case 5:
      request_clear(1);
      break;
    case 6: calculate('C');break;
    case 7: te_select(&text_edit,caret);redraw();break;
    case 8: te_all(&text_edit,note,&caret);note_ensure_caret();redraw();break;
    case 9: te_copy(&text_edit,note,caret);redraw();break;
    case 10: editor_stop();text_result(te_cut(&text_edit,note,&caret));break;
    case 11: editor_stop();text_result(te_paste(&text_edit,note,&caret));break;
    case 12: editor_stop();if(te_undo(&text_edit,note,&caret))text_result(TE_CHANGED);break;
    }
  } else if (i < count)
    raise_app(stack[count - 1 - i]);
}
static const char alphabet[31] = "qwertyuiopasdfghjkl'zxcvbnm,.?";
static const char digits[31] = "1234567890(){}[];=+-*/<>!&|:\"_";
static const char extra_symbols[31] = "_\\%?^~@#$`!&|:;\"'.,=(){}[]<>+-";
static char keyboard_character(int i) {
  return !symbols ? alphabet[i] : symbols_extra ? extra_symbols[i] : digits[i];
}
static bool menu_enabled(int kind, int i) {
  if (kind == 0)
    return true;
  if(kind==1||kind==4)return file_command_enabled(kind==4?new_command_for_row(i):file_command_for_row(i));
  if(kind==2&&top()==8)return true;
  if (kind == 2) {
    int a,b;te_range(&text_edit,note,caret,&a,&b);
    switch (edit_command_for_row(i)) {
    case 0:
      return true;
    case 1:
      return caret > 0 || a!=b;
    case 2:
      return strlen(note) < TF_CONTENT_MAX;
    case 3:
      return note[0] != 0;
    case 4:
      return undo_valid;
    case 5:
      for (unsigned j = 0; j < sizeof(paint); j++)
        if (paint[j])
          return true;
      return false;
    case 6: case 7: return true;
    case 8: return note[0]!=0;
    case 9: case 10: return a!=b;
    case 11: return text_edit.clipboard[0]!=0;
    case 12: return text_edit.undo_valid;
    default:
      return false;
    }
  }
  return count > 0;
}
#include "brand.inc"
static void draw_brand(GContext*c){draw_menu_brand(c);}
static void draw_desktop_item(GContext *c, int i) {
#ifndef PBL_SDK_3
 perf_desktop_items++;
#endif
  GRect item = desktop_item(i), label = desktop_label(i);
  int x = item.origin.x + item.size.w / 2 - 15, y = item.origin.y + 3;
  graphics_context_set_fill_color(c, theme == THEME_MACOS9 ? GColorLightGray
                                                           : GColorWhite);
  if (i == 0) {
    graphics_fill_rect(c, GRect(x + 2, y + 8, 28, 17), 0, GCornerNone);
    graphics_context_set_stroke_color(c, GColorBlack);
    graphics_draw_rect(c, GRect(x + 2, y + 8, 28, 17));
    graphics_draw_line(c, GPoint(x + 2, y + 8), GPoint(x + 7, y + 2));
    graphics_draw_line(c, GPoint(x + 7, y + 2), GPoint(x + 25, y + 2));
    graphics_draw_line(c, GPoint(x + 25, y + 2), GPoint(x + 29, y + 8));
    graphics_draw_line(c, GPoint(x + 5, y + 13), GPoint(x + 26, y + 13));
    graphics_draw_line(c, GPoint(x + 5, y + 16), GPoint(x + 21, y + 16));
    graphics_fill_circle(c, GPoint(x + 25, y + 21), 1);
    graphics_draw_line(c, GPoint(x + 6, y + 26), GPoint(x + 10, y + 26));
    graphics_draw_line(c, GPoint(x + 22, y + 26), GPoint(x + 26, y + 26));
  } else {
    graphics_fill_rect(c, GRect(x + 5, y + 7, 21, 21), 0, GCornerNone);
    graphics_context_set_stroke_color(c, GColorBlack);
    graphics_draw_line(c, GPoint(x + 3, y + 5), GPoint(x + 28, y + 5));
    graphics_draw_line(c, GPoint(x + 5, y + 7), GPoint(x + 8, y + 28));
    graphics_draw_line(c, GPoint(x + 26, y + 7), GPoint(x + 23, y + 28));
    graphics_draw_line(c, GPoint(x + 8, y + 28), GPoint(x + 23, y + 28));
    graphics_draw_rect(c, GRect(x + 11, y + 1, 9, 4));
    for (int j = 0; j < 3; j++)
      graphics_draw_line(c, GPoint(x + 11 + j * 5, y + 10),
                         GPoint(x + 12 + j * 4, y + 24));
    if (has_trash()) {
      graphics_draw_line(c, GPoint(x + 7, y + 3), GPoint(x + 12, y));
      graphics_draw_line(c, GPoint(x + 19, y + 1), GPoint(x + 24, y + 4));
    }
  }
  bool active = desktop_selection == i;
  graphics_context_set_fill_color(
      c, active ? (theme == THEME_MACOS9 ? GColorCobaltBlue : GColorBlack)
         : theme == THEME_MACOS9 ? GColorCadetBlue
                                 : GColorWhite);
  if(active||theme==THEME_SYSTEM3)graphics_fill_rect(c,label,0,GCornerNone);
  if(!active&&theme==THEME_MACOS9){graphics_context_set_text_color(c,GColorBlack);graphics_draw_text(c,i==0?"System Disk":"Trash",fonts_get_system_font(FONT_KEY_GOTHIC_14),GRect(label.origin.x+1,label.origin.y,label.size.w,label.size.h),GTextOverflowModeTrailingEllipsis,GTextAlignmentCenter,NULL);}
  graphics_context_set_text_color(
      c, active || theme == THEME_MACOS9 ? GColorWhite : GColorBlack);
  graphics_draw_text(
      c, i == 0 ? "System Disk" : "Trash",
      fonts_get_system_font(FONT_KEY_GOTHIC_14),
      GRect(label.origin.x, label.origin.y - 1, label.size.w, label.size.h),
      GTextOverflowModeTrailingEllipsis, GTextAlignmentCenter, NULL);
  graphics_context_set_text_color(c, GColorBlack);
  graphics_context_set_stroke_color(c, GColorBlack);
}
#include "wallpaper.inc"
static void toaster_draw(GContext*);
static void draw(Layer *l, GContext *c) {
  if(saver_active){toaster_draw(c);return;}
  if((paint_pen_down||paint_candidate)&&!paint_gesture_allowed())paint_mode_reset();
  if(resize_latched_app>=0&&(top()!=resize_latched_app||!window_gesture_allowed()))window_mode_cancel();
  if((title_drag_candidate>=0||dragging>=0)&&(!window_gesture_allowed()||top()!=(title_drag_candidate>=0?title_drag_candidate:dragging)))title_drag_cancel();
  GRect screen = layer_get_bounds(l);
  bool desktop_covered=render_desktop_covered(frames,stack,count,screen,18);
#ifndef PBL_SDK_3
  perf_draw_apps=perf_wallpapers=perf_desktop_items=0;
#endif
  if(!desktop_covered){draw_desktop_wallpaper(c,screen);
#ifndef PBL_SDK_3
    perf_wallpapers++;
#endif
  }
  graphics_context_set_text_color(c,GColorBlack);
  panel(c, GRect(0, 0, 200, 18),
        theme == THEME_MACOS9 ? GColorLightGray : GColorWhite,
        theme == THEME_MACOS9);
  const char *bar_labels[] = {"", "File", "Edit", "Windows"};
  for (int i = 1; i < 4; i++) {
    GRect r = menu_bar_item(i);
    bool active = menu == i;
    if (active) {
      graphics_context_set_fill_color(
          c, theme == THEME_MACOS9 ? GColorCobaltBlue : GColorBlack);
      graphics_fill_rect(c, r, 0, GCornerNone);
      graphics_context_set_text_color(c, GColorWhite);
    }
    graphics_draw_text(
        c, bar_labels[i], fonts_get_system_font(FONT_KEY_GOTHIC_14),
        GRect(r.origin.x, r.origin.y - 1, r.size.w, r.size.h),
        GTextOverflowModeTrailingEllipsis, GTextAlignmentCenter, NULL);
    graphics_context_set_text_color(c, GColorBlack);
  }
  draw_brand(c);
  if(!desktop_covered){draw_desktop_item(c,0);draw_desktop_item(c,1);}
  for(int i=0;i<count;i++)if(!render_window_covered(frames,stack,count,i,screen))draw_app(c,stack[i]);
  if (keyboard) {
    panel(c, keyboard_panel(),
          theme == THEME_MACOS9 ? GColorLightGray : GColorWhite, false);
    for (int i = 0; i < KEYBOARD_KEYS; i++) {
      char ch[2] = {0};
      const char *label;
      if (i < 30) {
        ch[0] = keyboard_character(i);
        if (shift)
          ch[0] = toupper((unsigned char)ch[0]);
        label = ch;
      } else {
        static const char *actions[] = {"Shift", "123", "Spc",
                                        "Del",   "Ret", "Done", "Tab"};
        label = i == 31 ? (symbols ? (symbols_extra ? "ABC" : "More") : "123")
                        : actions[i - 30];
      }
      button(c, keyboard_key(i), label,
             (i == 30 && shift) || (i == 31 && symbols));
      if (i == 36 && name_dialog) {
        graphics_context_set_stroke_color(c, GColorDarkGray);
        GRect disabled = keyboard_key(i);
        graphics_draw_line(c, disabled.origin,
          GPoint(disabled.origin.x + disabled.size.w - 1, disabled.origin.y + disabled.size.h - 1));
      }
    }
  }
  if (menu >= 0) {
    int n = 0;
    while (menu_label(n))
      n++;
    panel(c, GRect(menu_left(menu), 18, 154, n * 18 + 4),
          theme == THEME_MACOS9 ? GColorLightGray : GColorWhite, true);
    for (int i = 0; i < n; i++) {
      GRect row = menu_row(menu, i);
      bool enabled = menu_enabled(menu, i),
           selected = enabled && inside(row, mouse);
      if (selected) {
        graphics_context_set_fill_color(
            c, theme == THEME_MACOS9 ? GColorCobaltBlue : GColorBlack);
        graphics_fill_rect(c, row, 0, GCornerNone);
      }
      graphics_context_set_text_color(c, selected  ? GColorWhite
                                         : enabled ? GColorBlack
                                                   : GColorDarkGray);
      bool menu_icons=theme==THEME_MACOS9&&menu==0&&i>0;
      if(menu_icons){graphics_context_set_stroke_color(c,selected?GColorWhite:GColorBlack);graphics_context_set_fill_color(c,selected?GColorWhite:GColorBlack);
        if(i<=MENU_APPS){static const uint8_t kinds[]={FINDER_ICON_CALC,FINDER_ICON_NOTES,FINDER_ICON_PAINT,FINDER_ICON_CONTROLS,FINDER_ICON_CODE,FINDER_ICON_TERMINAL,FINDER_ICON_CALENDAR,FINDER_ICON_CLOCK};finder_draw_icon(c,GPoint(row.origin.x+2,row.origin.y),kinds[i-1]);}
        else if(i==MENU_APPS+1){graphics_draw_rect(c,GRect(row.origin.x+3,row.origin.y+2,14,10));graphics_draw_line(c,GPoint(row.origin.x+10,row.origin.y+12),GPoint(row.origin.x+10,row.origin.y+15));graphics_draw_line(c,GPoint(row.origin.x+6,row.origin.y+15),GPoint(row.origin.x+14,row.origin.y+15));graphics_draw_line(c,GPoint(row.origin.x+7,row.origin.y+5),GPoint(row.origin.x+13,row.origin.y+9));}
        else {graphics_draw_rect(c,GRect(row.origin.x+5,row.origin.y+3,8,12));graphics_draw_line(c,GPoint(row.origin.x+7,row.origin.y+9),GPoint(row.origin.x+16,row.origin.y+9));graphics_draw_line(c,GPoint(row.origin.x+13,row.origin.y+6),GPoint(row.origin.x+16,row.origin.y+9));graphics_draw_line(c,GPoint(row.origin.x+13,row.origin.y+12),GPoint(row.origin.x+16,row.origin.y+9));}
      }
      text(c,menu_label(i),GRect(row.origin.x+(menu_icons?23:4),row.origin.y-1,row.size.w-(menu_icons?25:6),row.size.h));
    }
    graphics_context_set_text_color(c, GColorBlack);
  }
  if (theme_chooser && clock_alarms.ringing<0) {
    panel(c, GRect(5, 28, 190, theme_footer(0).origin.y + 20 - 28),
          theme == THEME_MACOS9 ? GColorLightGray : GColorWhite, true);
    text(c, top()==8?"Terminal theme":"Editor theme", GRect(12, 29, 176, 18));
    text(c, "Font", GRect(12, 49, 34, 18));
    button(c, theme_font_button(0), "Gothic", theme_font_selected() == 0);
    button(c, theme_font_button(1), "Fira Mono", theme_font_selected() == 1);
    text(c, "Size", GRect(12, 72, 34, 18));
    for(int i=0;i<3;i++){
      char label[4];snprintf(label,sizeof label,"%d",content_pixels(theme_font_selected(),i));
      button(c,theme_size_button(i),label,theme_size_selected()==i);
    }
    for (int slot = 0; slot < THEME_VISIBLE && slot + theme_scroll < editor_theme_count(); slot++) {
      int index = slot + theme_scroll;
      GRect row = theme_row(slot);
      GColor foreground = choice_color(index, 1);
      graphics_context_set_fill_color(c, choice_color(index, 0));
      graphics_fill_rect(c, row, 0, GCornerNone);
      graphics_context_set_text_color(c, foreground);
      graphics_context_set_stroke_color(c, foreground);
      if (index == editor_theme_selected())
        graphics_draw_rect(c, GRect(row.origin.x + 1, row.origin.y + 1,
                                    row.size.w - 2, row.size.h - 2));
      if (index == editor_theme_selected())
        text(c, ">", GRect(row.origin.x + 4, row.origin.y - 1, 10, 18));
      text(c, editor_theme_name(index),
           GRect(row.origin.x + 17, row.origin.y - 1, 130, 18));
      for (int j = 0; j < 4; j++) {
        graphics_context_set_fill_color(c, choice_color(index, j + 2));
        graphics_fill_rect(
            c, GRect(row.origin.x + 155 + j * 5, row.origin.y + 5, 4, 8), 0,
            GCornerNone);
      }
    }
    graphics_context_set_text_color(c, GColorBlack);
    graphics_context_set_stroke_color(c, GColorBlack);
    icon_button(c, theme_footer(0), 4, false);
    icon_button(c, theme_footer(1), 5, false);
    icon_button(c, theme_footer(2), 12, false);
    if (!theme_max_scroll()) for (int i = 0; i < 2; i++) {
      GRect r = theme_footer(i);
      GPoint mid = center(r);
      for (int d = -6; d <= 6; d++)
        graphics_draw_pixel(c, GPoint(mid.x + d, mid.y - d));
    }
  }
  if(move_dialog&&clock_alarms.ringing<0)move_dialog_draw(c);
  if (name_dialog && clock_alarms.ringing<0) {
    box(c, GRect(5, 40, 190, 103), "");
    text(c,
         name_dialog == 6 ? "Duplicate file" : name_dialog == 7 ? "Save painting as" : name_dialog == 5 ? "New painting" : name_dialog == 4 ? "New folder" : name_dialog == 3   ? "Rename file"
         : name_dialog == 2 ? "New JavaScript file"
                            : "New text file",
         GRect(12, 43, 176, 18));
    char display[TF_NAME_MAX + 3];
    memcpy(display, filename, filename_caret);
    display[filename_caret] = '|';
    snprintf(display + filename_caret + 1, sizeof(display) - filename_caret - 1,
             "%s", filename + filename_caret);
    document_box(c, GRect(13, 65, 174, 25), display);
    button(c, GRect(15, 103, 72, 23), "Cancel", false);
    button(c, GRect(112, 103, 72, 23), name_dialog == 3 ? "Rename" : name_dialog==6 ? "Duplicate" : name_dialog==7 ? "Save as" : "Create",
           true);
    text(c, "Name: up to 23 characters", GRect(12, 127, 178, 16));
  }
  if (message[0] && clock_alarms.ringing<0) {
    box(c, GRect(9, 65, 182, 91), message);
    if (confirm_action) {
      button(c, GRect(20, 126, 72, 23), "Cancel", false);
      button(c, GRect(105, 126, 72, 23), "Confirm", true);
    } else
      text(c, "Click to dismiss", GRect(20, 134, 160, 20));
  }
  if(about_dialog && clock_alarms.ringing<0){
    panel(c,GRect(13,52,174,124),GColorWhite,theme==THEME_MACOS9);draw_brand_at(c,92,65);graphics_context_set_text_color(c,GColorBlack);
    graphics_draw_text(c,"Pebbletosh",fonts_get_system_font(FONT_KEY_GOTHIC_14_BOLD),GRect(19,90,162,20),GTextOverflowModeTrailingEllipsis,GTextAlignmentCenter,NULL);
    graphics_draw_text(c,APP_VERSION,fonts_get_system_font(FONT_KEY_GOTHIC_14),GRect(19,114,162,20),GTextOverflowModeTrailingEllipsis,GTextAlignmentCenter,NULL);
    graphics_draw_text(c,"Click to dismiss",fonts_get_system_font(FONT_KEY_GOTHIC_14),GRect(19,150,162,20),GTextOverflowModeTrailingEllipsis,GTextAlignmentCenter,NULL);
  }
  if(theme==THEME_MACOS9){
    /* Opaque classic arrow, with a complete one-pixel contrast outline. */
    static const uint8_t arrow[]={1,3,7,15,31,63,127,255,55,51,97,96};
    for(int pass=0;pass<2;pass++){
      graphics_context_set_fill_color(c,pass?GColorBlack:GColorWhite);
      for(int y=-1;y<=12;y++){
        uint16_t bits=0;
        if(pass){if(y>=0&&y<12)bits=(uint16_t)arrow[y]<<1;}
        else for(int dy=-1;dy<=1;dy++)if(y+dy>=0&&y+dy<12){uint16_t row=(uint16_t)arrow[y+dy]<<1;bits|=row|(row<<1)|(row>>1);}
        for(int x=0;x<10;){
          if(!(bits&(1u<<x))){x++;continue;}
          int left=x;while(x<10&&(bits&(1u<<x)))x++;
          graphics_fill_rect(c,GRect(mouse.x+left-1,mouse.y+y,x-left,1),0,GCornerNone);
        }
      }
    }
  }else{
  graphics_context_set_stroke_color(c, GColorWhite);
  for (int d = -1; d <= 1; d++)
    graphics_draw_line(c, GPoint(mouse.x + d, mouse.y),
                       GPoint(mouse.x + d, mouse.y + 10));
  graphics_context_set_stroke_color(c, GColorBlack);
  graphics_draw_line(c, mouse, GPoint(mouse.x, mouse.y + 10));
  graphics_draw_line(c, mouse, GPoint(mouse.x + 7, mouse.y + 7));
  graphics_draw_line(c, GPoint(mouse.x, mouse.y + 7),
                     GPoint(mouse.x + 7, mouse.y + 7));
  }
}
static int64_t parse_number(const char *s) {
  int sign = 1;
  int64_t v = 0, f = 100000;
  if (*s == '-') {
    sign = -1;
    s++;
  }
  while (*s && *s != '.') {
    if (*s < '0' || *s > '9')
      return 0;
    v = v * 10 + *s++ - '0';
  }
  v *= 1000000;
  if (*s == '.') {
    s++;
    while (*s && f) {
      v += (*s++ - '0') * f;
      f /= 10;
    }
  }
  return v * sign;
}
static void format_number(int64_t v) {
  bool neg = v < 0;
  if (neg)
    v = -v;
  int64_t whole = v / 1000000;
  unsigned fraction = v % 1000000;
  snprintf(number, sizeof(number), "%s%ld", neg ? "-" : "", (long)whole);
  if (fraction) {
    int n = strlen(number);
    snprintf(number + n, sizeof(number) - n, ".%06lu", (unsigned long)fraction);
    n = strlen(number);
    while (n && number[n - 1] == '0')
      number[--n] = 0;
  }
}
static void calculate(char k) {
  if (k == 'C') {
    strcpy(number, "0");
    accumulator = 0;
    op = 0;
    fresh = true;
    return;
  }
  if (k == '~') {
    if (number[0] == '-')
      memmove(number, number + 1, strlen(number));
    else if (strcmp(number, "0") && strlen(number) < 20) {
      memmove(number + 1, number, strlen(number) + 1);
      number[0] = '-';
    }
    return;
  }
  if (isdigit((unsigned char)k) || k == '.') {
    if (fresh) {
      strcpy(number, k == '.' ? "0" : "");
      fresh = false;
    }
    if (k == '.' && strchr(number, '.'))
      return;
    int n = strlen(number);
    int integers = strchr(number, '.') ? (int)(strchr(number, '.') - number)
                                       : (int)strlen(number);
    if (number[0] == '-')
      integers--;
    if (k != '.' && !strchr(number, '.') && integers >= 9)
      return;
    if (strchr(number, '.') && strlen(strchr(number, '.') + 1) >= 6)
      return;
    if (n < 17) {
      number[n] = k;
      number[n + 1] = 0;
    }
    return;
  }
  int64_t a = accumulator, b = parse_number(number), v = b;
  if (op && !fresh) {
    switch (op) {
    case '+':
      v = a + b;
      break;
    case '-':
      v = a - b;
      break;
    case '*':
      if (a > 1000000000LL || a < -1000000000LL || b > 1000000000LL ||
          b < -1000000000LL) {
        strcpy(number, "Overflow");
        op = 0;
        fresh = true;
        return;
      }
      v = a * b / 1000000;
      break;
    case '/':
      if (!b) {
        strcpy(number, "Error");
        op = 0;
        fresh = true;
        return;
      }
      if (a > 9000000000000LL || a < -9000000000000LL) {
        strcpy(number, "Overflow");
        op = 0;
        fresh = true;
        return;
      }
      v = a * 1000000 / b;
      break;
    }
  }
  if (v > 999999999000000LL || v < -999999999000000LL) {
    strcpy(number, "Overflow");
    op = 0;
    fresh = true;
    return;
  }
  format_number(v);
  accumulator = v;
  op = k == '=' ? 0 : k;
  fresh = true;
}
static void edit(char k) {
  if(top()==8&&!name_dialog){size_t n=strlen(terminal.input);if(k=='\n')terminal_send();else if(!terminal.busy){if(k==8&&n)terminal.input[n-1]=0;else if(k=='\t')term_complete(&terminal);else if(k>=32&&k<=126&&n+1<TERM_INPUT){terminal.input[n]=k;terminal.input[n+1]=0;}else if(k>=32&&n+1>=TERM_INPUT)term_put(&terminal,"[Command limit:191 characters]\n");}redraw();return;}
  if (name_dialog) {
    int n = strlen(filename);
    filename_caret = clamp(filename_caret, 0, n);
    if (k == '\n') {
      commit_filename();
      return;
    }
    if (k == 8) {
      if (filename_caret) {
        memmove(filename + filename_caret - 1, filename + filename_caret,
                n - filename_caret + 1);
        filename_caret--;
      }
    } else if (k >= 32 && k <= 126 && n < TF_NAME_MAX) {
      memmove(filename + filename_caret + 1, filename + filename_caret,
              n - filename_caret + 1);
      filename[filename_caret++] = k;
    }
    redraw();
    return;
  }
  if (documents_initialized && !documents_ready) {
    file_error(TF_CORRUPT);
    return;
  }
  if (documents_ready && !active_file_id) {
    uint32_t id;
    TFResult result =
        tf_create(&documents, text_view == 5 ? "Untitled.js" : "Untitled.txt",
                  "", 0, &id);
    if (result != TF_OK) {
      file_error(result);
      return;
    }
    documents_dirty = true;
    select_document(id);
  }
  editor_stop();
  te_bind(&text_edit,active_file_id,caret);
  char insert[1]={k};text_result(te_replace(&text_edit,note,&caret,insert,k==8?0:1,k==8));
}
static bool paint_dab(void) {
  int a = top();
  if (a != 3)
    return false;
  TextFile*node=file_by_id(active_paint_id);if(!node||(node->flags&TF_FLAG_TRASH)){snprintf(message,sizeof(message),"Create or restore a painting first.");return false;}
  GRect p = paint_image();
  if (!inside(p, mouse))
    return false;
  int x = (mouse.x - p.origin.x) * PAINT_WIDTH / p.size.w,
      y = (mouse.y - p.origin.y) * PAINT_HEIGHT / p.size.h;
  int before = (brush_size - 1) / 2, after = brush_size / 2;
  for (int yy = y - before; yy <= y + after; yy++)
    for (int xx = x - before; xx <= x + after; xx++) {
      if (xx >= 0 && xx < PAINT_WIDTH && yy >= 0 && yy < PAINT_HEIGHT)
        pixel_set(paint, xx, yy, erase ? 0 : theme == THEME_SYSTEM3 ? 1 : ink);
    }
  paint_dirty=true;
  return true;
}
static void paint_at(void) {
  if (paint_dab())
    dirty();
}

static void paint_canvas_click(bool dbl){
 (void)dbl;if(!contact){paint_mode_reset();memcpy(undo,paint,sizeof paint);undo_valid=true;paint_at();redraw();}
}

#include "toasters.inc"
static void saver_stop(void){if(saver_timer)app_timer_cancel(saver_timer);saver_timer=NULL;saver_active=false;redraw();}
static void saver_tick(void*u){(void)u;saver_timer=NULL;if(!saver_active)return;toaster_step();redraw();saver_timer=app_timer_register(125,saver_tick,NULL);if(!saver_timer)saver_stop();}
static void saver_start(void){terminal_cancel();editor_stop();cancel();title_drag_cancel();paint_mode_reset();window_mode_cancel();saver_stop();about_dialog=false;menu=-1;toaster_reset();saver_active=true;saver_timer=app_timer_register(125,saver_tick,NULL);if(!saver_timer)saver_active=false;redraw();}
static void click(bool dbl) {
  if(resize_latched_app>=0&&!window_gesture_allowed())window_mode_cancel();
  if(resize_latched_app>=0){window_control_action(resize_latched_app,mouse,dbl);redraw();return;}
  if (haptic)
    vibes_short_pulse();
  if(clock_alarms.ringing>=0||(top()==7&&clock_edit>=0)){clock_extras_click(mouse);redraw();return;}
  if(move_dialog){move_dialog_click(mouse);redraw();return;}
  if(about_dialog){about_dialog=false;redraw();return;}
  if (message[0]) {
    if (confirm_action && mouse.y >= 123) {
      bool yes = mouse.x >= 100;
      int action = confirm_action;
      confirm_action = 0;
      message[0] = 0;
      if(action==20){term_confirm(&terminal,yes);terminal_schedule();redraw();return;}
      if (yes) {
        if (action == 1) {
          memcpy(undo, paint, sizeof(paint));
          undo_valid = true;
          memset(paint, 0, sizeof(paint));
          paint_dirty=true;dirty();
        } else if (action == 3) {
          editor_stop();note[0]=0;note_changed();
          caret = scroll = 0;
          document_dirty = documents_ready;
          dirty();
        } else if (action == 2) {
          if (trash & 2)
            memset(paint, 0, sizeof(paint));
          trash = 0;
          dirty();
        } else if (action == 4)
          delete_document();
      }
    } else if (!confirm_action)
      message[0] = 0;
    redraw();
    return;
  }
  if (theme_chooser) {
    for (int i = 0; i < 2; i++) if (inside(theme_font_button(i), mouse)) {
      select_typeface(i); return;
    }
    for(int i=0;i<3;i++)if(inside(theme_size_button(i),mouse)){select_font_size(i);return;}
    for (int slot = 0; slot < THEME_VISIBLE && slot + theme_scroll < editor_theme_count(); slot++)
      if (inside(theme_row(slot), mouse)) {
        select_editor_theme(slot + theme_scroll);
        return;
      }
    if (inside(theme_footer(0), mouse))
      theme_scroll = clamp(theme_scroll - 1, 0, theme_max_scroll());
    else if (inside(theme_footer(1), mouse))
      theme_scroll = clamp(theme_scroll + 1, 0, theme_max_scroll());
    else if (inside(theme_footer(2), mouse)) {
      theme_chooser = false;
      focus = 2;
      mouse = center(top()==8?terminal_tool(2):code_tool(2));
    }
    redraw();
    return;
  }
  if (name_dialog && !inside(keyboard_panel(), mouse)) {
    if (inside(GRect(15, 103, 72, 23), mouse)) {
      name_dialog = 0;
      keyboard = false;
    } else if (inside(GRect(112, 103, 72, 23), mouse))
      commit_filename();
    else if (inside(GRect(13, 65, 174, 25), mouse)) {
      int x = mouse.x - 16, index = 0;
      while (filename[index] && x > note_advance(filename[index]) / 2) {
        x -= note_advance(filename[index]);
        index++;
      }
      filename_caret = index;
    }
    redraw();
    return;
  }
  if (menu >= 0) {
    int bar = menu_bar_hit(mouse);
    if (bar >= 0) {
      menu = menu == bar ? -1 : bar;
      focus = 0;
      redraw();
      return;
    }
    int kind = menu, chosen = -1;
    for (int i = 0; menu_label(i); i++)
      if (inside(menu_row(kind, i), mouse)) {
        if (menu_enabled(kind, i))
          chosen = i;
        break;
      }
    menu = -1;
    if (chosen >= 0)
      menu_action(kind, chosen);
    redraw();
    return;
  }
  if (mouse.y < 18) {
    menu = menu_bar_hit(mouse);
    focus = 0;
    redraw();
    return;
  }
  if (keyboard && inside(keyboard_panel(), mouse)) {
    int i = keyboard_hit(mouse);
    if (i >= 0 && i < 30) {
      char ch = keyboard_character(i);
      edit(shift ? toupper((unsigned char)ch) : ch);
    } else
      switch (i - 30) {
      case 0:
        shift = !shift;
        break;
      case 1:
        if (!symbols) {
          symbols = true;
          symbols_extra = false;
        } else if (!symbols_extra)
          symbols_extra = true;
        else
          symbols = symbols_extra = false;
        break;
      case 2:
        edit(' ');
        break;
      case 3:
        edit(8);
        break;
      case 4:
        edit('\n');
        break;
      case 6:
        if (!name_dialog) edit('\t');
        break;
      case 5:
        if (name_dialog)
          commit_filename();
        else
          keyboard = false;
        break;
      }
    if (!name_dialog&&top()!=8)
      note_ensure_caret();
    redraw();
    return;
  }
  for (int j = count - 1; j >= 0; j--) {
    int a = stack[j];
    if (!inside(frames[a], mouse))
      continue;
    raise_app(a);
    GRect r = frames[a];
    if(!dbl&&inside(wg_grip(r),mouse))tap_resize_app=a;
    if(window_control_action(a,mouse,dbl)){if(!dbl&&inside(wg_zoom(r),mouse))tap_zoom_app=a;if(resize_latched_app>=0)paint_mode_reset();if((a==2||a==5)&&(r.size.w!=frames[a].size.w||r.size.h!=frames[a].size.h))note_ensure_caret();redraw();return;}
    if(mouse.y<r.origin.y+18){if(window_title_hit(a,mouse)){if(dbl)window_zoom_toggle(a);else tap_title_app=a;}if(a==2||a==5)note_ensure_caret();redraw();return;}
    if (a == 0) {
      if (inside(finder_parent(), mouse))
        finder_go_parent();
      else if (inside(finder_arrow(0), mouse))
        finder_scroll = clamp(finder_scroll - 1, 0, finder_count() - 1);
      else if (inside(finder_arrow(1), mouse)) {
        finder_scroll++;
        finder_reveal(finder_scroll + finder_visible() - 1);
      } else
        for (int slot = 0;
             slot < finder_visible() && slot + finder_scroll < finder_count();
             slot++)
          if (inside(finder_row(slot), mouse)) {
            selection = slot + finder_scroll;
            if (dbl)
              open_selected();
            break;
          }
    }
    if(a==8){terminal_click();redraw();return;}
    if (a == 1) {
      for (int i = 0; i < 18; i++)
        if (inside(calc_key(i), mouse)) {
          calculate(keys[i]);
          break;
        }
    }
    if (a == 2) {
      if (inside(note_tool(0), mouse)) {
        keyboard = !keyboard;
        note_ensure_caret();
      } else if (inside(note_tool(1), mouse))
        scroll = note_previous_line(scroll);
      else if (inside(note_tool(2), mouse))
        scroll = note_next_line(scroll);
      else if (inside(note_area(), mouse)) {
        caret = note_hit(mouse);
        note_ensure_caret();
      }
    }
    if (a == 5) {
      int tool = -1;
      for (int i = 0; i < 6; i++)
        if (inside(code_tool(i), mouse)) {
          tool = i;
          break;
        }
      switch (tool) {
      case 0:
        keyboard = !keyboard;
        code_output_view = false;
        note_ensure_caret();
        break;
      case 1:
        editor_run();
        break;
      case 2:
        open_theme_chooser();
        break;
      case 3:
        code_output_view = !code_output_view;
        break;
      case 4:
        if (code_output_view)
          output_scroll =
              clamp(output_scroll - 50, 0, strlen(code_runtime.output));
        else
          scroll = note_previous_line(scroll);
        break;
      case 5:
        if (code_output_view)
          output_scroll =
              clamp(output_scroll + 50, 0, strlen(code_runtime.output));
        else
          scroll = note_next_line(scroll);
        break;
      default:
        if (!code_output_view && inside(note_area(), mouse)) {
          caret = note_hit(mouse);
          note_ensure_caret();
        }
        break;
      }
    }
    if(a==7)clock_extras_click(mouse);
    if (a == 6) {
      for (int i=0;i<3;i++) if (inside(calendar_tool(i),mouse)) {
        if (i==2) calendar_refresh();
        else calendar_shift_month(&calendar_year,&calendar_month,i?1:-1);
      }
    }
    if (a == 3) {
      int tool = -1;
      for (int i = 0; i < 5; i++)
        if (inside(paint_tool(i), mouse)) {
          tool = i;
          break;
        }
      if (tool >= 0) {
        switch (tool) {
        case 0:
          erase = !erase;
          break;
        case 1: {
          int i = 0;
          while (i < 3 && brush_sizes[i] != brush_size)
            i++;
          brush_size = brush_sizes[(i + 1) % 4];
          dirty();
          break;
        }
        case 2:
          if (undo_valid) {
            undo_paint();
            dirty();
          }
          break;
        case 3:
          request_clear(1);
          break;
        case 4:
          save_now(NULL);
          break;
        }
      } else {
        bool swatch = false;
        for (int i = 0; i < (theme == THEME_MACOS9 ? PALETTE_COUNT : 2); i++)
          if (inside(paint_swatch(i), mouse)) {
            if (theme == THEME_MACOS9) {
              ink = i;
              erase = false;
            } else
              erase = i == 0;
            dirty();
            swatch = true;
            break;
          }
        if (!swatch && inside(paint_image(), mouse)) paint_canvas_click(dbl);
      }
    }
    if(a==4)cp_click(mouse);

    redraw();
    return;
  }
  desktop_selection = -1;
  for (int i = 0; i < 2; i++)
    if (inside(desktop_item(i), mouse)) {
      desktop_selection = i;
      if (dbl) {
        if (i == 0) {
          folder = 0;
          selection = -1;
          raise_app(0);
        } else if(has_trash()){folder=3;selection=-1;finder_scroll=0;raise_app(0);}
        else
          snprintf(message, sizeof(message), "Trash is empty.");
      }
      break;
    }
  redraw();
}

static bool window_gesture_allowed(void){return !theme_chooser&&!move_dialog&&!name_dialog&&!about_dialog&&clock_alarms.ringing<0&&!(top()==7&&clock_edit>=0)&&menu<0&&!message[0]&&!(keyboard&&inside(keyboard_panel(),mouse));}
static bool paint_gesture_allowed(void){return top()==3&&resize_latched_app<0&&window_gesture_allowed();}

static void begin_paint_stroke(void) {paint_candidate_cancel();tap_cancel();held=painting_contact=true;memcpy(undo,paint,sizeof paint);undo_valid=true;paint_at();}
static void hold(void *u) {
  (void)u;
  hold_timer = NULL;
  if (!contact || moved || theme_chooser || move_dialog || clock_alarms.ringing>=0 || (top()==7 && clock_edit>=0) || name_dialog || about_dialog || menu >= 0 ||
      (keyboard && inside(keyboard_panel(), mouse)) || message[0])
    return;
  int a = top();
  for (int j = count - 1; j >= 0; j--)
    if (inside(frames[stack[j]], mouse)) {
      a = stack[j];
      raise_app(a);
      break;
    }
  if(window_hold_control(a)){held=true;return;}
  if (a >= 0 && inside(frames[a], mouse) && mouse.y < frames[a].origin.y + 17 &&
      mouse.x > frames[a].origin.x + 20) {
    held = true;
    dragging = a;
    anchor = GPoint(mouse.x - frames[a].origin.x, mouse.y - frames[a].origin.y);
  }
}
static void cancel(void) {
  if (hold_timer)
    app_timer_cancel(hold_timer);
  hold_timer = NULL;
  contact = held = moved = false;
  dragging = title_drag_candidate = -1;
  painting_contact = paint_armed = false;
  window_cancel_control();
}
#if defined(PBL_TOUCH)
static void touch(const TouchEvent *e, void *u) {
  (void)u;
  if(saver_active||saver_consuming){if(saver_active){saver_stop();cancel();saver_consuming=true;}if(e->type==TouchEvent_Liftoff)saver_consuming=false;return;}
  if (e->non_navigational || !touch_service_is_enabled()) {
    cancel();paint_mode_reset();window_mode_cancel();
    return;
  }
  GPoint p = GPoint(e->x, e->y);
  if (e->type == TouchEvent_Touchdown) {
    cancel();
    bool paired=last_click_valid&&abs(mouse.x-click_point.x)<6&&abs(mouse.y-click_point.y)<6;
    bool resize_second=window_gesture_allowed()&&paired&&(resize_latched_app>=0||(top()>=0&&tap_resize_app==top()&&inside(wg_grip(frames[top()]),mouse)));
    bool title_second=window_gesture_allowed()&&paired&&top()>=0&&tap_title_app==top()&&window_title_hit(top(),mouse);
    bool on_canvas=paint_gesture_allowed()&&inside(paint_image(),mouse);
    bool second=on_canvas&&paint_candidate&&last_click_valid&&paint_candidate_id==active_paint_id&&abs(mouse.x-click_point.x)<6&&abs(mouse.y-click_point.y)<6;
    if(!window_gesture_allowed())window_mode_cancel();
    contact=true;last=start=p;paint_candidate=false;paint_pen_down=false;
    if(resize_second){int app=top();tap_cancel();paint_mode_reset();window_control_action(app,mouse,true);held=true;}
    else if(title_second){tap_cancel();title_drag_candidate=top();anchor=GPoint(mouse.x-frames[top()].origin.x,mouse.y-frames[top()].origin.y);}
    else if(second){paint_pen_down=true;paint_armed=true;begin_paint_stroke();}
    else hold_timer=app_timer_register(400,hold,NULL);
    return;
  }
  if (!contact)
    return;
  if (e->type == TouchEvent_PositionUpdate) {
    int dx = p.x - last.x, dy = p.y - last.y;
    if (abs(p.x - start.x) > 5 || abs(p.y - start.y) > 5) {
      moved = true;paint_candidate_cancel();tap_cancel();
      if (hold_timer) {
        app_timer_cancel(hold_timer);
        hold_timer = NULL;
      }
    }
    GPoint old = mouse;
    if(resize_latched_app>=0&&!window_gesture_allowed())window_mode_cancel();
    if((paint_armed||painting_contact)&&!paint_gesture_allowed()){paint_armed=painting_contact=false;paint_mode_reset();}
    mouse.x = clamp(mouse.x + dx * speed, 0, 199);
    mouse.y = clamp(mouse.y + dy * speed, 0, 227);
    if(title_drag_candidate>=0){if(!window_gesture_allowed()||top()!=title_drag_candidate)title_drag_cancel();else if(moved){held=true;dragging=title_drag_candidate;}}
    if((held||(resize_latched_app>=0&&moved))&&window_motion_control()){if(resize_app==2||resize_app==5)note_ensure_caret();}
    else if (held && dragging >= 0) {
      frames[dragging].origin.x =
          clamp(mouse.x - anchor.x, 0, 200 - frames[dragging].size.w);
      frames[dragging].origin.y =
          clamp(mouse.y - anchor.y, 18,
                keyboard && (dragging == 2 || dragging == 5 || dragging==8) ? 31 : 210);
    } else if (held && painting_contact && top() == 3) {
      int steps = abs(mouse.x - old.x) > abs(mouse.y - old.y)
                      ? abs(mouse.x - old.x)
                      : abs(mouse.y - old.y);
      GPoint end = mouse;
      bool changed = false;
      for (int i = 1; i <= steps; i++) {
        mouse = GPoint(old.x + (end.x - old.x) * i / steps,
                       old.y + (end.y - old.y) * i / steps);
        changed = paint_dab() || changed;
      }
      mouse = end;
      if (changed)
        dirty();
    }
    last = p;
    redraw();
  }
  if (e->type == TouchEvent_Liftoff) {
    if(title_drag_candidate>=0){int app=title_drag_candidate;if(!moved&&dragging<0)window_zoom_toggle(app);tap_cancel();cancel();if(app==2||app==5)note_ensure_caret();redraw();return;}
    bool painted=painting_contact;
    if (!held && !moved) {
      bool dbl=last_click_valid&&abs(mouse.x-click_point.x)<6&&abs(mouse.y-click_point.y)<6;
      bool zoom_pair=dbl&&tap_zoom_app>=0&&tap_zoom_app==top();
      tap_cancel();
      if(!zoom_pair)click(dbl);
      if(!dbl&&!saver_active){last_click_valid=true;click_point=mouse;tap_timer=app_timer_register(double_ms,tap_expire,NULL);paint_candidate=paint_gesture_allowed()&&inside(paint_image(),mouse);paint_candidate_id=active_paint_id;}
    }
    if(painted)paint_mode_reset();
    cancel();redraw();
  }
}
#endif
static void select_click(ClickRecognizerRef r, void *u) {
  if(saver_active){saver_stop();return;}
  (void)r;
  (void)u;
  int a=top();click(a>=0&&(inside(wg_zoom(frames[a]),mouse)||inside(wg_close(frames[a]),mouse))?false:true);
}
static void back(ClickRecognizerRef r, void *u) {
  if(top()==8&&(terminal.busy||terminal.waiting)){terminal_interrupt();message[0]=0;confirm_action=0;redraw();return;}
  if(saver_active){saver_stop();return;}
  (void)r;
  (void)u;
  if(clock_alarms.ringing<0&&(title_drag_candidate>=0||dragging>=0||resize_latched_app>=0)){title_drag_cancel();tap_cancel();window_mode_cancel();redraw();return;}
  if((top()==7||clock_alarms.ringing>=0)&&clock_extras_back()){redraw();return;}
  if(move_dialog_back()){redraw();return;}
  if(about_dialog){about_dialog=false;redraw();return;}
  if (message[0]) {
    message[0] = 0;
    confirm_action = 0;
  } else if (theme_chooser) {
    theme_chooser = false;
    focus = 2;
    mouse = center(top()==8?terminal_tool(2):code_tool(2));
  } else if (name_dialog) {
    name_dialog = 0;
    keyboard = false;
  } else if (menu >= 0)
    menu = -1;
  else if (keyboard)
    keyboard = false;
  else if(top()==4&&cp_back())return;
  else if (count)
    close_app();
  else {
    menu = 0;
    focus = 0;
  }
  redraw();
}
static int navigation_count(void) {
  if(clock_alarms.ringing>=0||(top()==7&&clock_edit>=0))return clock_extras_count();
  if(move_dialog)return move_count();
  if (theme_chooser)
    return editor_theme_count() + 5;
  if (menu >= 0) {
    int n = 0;
    while (menu_label(n))
      n++;
    return n ? n : 1;
  }
  if (keyboard)
    return KEYBOARD_KEYS;
  switch (top()) {
  case 0:
    return finder_count() + 3;
  case 1:
    return 18;
  case 2:
    return 3;
  case 3:
    return 6 + (theme == THEME_MACOS9 ? PALETTE_COUNT : 2);
  case 4:
    return cp_count();
  case 5:
    return 6;
  case 6:
    return 3;
  case 7:
    return clock_extras_count();
  case 8: return 6;
  default:
    return 3;
  }
}
static void cycle(ClickRecognizerRef r, void *u) {
  if(saver_active){saver_stop();return;}
  (void)u;
  int d = click_recognizer_get_button_id(r) == BUTTON_ID_DOWN ? 1 : -1;
  int targets = navigation_count();
  focus = ((focus % targets) + d + targets) % targets;
  int a = top();
  if(clock_alarms.ringing>=0||(top()==7&&clock_edit>=0)){mouse=clock_extras_target(focus);redraw();return;}
  if(move_dialog){mouse=move_target(focus);redraw();return;}
  if (theme_chooser) {
    if (focus < 2) mouse = center(theme_font_button(focus));
    else if(focus<5)mouse=center(theme_size_button(focus-2));
    else {
      reveal_theme(focus - 5);
      mouse = center(theme_row(focus - 5 - theme_scroll));
    }
    redraw();
    return;
  }
  if (menu >= 0) {
    int n = 0;
    while (menu_label(n))
      n++;
    mouse = center(menu_row(menu, focus % (n ? n : 1)));
  } else if (keyboard)
    mouse = center(keyboard_key(focus % KEYBOARD_KEYS));
  else if (a == 1)
    mouse = center(calc_key(focus % 18));
  else if (a == 0) {
    if (focus < finder_count()) {
      finder_reveal(focus);
      mouse = center(finder_row(focus - finder_scroll));
    } else if (focus == finder_count()+2)
      mouse = center(finder_parent());
    else
      mouse = center(finder_arrow(focus - finder_count()));
  } else if (a == 4)
    mouse = cp_target(focus % cp_count());
  else if (a == 2)
    mouse = center(note_tool(focus % 3));
  else if (a == 7)
    mouse = clock_extras_target(focus);
  else if (a == 6)
    mouse = center(calendar_tool(focus % 3));
  else if (a == 5)
    mouse = center(code_tool(focus % 6));
  else if(a==8)mouse=center(terminal_tool(focus%6));
  else if (a == 3) {
    int n = theme == THEME_MACOS9 ? PALETTE_COUNT : 2, i = focus % (6 + n);
    mouse = i == 5 + n ? paint_point(PAINT_WIDTH / 2, PAINT_HEIGHT / 2)
                       : center(i < 5 ? paint_tool(i) : paint_swatch(i - 5));
  } else
    mouse = focus % 3 == 2 ? center(menu_bar_item(0))
                           : center(desktop_item(focus % 3));
  redraw();
}
static void clicks(void *u) {
  (void)u;
  window_single_click_subscribe(BUTTON_ID_SELECT, select_click);
  window_single_click_subscribe(BUTTON_ID_BACK, back);
  window_single_repeating_click_subscribe(BUTTON_ID_UP, 180, cycle);
  window_single_repeating_click_subscribe(BUTTON_ID_DOWN, 180, cycle);
}
static void load(Window *w) {
  canvas = layer_create(layer_get_bounds(window_get_root_layer(w)));
  layer_set_update_proc(canvas, draw);
  layer_add_child(window_get_root_layer(w), canvas);
}
static void unload(Window *w) {
  (void)w;
  layer_destroy(canvas);
  canvas = NULL;
}
static void saver_focus(bool focused){if(!focused){terminal_cancel();saver_stop();saver_consuming=false;}}
static void disappear(Window *w) {
  terminal_cancel();
  saver_stop();saver_consuming=false;
  paint_mode_reset();window_mode_cancel();
  (void)w;
  editor_stop();
  cancel();
  save_now(NULL);
}
static void init(void) {
  term_init(&terminal,&documents,&code_runtime,terminal_date);
  saver_stop();saver_consuming=false;
#if defined(PBL_SDK_3)
 app_focus_service_subscribe(saver_focus);
#endif
  editor_stop();note_changed();
  APP_LOG(APP_LOG_LEVEL_INFO, "Persistence capacity: %lu bytes",
          (unsigned long)persist_get_max_size());
  if(prefs_load(&preferences,note,paint)) {
    speed=preferences.speed;pattern=preferences.pattern;haptic=preferences.haptic;trash=preferences.trash;
    theme=preferences.theme==THEME_MACOS9?THEME_MACOS9:THEME_SYSTEM3;ink=preferences.ink;brush_size=preferences.brush;
    mac_wallpaper=preferences.mac_wallpaper;time12=preferences.time12;editor_dark=preferences.editor_dark;editor_mono=preferences.editor_mono;editor_typeface=preferences.editor_font;terminal_typeface=preferences.terminal_font;editor_size=preferences.editor_size;terminal_size=preferences.terminal_size;circle_mark=preferences.circle_mark;double_ms=preferences.double_ms;active_paint_id=preferences.active_paint_id;
  } else {size_t n=load_builtin(2,message,sizeof message-1);message[n]=0;}
  documents_init();
  caret = strlen(note);
  for (int i = 0; i < N; i++)
    frames[i] = default_frame(i);
  window = window_create();
  window_set_click_config_provider(window, clicks);
  window_set_window_handlers(
      window,
      (WindowHandlers){.load = load, .unload = unload, .disappear = disappear});
#if defined(PBL_TOUCH)
  window_set_touch_bridge_disabled(window, true);
  app_touch_navigation_enable(true);
  touch_service_subscribe(touch, NULL);
#endif
  window_stack_push(window, false);
  transfer_setup();
  tick_timer_service_subscribe(MINUTE_UNIT, minute_tick);
  clock_extras_init();
  clock_alarms.io.ring=app_alarm_ring;
}
static void deinit(void) {
  terminal_cancel();
  content_font_unload();
#if defined(PBL_SDK_3)
 app_focus_service_unsubscribe();
#endif
  saver_stop();saver_consuming=false;
  paint_mode_reset();window_mode_cancel();
  clock_extras_shutdown();
  tick_timer_service_unsubscribe();
  transfer_shutdown();
  editor_stop();
  cancel();
  if (save_timer)
    app_timer_cancel(save_timer);
  save_timer = NULL;
  save_now(NULL);
#if defined(PBL_TOUCH)
  touch_service_unsubscribe();
  app_touch_navigation_enable(false);
#endif
  window_destroy(window);
}
int main(void) {
  init();
  app_event_loop();
  deinit();
  return 0;
}
