/* Private native Control Panel controller; main supplies preferences/helpers.
 */
static uint8_t cp_page;
static void cp_reset(void) { cp_page = 0; }
static const char *cp_title(void) {
  return theme == THEME_SYSTEM3 ? "Control Panel"
         : cp_page == 1         ? "Appearance"
         : cp_page == 2         ? "Mouse"
         : cp_page == 3         ? "Date & Time"
                                : "Control Panels";
}
static int cp_count(void) {
  return theme == THEME_SYSTEM3 ? 7
         : cp_page == 1         ? 6
         : cp_page == 2         ? 4
         : cp_page == 3         ? 2
                                : 3;
}
static GRect cp_rect(int index) {
  GRect b = body(4);
  if (theme == THEME_SYSTEM3)
    return GRect(b.origin.x, b.origin.y + index * (b.size.h/7), b.size.w, b.size.h/7-2);
  if (!cp_page)
    return GRect(b.origin.x, b.origin.y + index * 48, b.size.w, 44);
  if (!index)
    return GRect(b.origin.x, b.origin.y, 48, 20);
  return GRect(b.origin.x, b.origin.y + 26 + (index - 1) * (cp_page==1?25:27), b.size.w, 24);
}
static GPoint cp_target(int index) {
  return center(cp_rect(clamp(index, 0, cp_count() - 1)));
}
static void cp_switch_os(void) {
  theme = theme == THEME_SYSTEM3 ? THEME_MACOS9 : THEME_SYSTEM3;
  cp_reset();
  theme_chooser = false;
  theme_scroll = 0;
  dirty();
}
static void cp_double(void) {
  double_ms = double_ms == 250 ? 400 : double_ms == 400 ? 600 : 250;
}
static bool cp_back(void) {
  if (theme != THEME_SYSTEM3 && cp_page) {
    cp_reset();
    redraw();
    return true;
  }
  return false;
}
static bool cp_click(GPoint point) {
  int hit = -1;
  for (int i = 0; i < cp_count(); i++)
    if (inside(cp_rect(i), point)) {
      hit = i;
      break;
    }
  if (hit < 0)
    return false;
  if (theme == THEME_SYSTEM3) {
    switch (hit) {
    case 0:
      cp_switch_os();
      return true;
    case 1:
      time12 = !time12;
      break;
    case 2:
      pattern = 1 - pattern;
      break;
    case 3:
      speed = speed % 3 + 1;
      break;
    case 4:
      cp_double();
      break;
    case 5:
      haptic = !haptic;
      break;
    case 6:
      circle_mark ^= 1;
      break;
    }
    dirty();
    return true;
  }
  if (!cp_page) {
    cp_page = (uint8_t)(hit + 1);
    redraw();
    return true;
  }
  if (!hit) {
    cp_back();
    return true;
  }
  if (cp_page == 1) {
    if (hit == 1) {
      cp_switch_os();
      return true;
    }
    if(hit==5)circle_mark^=1;
    else mac_wallpaper = (uint8_t)(hit - 2);
  } else if (cp_page == 2) {
    if (hit == 1)
      speed = speed % 3 + 1;
    else if (hit == 2)
      cp_double();
    else
      haptic = !haptic;
  } else
    time12 = !time12;
  dirty();
  return true;
}
static void cp_pattern_preview(GContext *c, GRect row) {
  int x = row.origin.x + row.size.w - 31, y = row.origin.y + 3;
  graphics_context_set_fill_color(c, GColorWhite);
  graphics_fill_rect(c, GRect(x, y, 27, 16), 0, GCornerNone);
  graphics_context_set_stroke_color(c, GColorBlack);
  graphics_draw_rect(c, GRect(x, y, 27, 16));
  for (int dy = 2; dy < 14; dy += pattern ? 4 : 3)
    for (int dx = 2; dx < 25; dx += pattern ? 4 : 3)
      graphics_draw_line(c, GPoint(x + dx, y + dy), GPoint(x + dx, y + dy));
}
static void cp_category_icon(GContext *c, GPoint p, int kind) {
  graphics_context_set_stroke_color(c, GColorBlack);
  if (kind == 0) {
    graphics_draw_rect(c, GRect(p.x, p.y, 24, 20));
    graphics_draw_line(c, GPoint(p.x + 2, p.y + 5), GPoint(p.x + 21, p.y + 5));
    for (int i = 0; i < 3; i++)
      graphics_draw_rect(c, GRect(p.x + 3 + i * 7, p.y + 9, 4, 7));
  } else if (kind == 1) {
    graphics_draw_rect(c, GRect(p.x + 5, p.y + 1, 15, 21));
    graphics_draw_line(c, GPoint(p.x + 12, p.y + 1), GPoint(p.x + 12, p.y + 9));
    graphics_draw_line(c, GPoint(p.x + 5, p.y + 9), GPoint(p.x + 19, p.y + 9));
    graphics_draw_line(c, GPoint(p.x + 12, p.y + 1), GPoint(p.x + 12, p.y - 2));
  } else {
    graphics_draw_rect(c, GRect(p.x, p.y, 24, 22));
    graphics_draw_line(c, GPoint(p.x + 1, p.y + 5), GPoint(p.x + 22, p.y + 5));
    for (int x = 7; x <= 16; x += 9)
      graphics_draw_line(c, GPoint(p.x + x, p.y + 7),
                         GPoint(p.x + x, p.y + 20));
    for (int y = 11; y <= 16; y += 5)
      graphics_draw_line(c, GPoint(p.x + 2, p.y + y),
                         GPoint(p.x + 21, p.y + y));
  }
}
static void cp_mono_radio(GContext *c, int x, int y, bool selected) {
  const int8_t points[8][2] = {{-1, -3}, {1, -3}, {3, -1}, {3, 1},
                               {1, 3},   {-1, 3}, {-3, 1}, {-3, -1}};
  for (int i = 0; i < 8; i++)
    graphics_draw_line(
        c, GPoint(x + points[i][0], y + points[i][1]),
        GPoint(x + points[(i + 1) % 8][0], y + points[(i + 1) % 8][1]));
  if (selected)
    graphics_fill_rect(c, GRect(x - 1, y - 1, 3, 3), 0, GCornerNone);
}
static void cp_mono_row(GContext *c, int index) {
  static const char *labels[] = {"System", "Time",   "Pattern",
                                 "Speed",  "Double", "Haptics", "Icon"};
  GRect r = cp_rect(index);
  int x = r.origin.x, y = r.origin.y, w = r.size.w;
  button(c, r, "", false);
  graphics_context_set_fill_color(c, GColorBlack);
  graphics_context_set_stroke_color(c, GColorBlack);
  graphics_context_set_text_color(c, GColorBlack);
  text(c, labels[index], GRect(x + 4, y + 1, 52, 20));
  if (index == 0) {
    graphics_draw_rect(c, GRect(x + w - 48, y + 4, 17, 12));
    graphics_draw_line(c, GPoint(x + w - 44, y + 18),
                       GPoint(x + w - 35, y + 18));
    text(c, "3", GRect(x + w - 44, y, 10, 18));
    text(c, "Mac", GRect(x + w - 27, y + 1, 24, 20));
  } else if (index == 1) {
    cp_mono_radio(c, x + 65, y + 11, time12);
    text(c, "12h", GRect(x + 72, y + 1, 29, 20));
    cp_mono_radio(c, x + 110, y + 11, !time12);
    text(c, "24h", GRect(x + 117, y + 1, 29, 20));
  } else if (index == 2)
    cp_pattern_preview(c, r);
  else if (index == 3) {
    graphics_draw_line(c, GPoint(x + 70, y + 11), GPoint(x + 136, y + 11));
    for (int stop = 0; stop < 3; stop++)
      graphics_draw_line(c, GPoint(x + 70 + stop * 33, y + 7),
                         GPoint(x + 70 + stop * 33, y + 15));
    graphics_fill_rect(
        c, GRect(x + 67 + (clamp(speed, 1, 3) - 1) * 33, y + 6, 7, 11), 0,
        GCornerNone);
  } else if (index == 4) {
    static const char *values[] = {"250", "400", "600"};
    for (int i = 0; i < 3; i++) {
      int left = 64 + i * 31;
      cp_mono_radio(c, x + left, y + 11,
                    double_ms == (i == 0   ? 250
                                  : i == 1 ? 400
                                           : 600));
      text(c, values[i], GRect(x + left + 5, y + 1, 22, 20));
    }
  } else if(index==6){
    text(c,circle_mark?"Circle":"Apple",GRect(x+66,y+1,80,20));
  } else {
    graphics_draw_rect(c, GRect(x + w - 22, y + 6, 11, 11));
    if (haptic) {
      graphics_draw_line(c, GPoint(x + w - 20, y + 11),
                         GPoint(x + w - 17, y + 14));
      graphics_draw_line(c, GPoint(x + w - 17, y + 14),
                         GPoint(x + w - 13, y + 8));
    }
  }
}
static void cp_draw(GContext *c) {
  char label[48];
  if (theme == THEME_SYSTEM3) {
    for (int i = 0; i < 7; i++)
      cp_mono_row(c, i);
    return;
  }
  if (!cp_page) {
    const char *names[] = {"Appearance", "Mouse", "Date & Time"};
    for (int i = 0; i < 3; i++) {
      GRect r = cp_rect(i);
      button(c, r, "", false);
      cp_category_icon(c, GPoint(r.origin.x + 8, r.origin.y + 11), i);
      graphics_context_set_text_color(c, GColorBlack);
      text(c, names[i],
           GRect(r.origin.x + 44, r.origin.y + 12, r.size.w - 46, 20));
    }
    return;
  }
  button(c, cp_rect(0), "Back", false);
  if (cp_page == 1) {
    button(c, cp_rect(1), "System: Mac OS 9", false);
    static const char *wallpapers[] = {"Teal fine", "Teal coarse",
                                       "Blue / purple"};
    for (int i = 0; i < 3; i++)
      button(c, cp_rect(i + 2), wallpapers[i], mac_wallpaper == i);
    button(c,cp_rect(5),circle_mark?"Menu icon: Circle":"Menu icon: Apple",false);
  } else if (cp_page == 2) {
    snprintf(label, sizeof(label), "Pointer speed: %dx", speed);
    button(c, cp_rect(1), label, false);
    snprintf(label, sizeof(label), "Double-click: %d ms", double_ms);
    button(c, cp_rect(2), label, false);
    button(c, cp_rect(3), haptic ? "Haptics: On" : "Haptics: Off", false);
  } else
    button(c, cp_rect(1), time12 ? "Time: 12 hour" : "Time: 24 hour", false);
}
