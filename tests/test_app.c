#include "app_v2_fixture.h"
static void button_step(int id) {
  cycle((ClickRecognizerRef)(intptr_t)id, NULL);
}
static void calc_input(const char *input) {
  calculate('C');
  while (*input)
    calculate(*input++);
}
static void gesture(TouchEventType kind, int x, int y) {
  TouchEvent e = {.type = kind, .x = x, .y = y};
  touch(&e, NULL);
}
static void assert_blank_paint(void) {
  for (unsigned i = 0; i < sizeof paint; i++)
    assert(!paint[i]);
}
static void paint_test_prepare(int style) {
  cancel();
  paint_mode_reset();
  theme = style;
  raise_app(3);
  memset(paint, 0, sizeof paint);
  undo_valid = false;
  erase = false;
  brush_size = 1;
  ink = style ? 5 : 1;
  mouse = paint_point(20, 20);
}
static void first_paint_tap(void) {
  gesture(TouchEvent_Touchdown, 50, 50);
  gesture(TouchEvent_Liftoff, 50, 50);
  assert(paint_candidate && !paint_pen_down && !painting_contact);
}
static void paint_contact_tests(int style) {
  fixture_reset(true);
  paint_test_prepare(style);
  /* A long first drag only moves the pointer. No sticky pen is armed. */
  gesture(TouchEvent_Touchdown, 50, 50);
  fixture_advance(450);
  gesture(TouchEvent_PositionUpdate, 70, 50);
  gesture(TouchEvent_Liftoff, 70, 50);
  assert(!paint_pen_down && !painting_contact && !paint_candidate);
  assert_blank_paint();
  /* First-tap jitter stays a tap; second contact immediately draws its dot. */
  for (int jitter = 1; jitter <= 4; jitter++) {
    paint_test_prepare(style);
    gesture(TouchEvent_Touchdown, 50, 50);
    gesture(TouchEvent_PositionUpdate, 50 + jitter, 50);
    fixture_advance(25);
    gesture(TouchEvent_Liftoff, 50 + jitter, 50);
    assert(paint_candidate && !paint_pen_down);
    assert_blank_paint();
    fixture_advance(20);
    gesture(TouchEvent_Touchdown, 50, 50);
    assert(paint_pen_down && painting_contact && undo_valid);
    int marked = 0;
    for (int y = 0; y < 64; y++)
      for (int x = 0; x < 96; x++)
        marked += pixel_get(paint, x, y) != 0;
    assert(marked == 1);
    gesture(TouchEvent_PositionUpdate, 65, 50);
    gesture(TouchEvent_Liftoff, 65, 50);
    assert(!paint_pen_down && !painting_contact && !paint_candidate);
    unsigned char stroke[PAINT_BYTES];
    memcpy(stroke, paint, sizeof stroke);
    gesture(TouchEvent_Touchdown, 50, 50);
    gesture(TouchEvent_PositionUpdate, 70, 50);
    gesture(TouchEvent_Liftoff, 70, 50);
    assert(!memcmp(stroke, paint, sizeof stroke));
    undo_paint();
    assert_blank_paint();
  }
  /* A quick second tap is a one-shot dot, not a persistent mode toggle. */
  paint_test_prepare(style);
  first_paint_tap();
  fixture_advance(20);
  gesture(TouchEvent_Touchdown, 50, 50);
  assert(paint_pen_down && painting_contact);
  gesture(TouchEvent_Liftoff, 50, 50);
  assert(!paint_candidate && !paint_pen_down && !painting_contact);
  int dots = 0;
  for (int y = 0; y < 64; y++)
    for (int x = 0; x < 96; x++)
      dots += pixel_get(paint, x, y) != 0;
  assert(dots == 1);
  undo_paint();
  assert_blank_paint();
  /* Undo snapshots once for the entire second contact, including every move. */
  paint_test_prepare(style);
  pixel_set(paint, 80, 50, 1);
  unsigned char original[PAINT_BYTES];
  memcpy(original, paint, sizeof original);
  first_paint_tap();
  gesture(TouchEvent_Touchdown, 50, 50);
  for (int x = 52; x <= 92; x += 4)
    gesture(TouchEvent_PositionUpdate, x, 50);
  gesture(TouchEvent_Liftoff, 92, 50);
  assert(undo_valid);
  undo_paint();
  assert(!memcmp(original, paint, sizeof original));
  /* Timer validity is independent of a backwards wall-clock correction. */
  paint_test_prepare(style);
  first_paint_tap();
  uint32_t real_clock = clock_ms;
  clock_ms -= 1000;
  gesture(TouchEvent_Touchdown, 50, 50);
  assert(paint_pen_down && painting_contact);
  gesture(TouchEvent_Liftoff, 50, 50);
  clock_ms = real_clock;
  paint_test_prepare(style);
  first_paint_tap();
  fixture_advance(double_ms + 1);
  assert(!paint_candidate);
  gesture(TouchEvent_Touchdown, 50, 50);
  assert(!paint_pen_down && !painting_contact);
  gesture(TouchEvent_Liftoff, 50, 50);
  assert_blank_paint();
  /* A second contact far from the first tap cannot claim its candidate. */
  paint_test_prepare(style);
  first_paint_tap();
  mouse = paint_point(70, 50);
  gesture(TouchEvent_Touchdown, 50, 50);
  assert(!paint_pen_down && !painting_contact);
  gesture(TouchEvent_Liftoff, 50, 50);
  assert_blank_paint();
  paint_test_prepare(style);
  mouse = GPoint(80, 68);
  fixture_touch(mouse);
  assert(!paint_candidate);
  mouse = paint_point(20, 20);
  gesture(TouchEvent_Touchdown, 50, 50);
  assert(!paint_pen_down);
  gesture(TouchEvent_Liftoff, 50, 50);
  assert_blank_paint();
  /* Hardware Select produces exactly one dot and never makes future contacts
   * draw. */
  paint_test_prepare(style);
  select_click(NULL, NULL);
  assert(!paint_pen_down && !painting_contact && !paint_candidate);
  unsigned char dot[PAINT_BYTES];
  memcpy(dot, paint, sizeof dot);
  assert(memcmp(dot, (unsigned char[PAINT_BYTES]){0}, sizeof dot));
  gesture(TouchEvent_Touchdown, 50, 50);
  gesture(TouchEvent_PositionUpdate, 70, 50);
  gesture(TouchEvent_Liftoff, 70, 50);
  assert(!memcmp(dot, paint, sizeof dot));
  undo_paint();
  assert_blank_paint();
  /* The eraser's 5px brush clips at the canvas edge, with one complete Undo. */
  paint_test_prepare(style);
  memset(paint, 0x11, sizeof paint);
  memcpy(original, paint, sizeof original);
  erase = true;
  brush_size = 5;
  mouse = paint_point(0, 0);
  first_paint_tap();
  gesture(TouchEvent_Touchdown, 50, 50);
  assert(paint_pen_down && painting_contact);
  gesture(TouchEvent_PositionUpdate, 56, 50);
  gesture(TouchEvent_Liftoff, 56, 50);
  assert(pixel_get(paint, 0, 0) == 0 && !paint_pen_down);
  undo_paint();
  assert(!memcmp(original, paint, sizeof original));
  /* Modal, app, document and disabled-touch transitions clear
   * candidates/strokes. */
  paint_test_prepare(style);
  first_paint_tap();
  raise_app(0);
  assert(!paint_candidate && !paint_pen_down);
  raise_app(3);
  mouse = paint_point(20, 20);
  first_paint_tap();
  assert(open_painting(active_paint_id));
  assert(!paint_candidate && !paint_pen_down);
  mouse = paint_point(20, 20);
  first_paint_tap();
  menu_action(0, 0);
  assert(about_dialog && !paint_candidate && !paint_pen_down);
  about_dialog = false;
  mouse = paint_point(20, 20);
  first_paint_tap();
  gesture(TouchEvent_Touchdown, 50, 50);
  assert(paint_pen_down);
  TouchEvent disabled = {.non_navigational = true,
                         .type = TouchEvent_PositionUpdate};
  touch(&disabled, NULL);
  assert(!paint_candidate && !paint_pen_down && !painting_contact);
  paint_test_prepare(style);
  first_paint_tap();
  touch_enabled = false;
  gesture(TouchEvent_Touchdown, 50, 50);
  assert(!paint_candidate && !paint_pen_down);
  touch_enabled = true;
  /* Keep existing palette and brush-control coverage. */
  paint_test_prepare(style);
  for (int i = 0; i < (style ? PALETTE_COUNT : 2); i++) {
    fixture_touch(center(paint_swatch(i)));
    if (style)
      assert(ink == i && !erase);
    else
      assert(erase == (i == 0));
  }
  brush_size = 1;
  for (int i = 0; i < 4; i++) {
    fixture_touch(center(paint_tool(1)));
    assert(brush_size == brush_sizes[(i + 1) % 4]);
  }
  paint_mode_reset();
}
static void desktop_double_tap_tests(void) {
  for(int style=0;style<2;style++) {
    fixture_reset(true);theme=style;
    GPoint disk=center(desktop_item(0)),bin=center(desktop_item(1));
    fixture_touch(disk);assert(top()==-1&&desktop_selection==0);
    fixture_advance(30);fixture_touch(disk);
    assert(top()==0&&folder==0); /* Desktop has no zoom owner: -1 must not suppress open. */
    fixture_reset(true);theme=style;
    fixture_touch(bin);assert(top()==-1&&!message[0]);
    fixture_advance(30);fixture_touch(bin);
    assert(strstr(message,"Trash is empty")!=NULL);
    fixture_reset(true);theme=style;
    fixture_touch(disk);fixture_advance(double_ms+1);fixture_touch(disk);
    assert(top()==-1);fixture_advance(30);fixture_touch(disk);assert(top()==0);
    fixture_reset(true);theme=style;
    fixture_touch(disk);fixture_advance(30);fixture_touch(bin);
    assert(top()==-1&&!message[0]);fixture_advance(30);fixture_touch(bin);
    assert(strstr(message,"Trash is empty")!=NULL);
  }
}
int main(void) {
  desktop_double_tap_tests();
  paint_contact_tests(0);
  paint_contact_tests(1);
  fixture_reset(true);
  raise_app(0);
  folder = 0;
  mouse = center(finder_row(0));
  fixture_touch(mouse);
  fixture_advance(30);
  fixture_touch(mouse);
  assert(folder == 1);
  fixture_reset(true);
  calc_input("7+8=");
  assert(!strcmp(number, "15"));
  calc_input("0.1+0.2=");
  assert(!strcmp(number, "0.3"));
  calc_input("9/0=");
  assert(!strcmp(number, "Error"));
  calculate('2');
  assert(!strcmp(number, "2"));
  calc_input("9999999999");
  assert(!strcmp(number, "999999999"));
  calc_input("2+3*4=");
  assert(!strcmp(number, "20"));
  calc_input("1.1234567");
  assert(!strcmp(number, "1.123456"));
  calc_input("999999999*999999999=");
  assert(!strcmp(number, "Overflow"));
  fixture_reset(true);
  menu_action(0, 0);
  assert(about_dialog && !message[0]);
  fixture_touch(GPoint(100, 110));
  assert(!about_dialog);
  menu_action(0, 0);
  back(NULL, NULL);
  assert(!about_dialog);
  menu_action(0, 0);
  clock_alarms.ringing = 0;
  app_alarm_ring(0);
  assert(!about_dialog);
  clock_alarms.ringing = -1;
  char stamp[16];
  format_time(stamp, sizeof stamp, 0, 5, true);
  assert(!strcmp(stamp, "12:05 AM"));
  format_time(stamp, sizeof stamp, 12, 0, true);
  assert(!strcmp(stamp, "12:00 PM"));
  format_time(stamp, sizeof stamp, 13, 5, true);
  assert(!strcmp(stamp, "1:05 PM"));
  format_time(stamp, sizeof stamp, 23, 59, true);
  assert(!strcmp(stamp, "11:59 PM"));
  fixture_reset(true);
  uint32_t id = active_file_id;
  assert(id);
  for (int app = 2; app <= 5; app += 3) {
    assert(open_document(id, app));
    raise_app(app);
    keyboard = true;
    text_view = app;
    strcpy(note, "ab");
    caret = 1;
    scroll = 0;
    fixture_touch(center(keyboard_key(36)));
    assert(!strcmp(note, "a\tb") && caret == 2);
    assert(note_advance('\t') == 4 * note_advance(' '));
    edit(8);
    assert(!strcmp(note, "ab"));
    focus = 35;
    button_step(BUTTON_ID_DOWN);
    assert(focus == 36 && keyboard_hit(mouse) == 36);
    select_click(NULL, NULL);
    assert(!strcmp(note, "a\tb"));
    button_step(BUTTON_ID_DOWN);
    assert(focus == 0);
    for (int page = 0; page < 3; page++) {
      symbols = page != 0;
      symbols_extra = page == 2;
      note[0] = 0;
      caret = scroll = 0;
      shift = false;
      char expected[31] = {0};
      for (int i = 0; i < 30; i++) {
        expected[i] = keyboard_character(i);
        assert(expected[i]);
        fixture_touch(center(keyboard_key(i)));
        assert(!strcmp(note, expected));
      }
    }
    symbols = symbols_extra = false;
  }
  keyboard = false;
  raise_app(4);
  theme = THEME_MACOS9;
  cp_reset();
  assert(cp_count() == 3);
  cp_click(cp_target(0));
  assert(cp_page == 1);
  menu_action(0, 0);
  back(NULL, NULL);
  assert(!about_dialog && cp_page == 1);
  back(NULL, NULL);
  assert(cp_page == 0 && top() == 4);
  theme = THEME_SYSTEM3;
  focus = 5;
  button_step(BUTTON_ID_DOWN);
  assert(focus == 0);
  button_step(BUTTON_ID_UP);
  assert(focus == 5);
  raise_app(5);
  editor_dark = 6;
  editor_mono = false;
  GColor original = editor_color(2);
  editor_mono = true;
  assert(editor_color(2) == editor_color(1));
  editor_mono = false;
  assert(editor_color(2) == original);
  puts("controller v2 tests passed");
}
