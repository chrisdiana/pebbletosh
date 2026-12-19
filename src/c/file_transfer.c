#include "file_transfer.h"
#include <string.h>
static TextFS *store;
static bool (*prepare)(void);
static void (*changed)(uint32_t);
static struct {
  bool active, ready, existing;
  TFStage stage;
  TextFile previous;
  uint32_t crc, last_offset;
  uint16_t last_length;
  uint8_t last[FT_CHUNK_SIZE];
} incoming;
uint32_t ft_crc32(const void *p, size_t n) { return tf_crc32(p, n); }
void ft_cancel(void) {
  tf_stage_cancel(&incoming.stage);
  memset(&incoming, 0, sizeof(incoming));
}
void ft_init(TextFS *fs, bool (*before)(void), void (*after)(uint32_t)) {
  store = fs;
  prepare = before;
  changed = after;
  ft_cancel();
}
static void metadata(FTResponse *r, const TextFile *f) {
  r->id = f->id;
  r->revision = f->revision;
  r->length = f->length;
  r->crc = f->crc;
  r->kind = f->kind;
  r->flags = f->flags;
  if (tf_path(store, f->id, r->name) != TF_OK)
    r->name[0] = 0;
}
static TFResult destination(const char *path, uint32_t *parent, char name[24]) {
  const char *end = memchr(path, 0, 128);
  if (!end || end == path)
    return TF_BAD_NAME;
  const char *slash = strrchr(path, '/');
  const char *base = slash ? slash + 1 : path;
  size_t n = strlen(base);
  if (!n || n > 23)
    return TF_BAD_NAME;
  strcpy(name, base);
  *parent = 0;
  if (slash) {
    char dir[128];
    size_t count = (size_t)(slash - path);
    if (!count)
      return TF_BAD_NAME;
    memcpy(dir, path, count);
    dir[count] = 0;
    const TextFile *f;
    TFResult result = tf_lookup(store, dir, &f);
    if (result != TF_OK)
      return result;
    if (f->kind != TF_FOLDER)
      return TF_NOT_FOUND;
    *parent = f->id;
  }
  return TF_OK;
}
static TFResult handle(const FTRequest *q, FTResponse *r) {
  if (!store)
    return TF_IO;
  if (q->op == FT_LIST || q->op == FT_GET || q->op == FT_BEGIN ||
      q->op == FT_COMMIT)
    if (prepare && !prepare())
      return TF_CONFLICT;
  if (q->op == FT_LIST) {
    unsigned index = 0;
    for (int i = 0; i < TF_MAX_FILES; i++)
      if (store->files[i].id) {
        if (index++ == q->offset) {
          metadata(r, &store->files[i]);
          r->offset = q->offset;
          return TF_OK;
        }
      }
    r->status = FT_LIST_END;
    return TF_OK;
  }
  if (q->op == FT_GET) {
    const TextFile *f = tf_by_id_const(store, q->id);
    if (!f)
      return TF_NOT_FOUND;
    if (q->revision != f->revision)
      return TF_CONFLICT;
    if (q->offset > f->length)
      return TF_TOO_LARGE;
    metadata(r, f);
    r->offset = q->offset;
    size_t n = f->length - q->offset;
    if (n > 192)
      n = 192;
    if (f->kind != TF_FOLDER) {
      TFResult result =
          tf_read_bytes(store, f->id, f->revision, q->offset, r->data, n);
      if (result != TF_OK)
        return result;
    }
    r->data_length = (uint16_t)n;
    r->data[n] = 0;
    return TF_OK;
  }
  if (q->op == FT_BEGIN) {
    ft_cancel();
    uint32_t parent;
    char name[24];
    TFResult result = destination(q->name, &parent, name);
    if (result != TF_OK)
      return result;
    const TextFile *f = NULL;
    result = tf_lookup(store, q->name, &f);
    if (result != TF_OK && result != TF_NOT_FOUND)
      return result;
    int kind = q->kind ? q->kind : TF_TEXT;
    if (f) {
      if (!q->overwrite)
        return TF_EXISTS;
      if (q->id != f->id || q->revision != f->revision || f->kind != kind)
        return TF_CONFLICT;
    } else if (q->id || q->revision)
      return TF_CONFLICT;
    if (q->flags & ~TF_FLAG_TRASH || (q->flags && kind != TF_PAINT))
      return TF_CORRUPT;
    result = tf_stage_begin(store, &incoming.stage, f ? f->id : 0, parent,
                            (TFKind)kind, name, q->length, f ? f->revision : 0);
    if (result != TF_OK)
      return result;
    incoming.existing = f != NULL;
    if (f)
      incoming.previous = *f;
    incoming.stage.node.flags = (uint8_t)q->flags;
    incoming.crc = q->crc;
    incoming.active = true;
    r->length = q->length;
    r->kind = (uint32_t)kind;
    return TF_OK;
  }
  if (q->op == FT_DATA) {
    if (!incoming.active || incoming.ready)
      return TF_CONFLICT;
    size_t n = q->data_length;
    if (n > 192)
      return TF_TOO_LARGE;
    if (incoming.stage.node.kind == TF_TEXT)
      for (size_t i = 0; i < n; i++) {
        unsigned char c = (unsigned char)q->data[i];
        if (c != '\t' && c != '\n' && c != '\r' && (c < 32 || c > 126))
          return TF_CORRUPT;
      }
    if (incoming.stage.node.kind == TF_PAINT)
      for (size_t i = 0; i < n; i++) {
        unsigned char b = (unsigned char)q->data[i];
        if ((b & 15) > 10 || (b >> 4) > 10)
          return TF_CORRUPT;
      }
    if (q->offset != incoming.stage.received) {
      if (q->offset != incoming.last_offset || n != incoming.last_length ||
          memcmp(incoming.last, q->data, n))
        return TF_CONFLICT;
      r->offset = incoming.stage.received;
      return TF_OK;
    }
    TFResult result = tf_stage_data(&incoming.stage, q->data, n);
    if (result != TF_OK) {
      if (result == TF_IO)
        ft_cancel();
      return result;
    }
    incoming.last_offset = q->offset;
    incoming.last_length = (uint16_t)n;
    memcpy(incoming.last, q->data, n);
    r->offset = incoming.stage.received;
    return TF_OK;
  }
  if (q->op == FT_COMMIT) {
    if (!incoming.active)
      return TF_CONFLICT;
    TFStage *s = &incoming.stage;
    TextFile *current = &store->files[s->slot];
    if (incoming.existing) {
      if (current->id != incoming.previous.id ||
          current->revision != incoming.previous.revision)
        return TF_CONFLICT;
    } else if (current->id || store->next_id != s->node.id)
      return TF_CONFLICT;
    uint32_t old_next = store->next_id, id = s->node.id;
    TFResult result;
    if (!incoming.ready) {
      result = tf_stage_finish(store, s, incoming.crc, &id);
      if (result != TF_OK)
        return result;
      incoming.ready = true;
    } else {
      *current = s->node;
      if (!incoming.existing)
        store->next_id++;
    }
    result = tf_save(store);
    if (result != TF_OK) {
      *current = incoming.previous;
      store->next_id = old_next;
      store->cache_id = 0;
      return result;
    }
    metadata(r, current);
    ft_cancel();
    if (changed)
      changed(id);
    return TF_OK;
  }
  return TF_CORRUPT;
}
void ft_handle(const FTRequest *q, FTResponse *r) {
  memset(r, 0, sizeof(*r));
  if (!q) {
    r->status = TF_CORRUPT + 1;
    return;
  }
  r->op = q->op;
  r->seq = q->seq;
  TFResult result = handle(q, r);
  if (result != TF_OK)
    r->status = (uint32_t)result + 1;
}
