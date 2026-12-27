#pragma once
#include <assert.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#ifndef APP_SHARED_STORAGE
#define APP_SHARED_STORAGE 1
#endif
uint8_t storage[4096][256];
int lengths[4096], fail_after = -1, writes;
size_t storage_capacity = 1048576;
#define main watch_main
#include "../src/c/main.c"
#undef main
static void fixture_reset(bool fresh) {
  saver_stop();saver_consuming=false;
  cancel();paint_mode_reset();
  editor_stop();
  clock_extras_shutdown();
  if (save_timer)
    app_timer_cancel(save_timer);
  save_timer = NULL;
  if (fresh) {
    memset(storage, 0, sizeof(storage));
    memset(lengths, 0, sizeof(lengths));
  }
  fail_after = -1;
  writes = 0;
  storage_capacity = 1048576;
  count = 0;
  menu = -1;
  folder = 0;
  selection = -1;
  focus = 0;
  directory_id = 0;
  desktop_selection = -1;
  name_dialog = 0;
  move_dialog = false;
  theme_chooser = about_dialog = time12 = false;
  keyboard = shift = symbols = symbols_extra = false;
  message[0] = 0;
  confirm_action = 0;
  active_file_id = active_file_revision = active_paint_id =
      active_paint_revision = 0;
  document_dirty = documents_dirty = paint_dirty = false;
  documents_ready = documents_loading = documents_initialized = false;
  memset(note, 0, sizeof(note));
  memset(paint, 0, sizeof(paint));
  memset(undo, 0, sizeof(undo));
  undo_valid = false;
  memset(&preferences, 0, sizeof(preferences));
  tf_init(&documents);
  ink = 1;
  brush_size = 1;
  erase = false;
  theme = THEME_SYSTEM3;
  speed = 1;
  haptic = false;
  editor_dark = 0;
  editor_mono = 0;
  editor_typeface = 0;
  terminal_typeface = 1;
  editor_size = terminal_size = 0;
  circle_mark = 0;
  caret = scroll = 0;
  finder_scroll = 0;
  text_view = 2;
  mouse = GPoint(100, 110);
  memset(window_zoom,0,sizeof window_zoom);memset(window_restore,0,sizeof window_restore);
  timer_count = 0;
  memset(timers, 0, sizeof(timers));
  init();
  message[0] = 0;
  assert(documents_ready);
}
static void fixture_touch(GPoint point) {
  mouse = point;
  TouchEvent event = {.type = TouchEvent_Touchdown, .x = 50, .y = 50};
  touch(&event, NULL);
  event.type = TouchEvent_Liftoff;
  touch(&event, NULL);
}
static int fixture_row(uint32_t id) {
  for (int i = 0; i < document_count(); i++) {
    const TextFile *f = document_at(i);
    if (f && f->id == id)
      return i;
  }
  return -1;
}
static void fixture_finder(uint32_t parent) {
  message[0] = 0;
  keyboard = false;
  menu = -1;
  folder = 2;
  directory_id = parent;
  selection = -1;
  finder_scroll = 0;
  raise_app(0);
}
static uint32_t fixture_lookup(const char *path) {
  const TextFile *f = NULL;
  assert(tf_lookup(&documents, path, &f) == TF_OK);
  return f->id;
}
static uint32_t fixture_name(int action, uint32_t source, const char *name) {
  begin_filename(action, source);
  assert(name_dialog == action);
  strcpy(filename, name);
  filename_caret = strlen(filename);
  assert(commit_filename());
  assert(!name_dialog);
  message[0] = 0;
  if (top() == 3)
    return active_paint_id;
  if (top() == 2 || top() == 5)
    return active_file_id;
  if (action == 4)
    return directory_id;
  if (action == 3)
    return source;
  assert(false);
  return 0;
}
static void fixture_confirm_delete(uint32_t id) {
  TextFile *f = file_by_id(id);
  assert(f);
  fixture_finder(f->parent);
  selection = fixture_row(id);
  assert(selection >= 0);
  request_delete();
  assert(confirm_action == 4);
  fixture_touch(GPoint(140, 137));
  assert(!confirm_action);
}

/* Run elapsed-time callbacks in deadline order. A timer is deactivated before
 * invocation, exactly once; cancelled holds never fire after Liftoff. */
static void fixture_advance(uint32_t elapsed){
 uint32_t end=clock_ms+elapsed;unsigned fired=0;
 for(;;){AppTimer *next=NULL;for(int i=0;i<64;i++)if(timers[i].active&&timers[i].due_ms<=end&&(!next||timers[i].due_ms<next->due_ms))next=&timers[i];if(!next)break;assert(++fired<10000);clock_ms=next->due_ms;void(*fn)(void*)=next->callback;void *context=next->context;next->active=false;fn(context);}
 clock_ms=end;
}
