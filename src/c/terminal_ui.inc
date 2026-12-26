/* Terminal's desktop adapter. The core owns parsing/files/jobs, not UI globals.
 */
static int terminal_advance(char c) {
  return content_advance(c, terminal_typeface, terminal_size);
}
static int terminal_height(void){return content_height(terminal_typeface,terminal_size);}
static int terminal_prompt_height(void){return terminal_height()+5;}
static void terminal_text(GContext *c, const char *s, GRect rect) {
  char expanded[TERM_INPUT + 8];
  unsigned n = 0;
  for (; *s && n < sizeof expanded - 1; s++) {
    unsigned spaces = *s == '\t' ? 4 : 1;
    while (spaces-- && n < sizeof expanded - 1)
      expanded[n++] = *s == '\t' ? ' ' : *s;
  }
  expanded[n] = 0;
  graphics_draw_text(c, expanded, content_font(terminal_typeface, terminal_size), rect,
                    GTextOverflowModeTrailingEllipsis, GTextAlignmentLeft, NULL);
}
static void terminal_date(char *out, size_t n) {
  time_t now = time(NULL);
  struct tm *l = localtime(&now);
  char a[20], b[40];
  clock_strings(l, a, sizeof a, b, sizeof b);
  snprintf(out, n, "%s %s\n", b, a);
}
static GRect terminal_tool(int i) {
  GRect b = body(8);
  int x = i * b.size.w / 6, right = (i + 1) * b.size.w / 6;
  return GRect(b.origin.x + x, b.origin.y, right - x - 2, 18);
}
static void terminal_interrupt(void) {
  if (terminal_timer)
    app_timer_cancel(terminal_timer);
  terminal_timer = NULL;
  if (terminal.runtime)
    term_stop(&terminal);
}
static void terminal_cancel(void) {
  terminal_interrupt();
  terminal.repl = terminal.multiline = false;
  if (confirm_action == 20) {
    confirm_action = 0;
    message[0] = 0;
  }
}
static void terminal_keyboard(void) {
  keyboard = !keyboard;
  if (keyboard && frames[8].origin.y > 31)
    frames[8].origin.y = 31;
}
static unsigned terminal_delay;
static void terminal_tick(void *unused);
static void terminal_schedule(void) {
  if (terminal.busy && !terminal.waiting && !terminal.pager &&
      !terminal_timer) {
    terminal_delay = terminal.wait_ms
                         ? (terminal.wait_ms > 60000 ? 60000 : terminal.wait_ms)
                         : 100;
    terminal_timer = app_timer_register(terminal_delay, terminal_tick, NULL);
    if (!terminal_timer) {
      term_stop(&terminal);
      term_put(&terminal, "Timer unavailable\n");
    }
  }
}
static void terminal_tick(void *unused) {
  (void)unused;
  terminal_timer = NULL;
  terminal_dispatching = true;
  term_step(&terminal, terminal_delay);
  if (terminal.changed) {
    terminal.changed = false;
    documents_dirty = false;
    if (active_file_id) {
      TextFile *f = file_by_id(active_file_id);
      if (!f || (f->flags & TF_FLAG_TRASH))
        refresh_deleted_active(active_file_id);
      else if (f->revision != active_file_revision) {
        size_t n = strlen(note);
        if (f->length == n && f->crc == tf_crc32(note, n))
          active_file_revision = f->revision;
        else {
          select_document(f->id);
          text_edit.undo_valid = false;
        }
      }
    }
    if (active_paint_id) {
      TextFile *f = file_by_id(active_paint_id);
      if (!f || (f->flags & TF_FLAG_TRASH))
        refresh_deleted_active(active_paint_id);
      else if (f->revision != active_paint_revision) {
        if (f->crc == tf_crc32(paint, PAINT_BYTES))
          active_paint_revision = f->revision;
        else {
          open_painting(f->id);
          undo_valid = false;
        }
      }
    }
    if (directory_id && !file_by_id(directory_id)) {
      directory_id = 0;
      folder = 2;
    }
    selection = -1;
    finder_scroll = 0;
  }
  if (terminal.waiting && !message[0]) {
    snprintf(message, sizeof message, "%s", terminal.question);
    confirm_action = 20;
    keyboard = false;
  }
  if (terminal.open_id && !terminal.busy) {
    uint32_t id = terminal.open_id;
    terminal.open_id = 0;
    if (id == UINT32_MAX) {
      folder = 2;
      directory_id = 0;
      selection = -1;
      finder_scroll = 0;
      raise_app(0);
    }
    TextFile *f = file_by_id(id);
    if (f) {
      if (f->kind == TF_FOLDER) {
        folder = 2;
        directory_id = id;
        selection = -1;
        finder_scroll = 0;
        raise_app(0);
      } else if (f->kind == TF_PAINT) {
        if (open_painting(id))
          raise_app(3);
      } else {
        size_t n = strlen(f->name);
        int a = n > 3 && !strcmp(f->name + n - 3, ".js") ? 5 : 2;
        if (open_document(id, a))
          raise_app(a);
      }
    }
  }
  terminal_dispatching = false;
  terminal_schedule();
  redraw();
}
static void terminal_send(void) {
  if (terminal.pager) {
    term_page(&terminal);
    terminal_schedule();
    redraw();
    return;
  }
  if (terminal.busy)
    return;
  if (!documents_ready || !flush_document() || !flush_paint()) {
    term_put(&terminal, "Save/storage error; command not started\n");
    return;
  }
  editor_stop();
  term_submit(&terminal);
  terminal_schedule();
  redraw();
}
static void terminal_click(void) {
  for (int i = 0; i < 6; i++)
    if (inside(terminal_tool(i), mouse)) {
      switch (i) {
      case 0:
        terminal_keyboard();
        break;
      case 1:
        if (terminal.busy && !terminal.pager)
          terminal_cancel();
        else
          terminal_send();
        break;
      case 2:
        open_theme_chooser();
        break;
      case 3:
        if (!terminal.busy)
          strcpy(terminal.input, terminal.history);
        break;
      case 4:
        terminal.scroll++;
        break;
      case 5:
        if (terminal.pager)
          term_page(&terminal);
        else if (terminal.scroll)
          terminal.scroll--;
        break;
      }
      return;
    }
  terminal_schedule();
  GRect b = body(8);
  int bottom = keyboard ? KEYBOARD_TOP - 3 : b.origin.y + b.size.h;
  if (mouse.y >= bottom - terminal_prompt_height()) {
    keyboard = true;
    if (frames[8].origin.y > 31)
      frames[8].origin.y = 31;
  } else if (terminal.pager)
    term_page(&terminal);
  else
    terminal.graphics = false;
}
static void terminal_draw(GContext *c) {
  GRect b = body(8);
  for (int i = 0; i < 6; i++)
    icon_button(c, terminal_tool(i),
                i == 0   ? 0
                : i == 1 ? (terminal.busy ? 6 : 1)
                : i == 2 ? 2
                : i == 3 ? 13
                : i == 4 ? 4
                         : 5,
                i == 0 && keyboard);
  int top_y = b.origin.y + 22, bottom = b.origin.y + b.size.h;
  if (keyboard && bottom > KEYBOARD_TOP - 3)
    bottom = KEYBOARD_TOP - 3;
  int height = bottom - top_y;
  if (height < 22)
    height = 22;
  GRect area = GRect(b.origin.x, top_y, b.size.w, height);
  graphics_context_set_fill_color(c, editor_color(0));
  graphics_fill_rect(c, area, 0, GCornerNone);
  graphics_context_set_text_color(c, editor_color(1));
  int line_height=terminal_height(),prompt_height=terminal_prompt_height();
  int rows=(height-prompt_height-1)/line_height;
  if(rows<0)rows=0;
  terminal.page_lines=rows?rows:1;
  terminal.measure = terminal_advance;
  terminal.page_width = b.size.w - 4;
  terminal.page_columns = (b.size.w - 4) / terminal_advance(' ');
  if (terminal.page_columns < 1)
    terminal.page_columns = 1;
  uint16_t starts[100];
  unsigned lines = 1, at = 0;
  starts[0] = 0;
  int width = 0;
  for (unsigned i = 0; terminal.output[i] && lines < 100; i++) {
    char ch = terminal.output[i];
    int advance = terminal_advance(ch);
    if (ch == '\n') {
      starts[lines++] = i + 1;
      width = 0;
    } else if (width + advance > b.size.w - 4) {
      starts[lines++] = i;
      width = advance;
    } else
      width += advance;
  }
  unsigned nonempty = lines;
  if (nonempty > 1 && !terminal.output[starts[nonempty - 1]])
    nonempty--;
  unsigned maxscroll = nonempty > (unsigned)rows ? nonempty - rows : 0;
  if (terminal.scroll > maxscroll)
    terminal.scroll = maxscroll;
  unsigned end = nonempty - terminal.scroll,
           start = end > (unsigned)rows ? end - rows : 0;
  for (unsigned line = start; line < end && !terminal.graphics; line++) {
    char str[128];
    unsigned from = starts[line],
             to = line + 1 < lines ? starts[line + 1] : terminal.output_len;
    unsigned n = to - from;
    if (n >= sizeof str)
      n = sizeof str - 1;
    memcpy(str, terminal.output + from, n);
    str[n] = 0;
    if (n && str[n - 1] == '\n')
      str[n - 1] = 0;
    terminal_text(c, str,
         GRect(b.origin.x + 2, top_y + (line - start) * line_height, b.size.w - 4, line_height + 1));
  }
  (void)at;
  if (terminal.graphics)
    draw_scene(c, GRect(b.origin.x, top_y - 20, b.size.w, height));
  graphics_context_set_stroke_color(c, editor_color(1));
  graphics_draw_line(c, GPoint(b.origin.x, bottom - prompt_height),
                     GPoint(b.origin.x + b.size.w - 1, bottom - prompt_height));
  char prompt[TERM_INPUT + 8];
  snprintf(prompt, sizeof prompt, "%s%s",
           terminal.waiting ? "Confirm..."
           : terminal.pager ? "More: Return/Down"
           : terminal.busy  ? "Running..."
           : terminal.repl  ? (terminal.multiline ? "...> " : "js> ")
                            : "$ ",
           terminal.busy ? "" : terminal.input);
  const char *visible = prompt;
  int used = 0;
  for (const char *p = prompt; *p; p++)
    used += terminal_advance(*p);
  while (*visible && used > b.size.w - 6)
    used -= terminal_advance(*visible++);
  terminal_text(c, visible, GRect(b.origin.x + 2, bottom - prompt_height + 2, b.size.w - 4, prompt_height - 2));
  graphics_context_set_text_color(c, GColorBlack);
  graphics_context_set_stroke_color(c, GColorBlack);
}
