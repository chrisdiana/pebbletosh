/* Included by main.c after document and drawing helpers. */
static bool move_dialog;
static int move_scroll;
static uint32_t dialog_revision, move_source, move_revision;
static bool file_dialog_flush(void) {
  return flush_document() && flush_paint();
}
static void file_dialog_error(TFResult r) {
  snprintf(message, sizeof(message),
           "%s.\nNothing was replaced.\nUse a unique name in this folder.",
           tf_result_str(r));
  redraw();
}
static uint32_t selected_file_id(void) {
  if (top() == 0 && (folder == 2 || folder == 3) && selection >= 0) {
    const TextFile *f = document_at(selection);
    return f ? f->id : 0;
  }
  if (top() == 3)
    return active_paint_id;
  return top() == 2 || top() == 5 ? active_file_id : 0;
}
static void begin_filename(int action, uint32_t id) {
  if (!documents_ready) {
    file_error(TF_CORRUPT);
    return;
  }
  if (!file_dialog_flush())
    return;
  TextFile *f = file_by_id(id);
  if ((action == 3 || action == 6 || action == 7) && !f) {
    file_error(TF_NOT_FOUND);
    return;
  }
  if ((action == 6 && f->kind == TF_FOLDER) ||
      (action == 7 && f->kind != TF_PAINT)) {
    file_dialog_error(TF_BAD_NAME);
    return;
  }
  editor_stop();
  name_dialog = action;
  pending_file_id = id;
  dialog_revision = f ? f->revision : 0;
  const char *name = action == 3   ? f->name
                     : action == 4 ? ""
                     : action == 5 ? ".paint"
                     : action == 2 ? ".js"
                     : action == 6 || action == 7
                         ? (f->kind == TF_PAINT      ? "Copy.paint"
                            : strstr(f->name, ".js") ? "Copy.js"
                                                     : "Copy.txt")
                         : ".txt";
  snprintf(filename, sizeof(filename), "%s", name);
  filename_caret = action == 3 ? (int)strlen(filename) : 0;
  keyboard = true;
  shift = symbols = symbols_extra = false;
  redraw();
}
static TFResult create_blank_paint(uint32_t parent, const char *name,
                                   uint32_t *id) {
  TFStage stage;
  uint8_t zero[256] = {0};
  uint32_t crc = ~0u;
  for (int n = 0; n < PAINT_BYTES; n++)
    for (int b = 0; b < 8; b++)
      crc = (crc >> 1) ^ ((crc & 1) ? 0xedb88320u : 0);
  TFResult r = tf_stage_begin(&documents, &stage, 0, parent, TF_PAINT, name,
                              PAINT_BYTES, 0);
  for (int off = 0; r == TF_OK && off < PAINT_BYTES; off += 256)
    r = tf_stage_data(&stage, zero, 256);
  if (r == TF_OK)
    r = tf_stage_finish(&documents, &stage, ~crc, id);
  tf_stage_cancel(&stage);
  return r;
}
static bool commit_filename(void) {
  if (!name_dialog)
    return false;
  if (!file_dialog_flush())
    return false;
  int action = name_dialog;
  uint32_t id = 0, old_next = documents.next_id;
  TextFile old = {0};
  TextFile *source = file_by_id(pending_file_id);
  if (action == 3 || action == 6 || action == 7) {
    if (!source) {
      file_error(TF_NOT_FOUND);
      return false;
    }
    if (source->revision != dialog_revision) {
      file_error(TF_CONFLICT);
      return false;
    }
  }
  uint32_t parent = (folder == 2 && top() == 0) ? directory_id
                    : source && (action == 3 || action == 6 || action == 7)
                        ? source->parent
                        : directory_id;
  TFResult r;
  if (action == 3) {
    old = *source;
    id = source->id;
    r = tf_rename_id(&documents, id, filename, dialog_revision);
  } else if (action == 4)
    r = tf_create_node(&documents, parent, TF_FOLDER, filename, NULL, 0, &id);
  else if (action == 5)
    r = create_blank_paint(parent, filename, &id);
  else if (action == 6 || action == 7)
    r = tf_duplicate(&documents, source->id, parent, filename, &id);
  else
    r = tf_create_node(&documents, parent, TF_TEXT, filename, "", 0, &id);
  if (r != TF_OK) {
    file_dialog_error(r);
    return false;
  }
  TextFile *node = file_by_id(id);
  r = tf_save(&documents);
  if (r != TF_OK) {
    if (action == 3)
      *node = old;
    else {
      memset(node, 0, sizeof(*node));
      documents.next_id = old_next;
    }
    documents.cache_id = 0;
    file_error(r);
    return false;
  }
  documents_dirty = false;
  if (id == active_file_id)
    active_file_revision = node->revision;
  if (id == active_paint_id)
    active_paint_revision = node->revision;
  name_dialog = 0;
  keyboard = false;
  selection = -1;
  finder_scroll = 0;
  if (node->kind == TF_FOLDER) {
    directory_id = id;
    folder = 2;
    raise_app(0);
  } else if (node->kind == TF_PAINT) {
    if (open_painting(id))
      raise_app(3);
  } else {
    size_t n = strlen(node->name);
    int app = n >= 3 && !strcmp(node->name + n - 3, ".js") ? 5 : 2;
    if (open_document(id, app))
      raise_app(app);
  }
  dirty();
  return true;
}
static void request_delete(void) {
  uint32_t id = selected_file_id();
  TextFile *f = file_by_id(id);
  if (!f)
    return;
  if (!file_dialog_flush())
    return;
  pending_file_id = id;
  dialog_revision = f->revision;
  confirm_action = 4;
  snprintf(message, sizeof(message),
           f->kind == TF_PAINT && !(f->flags & TF_FLAG_TRASH)
               ? "Move %s to Trash?\nIt can be restored later."
               : "Delete %s permanently?\nFolders must be empty.",
           f->name);
  redraw();
}
static void refresh_deleted_active(uint32_t id) {
  if (active_file_id == id) {
    const TextFile *f = first_text();
    select_document(f ? f->id : 0);
  }
  if (active_paint_id == id) {
    active_paint_id = active_paint_revision = 0;
    paint_dirty = false;
    undo_valid = false;
    memset(paint, 0, PAINT_BYTES);
    for (int i = 0; i < TF_MAX_FILES; i++) {
      TextFile *f = &documents.files[i];
      if (f->id && f->kind == TF_PAINT && !(f->flags & TF_FLAG_TRASH)) {
        open_painting(f->id);
        break;
      }
    }
  }
}
static void delete_document(void) {
  TextFile *f = file_by_id(pending_file_id);
  if (!f)
    return;
  if (f->revision != dialog_revision) {
    file_error(TF_CONFLICT);
    return;
  }
  if (!file_dialog_flush())
    return;
  TextFile old = *f;
  bool trash = f->kind == TF_PAINT && !(f->flags & TF_FLAG_TRASH);
  TFResult r = trash ? tf_set_trash(&documents, f->id, f->revision, true)
                     : tf_delete_id(&documents, f->id, f->revision);
  if (r != TF_OK) {
    file_dialog_error(r);
    return;
  }
  r = tf_save(&documents);
  if (r != TF_OK) {
    *f = old;
    documents.cache_id = 0;
    file_error(r);
    return;
  }
  documents_dirty = false;
  editor_stop();
  refresh_deleted_active(old.id);
  if (directory_id == old.id) {
    directory_id = old.parent;
    folder = 2;
  }
  selection = -1;
  finder_scroll = 0;
  dirty();
}
static void restore_selected_paint(void) {
  TextFile *f = file_by_id(selected_file_id());
  if (!f || f->kind != TF_PAINT || !(f->flags & TF_FLAG_TRASH))
    return;
  if (!file_dialog_flush())
    return;
  TextFile old = *f;
  TFResult r = tf_set_trash(&documents, f->id, f->revision, false);
  if (r == TF_OK)
    r = tf_save(&documents);
  if (r != TF_OK) {
    *f = old;
    file_error(r);
    return;
  }
  documents_dirty = false;
  if (f->id == active_paint_id)
    active_paint_revision = f->revision;
  selection = -1;
  finder_scroll = 0;
  dirty();
}
static int move_count(void) {
  int n = 1;
  for (int i = 0; i < TF_MAX_FILES; i++)
    n += documents.files[i].id && documents.files[i].kind == TF_FOLDER;
  return n;
}
static uint32_t move_destination(int index) {
  if (!index)
    return 0;
  for (int i = 0; i < TF_MAX_FILES; i++)
    if (documents.files[i].id && documents.files[i].kind == TF_FOLDER &&
        --index == 0)
      return documents.files[i].id;
  return UINT32_MAX;
}
static GRect move_row(int slot) { return GRect(9, 43 + slot * 18, 182, 18); }
static GRect move_footer(int i) { return GRect(9 + i * 61, 195, 58, 21); }
static void begin_move(uint32_t id) {
  if (!documents_ready) {
    file_error(TF_CORRUPT);
    return;
  }
  if (!file_dialog_flush())
    return;
  TextFile *f = file_by_id(id);
  if (!f)
    return;
  editor_stop();
  move_source = id;
  move_revision = f->revision;
  move_dialog = true;
  move_scroll = 0;
  focus = 0;
  keyboard = false;
  redraw();
}
static GPoint move_target(int index) {
  int n = move_count();
  index = clamp(index, 0, n - 1);
  if (index < move_scroll)
    move_scroll = index;
  if (index >= move_scroll + 8)
    move_scroll = index - 7;
  return center(move_row(index - move_scroll));
}
static bool move_dialog_back(void) {
  if (!move_dialog)
    return false;
  move_dialog = false;
  redraw();
  return true;
}
static void move_dialog_draw(GContext *c) {
  if (!move_dialog)
    return;
  graphics_context_set_fill_color(c, GColorWhite);
  graphics_fill_rect(c, GRect(5, 20, 190, 202), 0, GCornerNone);
  graphics_context_set_stroke_color(c, GColorBlack);
  graphics_draw_rect(c, GRect(5, 20, 190, 202));
  graphics_context_set_text_color(c, GColorBlack);
  text(c, "Move to folder", GRect(12, 23, 176, 18));
  int n = move_count();
  for (int slot = 0; slot < 8 && move_scroll + slot < n; slot++) {
    uint32_t id = move_destination(move_scroll + slot);
    char path[128];
    if (!id)
      strcpy(path, "Documents");
    else if (tf_path(&documents, id, path) != TF_OK)
      strcpy(path, "Unavailable");
    button(c, move_row(slot), path, inside(move_row(slot), mouse));
  }
  button(c, move_footer(0), "^", false);
  button(c, move_footer(1), "v", false);
  button(c, move_footer(2), "Cancel", false);
}
static bool move_dialog_click(GPoint p) {
  if (!move_dialog)
    return false;
  for (int i = 0; i < 3; i++)
    if (inside(move_footer(i), p)) {
      if (i == 2)
        move_dialog = false;
      else {
        int max = move_count() - 8;
        if (max < 0)
          max = 0;
        move_scroll = clamp(move_scroll + (i ? 1 : -1), 0, max);
      }
      redraw();
      return true;
    }
  for (int slot = 0; slot < 8 && move_scroll + slot < move_count(); slot++)
    if (inside(move_row(slot), p)) {
      TextFile *f = file_by_id(move_source);
      if (!f) {
        file_error(TF_NOT_FOUND);
        return true;
      }
      if (f->revision != move_revision) {
        file_error(TF_CONFLICT);
        return true;
      }
      if (!file_dialog_flush())
        return true;
      TextFile old = *f;
      TFResult r = tf_move(&documents, f->id,
                           move_destination(move_scroll + slot), move_revision);
      if (r == TF_OK)
        r = tf_save(&documents);
      if (r != TF_OK) {
        *f = old;
        file_error(r);
        return true;
      }
      documents_dirty = false;
      if (f->id == active_file_id)
        active_file_revision = f->revision;
      if (f->id == active_paint_id)
        active_paint_revision = f->revision;
      move_dialog = false;
      selection = -1;
      finder_scroll = 0;
      dirty();
      return true;
    }
  return true;
}
