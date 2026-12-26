#include "text_fs.h"
#include <pebble.h>
#include <string.h>
#define CAT_MAGIC 0x32534654u
#define CAT_RECORD 48u
#define CAT_BYTES (4u + TF_MAX_FILES * CAT_RECORD)
#define CAT_STRIDE 5u
#define OLD_BYTES 16660u
#define OLD_STRIDE 67u
static uint32_t get32(const uint8_t *p) {
  return (uint32_t)p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 |
         (uint32_t)p[3] << 24;
}
static void put32(uint8_t *p, uint32_t v) {
  for (int i = 0; i < 4; i++)
    p[i] = (uint8_t)(v >> (i * 8));
}
static uint32_t crc_byte(uint32_t c, uint8_t b) {
  c ^= b;
  for (int i = 0; i < 8; i++)
    c = (c >> 1) ^ ((c & 1) ? 0xedb88320u : 0);
  return c;
}
uint32_t tf_crc32(const void *p, size_t n) {
  uint32_t c = ~0u;
  const uint8_t *s = p;
  while (n--)
    c = crc_byte(c, *s++);
  return ~c;
}
static uint32_t payload_key(int slot, int bank, int chunk) {
  return TF_PAYLOAD_BASE + (uint32_t)slot * 48 + (uint32_t)bank * 12 + chunk;
}
static size_t max_length(int kind) {
  return kind == TF_TEXT    ? TF_CONTENT_MAX
         : kind == TF_PAINT ? TF_PAINT_BYTES
                            : 0;
}
static bool name_valid(const char *n, int kind) {
  if (!n)
    return false;
  size_t l = 0;
  while (l <= TF_NAME_MAX && n[l]) {
    unsigned char c = n[l++];
    if (c < 32 || c > 126 || c == '/' || c == '\\')
      return false;
  }
  if (!l || l > TF_NAME_MAX || !strcmp(n, ".") || !strcmp(n, ".."))
    return false;
  if (kind == TF_FOLDER)
    return true;
  if (kind == TF_PAINT)
    return l >= 7 && !strcmp(n + l - 6, ".paint");
  return kind == TF_TEXT && ((l >= 5 && !strcmp(n + l - 4, ".txt")) ||
                             (l >= 4 && !strcmp(n + l - 3, ".js")));
}
const TextFile *tf_by_id_const(const TextFS *fs, uint32_t id) {
  for (int i = 0; i < TF_MAX_FILES; i++)
    if (id && fs->files[i].id == id)
      return &fs->files[i];
  return NULL;
}
TextFile *tf_by_id(TextFS *fs, uint32_t id) {
  return (TextFile *)tf_by_id_const(fs, id);
}
static const TextFile *sibling(const TextFS *fs, uint32_t parent,
                               const char *name) {
  for (int i = 0; i < TF_MAX_FILES; i++)
    if (fs->files[i].id && fs->files[i].parent == parent &&
        !strcmp(fs->files[i].name, name))
      return &fs->files[i];
  return NULL;
}
static bool parent_valid(const TextFS *fs, uint32_t parent) {
  const TextFile *p = tf_by_id_const(fs, parent);
  return !parent || (p && p->kind == TF_FOLDER);
}
void tf_init(TextFS *fs) {
  memset(fs, 0, sizeof(*fs));
  memset(fs->references, TF_NO_BANK, sizeof(fs->references));
  memset(fs->reservations, TF_NO_BANK, sizeof(fs->reservations));
  fs->next_id = 1;
  fs->active_bank = -1;
}
TFResult tf_path(const TextFS *fs, uint32_t id, char path[TF_PATH_MAX + 1]) {
  const TextFile *f = tf_by_id_const(fs, id);
  if (!f)
    return TF_NOT_FOUND;
  size_t used = 0;
  path[0] = 0;
  for (int depth = 0; f && depth < TF_MAX_FILES; depth++) {
    size_t n = strlen(f->name);
    if (used + n + (used ? 1 : 0) > TF_PATH_MAX)
      return TF_BAD_NAME;
    memmove(path + n + (used ? 1 : 0), path, used + 1);
    memcpy(path, f->name, n);
    if (used)
      path[n] = '/';
    used += n + (used ? 1 : 0);
    if (!f->parent)
      return TF_OK;
    f = tf_by_id_const(fs, f->parent);
  }
  return TF_CORRUPT;
}
TFResult tf_lookup(const TextFS *fs, const char *path, const TextFile **out) {
  if (out)
    *out = NULL;
  if (!path || !*path)
    return TF_BAD_NAME;
  uint32_t parent = 0;
  const TextFile *f = NULL;
  const char *p = path;
  size_t total = 0;
  while (*p) {
    char name[TF_NAME_MAX + 1];
    size_t n = 0;
    while (*p && *p != '/') {
      if (n == TF_NAME_MAX || ++total > TF_PATH_MAX)
        return TF_BAD_NAME;
      name[n++] = *p++;
    }
    name[n] = 0;
    if (!n)
      return TF_BAD_NAME;
    f = sibling(fs, parent, name);
    if (!f)
      return TF_NOT_FOUND;
    if (*p) {
      if (f->kind != TF_FOLDER)
        return TF_NOT_FOUND;
      p++;
      total++;
      if (!*p)
        return TF_BAD_NAME;
    }
    parent = f->id;
  }
  if (out)
    *out = f;
  return TF_OK;
}
static TFResult read_node(const TextFile *f, int slot, size_t off, void *out,
                          size_t n) {
  if (off > f->length || n > f->length - off)
    return TF_TOO_LARGE;
  if (!n)
    return TF_OK;
  if (f->bank >= 4)
    return TF_CORRUPT;
  uint8_t buf[256];
  uint8_t *dst = out;
  while (n) {
    unsigned chunk = (unsigned)(off / 256), at = (unsigned)(off % 256);
    size_t count = f->length - chunk * 256;
    if (count > 256)
      count = 256;
    if (persist_read_data(payload_key(slot, f->bank, chunk), buf, count) !=
        (int)count)
      return TF_IO;
    size_t take = count - at;
    if (take > n)
      take = n;
    memcpy(dst, buf + at, take);
    dst += take;
    n -= take;
    off += take;
  }
  return TF_OK;
}
TFResult tf_read_bytes(const TextFS *fs, uint32_t id, uint32_t rev, size_t off,
                       void *out, size_t n) {
  const TextFile *f = tf_by_id_const(fs, id);
  if (!f)
    return TF_NOT_FOUND;
  if (f->revision != rev)
    return TF_CONFLICT;
  if (f->kind == TF_FOLDER)
    return TF_CONFLICT;
  if (n && !out)
    return TF_IO;
  TFResult r = read_node(f, (int)(f - fs->files), off, out, n);
  if (r == TF_OK && off == 0 && n == f->length && tf_crc32(out, n) != f->crc)
    return TF_CORRUPT;
  return r;
}
TFResult tf_content(TextFS *fs, uint32_t id, const char **out) {
  if (out)
    *out = NULL;
  const TextFile *f = tf_by_id_const(fs, id);
  if (!f)
    return TF_NOT_FOUND;
  if (f->kind != TF_TEXT)
    return TF_CONFLICT;
  if (fs->cache_id != id || fs->cache_revision != f->revision) {
    fs->cache_id = 0; /* A failed read must not label overwritten scratch as the
                         previous file. */
    TFResult r = read_node(f, (int)(f - fs->files), 0, fs->cache, f->length);
    if (r != TF_OK)
      return r;
    if (tf_crc32(fs->cache, f->length) != f->crc)
      return TF_CORRUPT;
    fs->cache[f->length] = 0;
    fs->cache_id = id;
    fs->cache_revision = f->revision;
  }
  if (out)
    *out = fs->cache;
  return TF_OK;
}
static TFResult limits(const TextFS *fs, int kind) {
  int count = 0;
  for (int i = 0; i < TF_MAX_FILES; i++)
    count += fs->files[i].id && fs->files[i].kind == kind;
  return count >= (kind == TF_TEXT     ? TF_TEXT_MAX
                   : kind == TF_FOLDER ? TF_FOLDER_MAX
                                       : TF_PAINT_MAX)
             ? TF_FULL
             : TF_OK;
}
void tf_stage_cancel(TFStage *s) {
  if (s->active && s->owner)
    s->owner->reservations[s->slot] = TF_NO_BANK;
  memset(s, 0, sizeof(*s));
}
TFResult tf_stage_begin(TextFS *fs, TFStage *s, uint32_t id, uint32_t parent,
                        TFKind kind, const char *name, size_t len,
                        uint32_t rev) {
  memset(s, 0, sizeof(*s));
  if (!name_valid(name, kind))
    return TF_BAD_NAME;
  if (!parent_valid(fs, parent))
    return TF_NOT_FOUND;
  char candidate[128];
  if (parent) {
    if (tf_path(fs, parent, candidate) != TF_OK ||
        strlen(candidate) + 1 + strlen(name) > 127)
      return TF_BAD_NAME;
  }
  if (len > max_length(kind) || (kind == TF_PAINT && len != TF_PAINT_BYTES))
    return TF_TOO_LARGE;
  TextFile *f = tf_by_id(fs, id);
  if (id && (!f || f->revision != rev || f->kind != kind ||
             f->revision == UINT32_MAX || f->parent != parent ||
             strcmp(f->name, name)))
    return TF_CONFLICT;
  if (!id && (rev || !fs->next_id || fs->next_id == UINT32_MAX))
    return TF_CONFLICT;
  const TextFile *dup = sibling(fs, parent, name);
  if (dup && dup != f)
    return TF_EXISTS;
  int slot = f ? (int)(f - fs->files) : -1;
  if (!f) {
    TFResult r = limits(fs, kind);
    if (r != TF_OK)
      return r;
    for (int i = 0; i < TF_MAX_FILES; i++)
      if (!fs->files[i].id && fs->reservations[i] == TF_NO_BANK) {
        slot = i;
        break;
      }
    if (slot < 0)
      return TF_FULL;
  }
  /* A new target may not overwrite either durable snapshot or the pending node.
   */
  if (fs->reservations[slot] != TF_NO_BANK)
    return TF_CONFLICT;
  int bank = TF_NO_BANK;
  if (kind != TF_FOLDER) {
    for (int b = 0; b < 4; b++)
      if (fs->references[0][slot] != b && fs->references[1][slot] != b &&
          (!f || f->bank != b)) {
        bank = b;
        break;
      }
    if (bank == TF_NO_BANK)
      return TF_IO;
  }
  s->owner = fs;
  fs->reservations[slot] = (uint8_t)(bank == TF_NO_BANK ? 4 : bank);
  s->slot = (uint8_t)slot;
  s->bank = (uint8_t)bank;
  s->node = f ? *f : (TextFile){0};
  s->node.id = id ? id : fs->next_id;
  s->node.revision = f ? f->revision + 1 : 1;
  s->node.parent = parent;
  s->node.kind = (uint8_t)kind;
  s->node.length = (uint16_t)len;
  s->node.bank = (uint8_t)bank;
  strcpy(s->node.name, name);
  s->crc = ~0u;
  s->active = true;
  return TF_OK;
}
TFResult tf_stage_data(TFStage *s, const void *data, size_t len) {
  if (!s->active)
    return TF_CONFLICT;
  if (len > s->node.length - s->received)
    return TF_TOO_LARGE;
  if (len && !data)
    return TF_IO;
  const uint8_t *p = data;
  while (len--) {
    uint8_t b = *p++;
    s->buffer[s->used++] = b;
    s->crc = crc_byte(s->crc, b);
    s->received++;
    if (s->used == 256) {
      if (persist_write_data(
              payload_key(s->slot, s->bank, (s->received - 1) / 256), s->buffer,
              256) != 256) {
        s->owner->reservations[s->slot] = TF_NO_BANK;
        s->active = false;
        return TF_IO;
      }
      s->used = 0;
    }
  }
  return TF_OK;
}
TFResult tf_stage_finish(TextFS *fs, TFStage *s, uint32_t expected,
                         uint32_t *id) {
  if (!s->active)
    return TF_CONFLICT;
  if (s->received != s->node.length || ~s->crc != expected)
    return TF_CORRUPT;
  TextFile *old = &fs->files[s->slot];
  if (s->node.revision == 1) {
    if (old->id || s->node.id != fs->next_id)
      return TF_CONFLICT;
  } else if (old->id != s->node.id || old->revision + 1 != s->node.revision)
    return TF_CONFLICT;
  if (s->used &&
      persist_write_data(payload_key(s->slot, s->bank, s->received / 256),
                         s->buffer, s->used) != s->used) {
    return TF_IO;
  }
  s->node.crc = expected;
  *old = s->node;
  if (s->node.revision == 1)
    fs->next_id++;
  if (fs->cache_id == old->id)
    fs->cache_id = 0;
  if (id)
    *id = old->id;
  s->active = false;
  fs->reservations[s->slot] = TF_NO_BANK;
  return TF_OK;
}
TFResult tf_create_node(TextFS *fs, uint32_t parent, TFKind kind,
                        const char *name, const void *data, size_t len,
                        uint32_t *id) {
  TFStage s;
  TFResult r = tf_stage_begin(fs, &s, 0, parent, kind, name, len, 0);
  if (r == TF_OK)
    r = tf_stage_data(&s, data, len);
  if (r == TF_OK)
    r = tf_stage_finish(fs, &s, tf_crc32(data, len), id);
  tf_stage_cancel(&s);
  return r;
}
TFResult tf_write_id(TextFS *fs, uint32_t id, uint32_t rev, const void *data,
                     size_t len) {
  TextFile *f = tf_by_id(fs, id);
  if (!f)
    return TF_NOT_FOUND;
  if (f->kind == TF_FOLDER)
    return TF_CONFLICT;
  TFStage s;
  TFResult r =
      tf_stage_begin(fs, &s, id, f->parent, (TFKind)f->kind, f->name, len, rev);
  if (r == TF_OK)
    r = tf_stage_data(&s, data, len);
  if (r == TF_OK)
    r = tf_stage_finish(fs, &s, tf_crc32(data, len), NULL);
  tf_stage_cancel(&s);
  return r;
}
TFResult tf_rename_id(TextFS *fs, uint32_t id, const char *name, uint32_t rev) {
  TextFile *f = tf_by_id(fs, id);
  if (!f)
    return TF_NOT_FOUND;
  if (f->revision != rev || rev == UINT32_MAX)
    return TF_CONFLICT;
  if (!name_valid(name, f->kind))
    return TF_BAD_NAME;
  const TextFile *dup = sibling(fs, f->parent, name);
  if (dup && dup != f)
    return TF_EXISTS;
  if (dup == f)
    return TF_OK;
  char old[TF_NAME_MAX + 1];
  strcpy(old, f->name);
  strcpy(f->name, name);
  char path[TF_PATH_MAX + 1];
  for (int i = 0; i < TF_MAX_FILES; i++)
    if (fs->files[i].id && tf_path(fs, fs->files[i].id, path) != TF_OK) {
      strcpy(f->name, old);
      return TF_BAD_NAME;
    }
  f->revision++;
  return TF_OK;
}
TFResult tf_move(TextFS *fs, uint32_t id, uint32_t parent, uint32_t rev) {
  TextFile *f = tf_by_id(fs, id);
  if (!f)
    return TF_NOT_FOUND;
  if (f->revision != rev || rev == UINT32_MAX)
    return TF_CONFLICT;
  if (!parent_valid(fs, parent))
    return TF_NOT_FOUND;
  uint32_t p = parent;
  for (int i = 0; p && i < TF_MAX_FILES; i++) {
    if (p == id)
      return TF_CONFLICT;
    const TextFile *a = tf_by_id_const(fs, p);
    if (!a)
      return TF_CORRUPT;
    p = a->parent;
  }
  if (p)
    return TF_CORRUPT;
  if (f->parent == parent)
    return TF_OK;
  if (sibling(fs, parent, f->name))
    return TF_EXISTS;
  uint32_t old = f->parent;
  f->parent = parent;
  char path[TF_PATH_MAX + 1];
  for (int i = 0; i < TF_MAX_FILES; i++)
    if (fs->files[i].id && tf_path(fs, fs->files[i].id, path) != TF_OK) {
      f->parent = old;
      return TF_BAD_NAME;
    }
  f->revision++;
  return TF_OK;
}
TFResult tf_delete_id(TextFS *fs, uint32_t id, uint32_t rev) {
  TextFile *f = tf_by_id(fs, id);
  if (!f)
    return TF_NOT_FOUND;
  if (f->revision != rev)
    return TF_CONFLICT;
  for (int i = 0; i < TF_MAX_FILES; i++)
    if (fs->files[i].id && fs->files[i].parent == id)
      return TF_CONFLICT;
  memset(f, 0, sizeof(*f));
  if (fs->cache_id == id)
    fs->cache_id = 0;
  return TF_OK;
}
TFResult tf_set_trash(TextFS *fs, uint32_t id, uint32_t rev, bool trash) {
  TextFile *f = tf_by_id(fs, id);
  if (!f)
    return TF_NOT_FOUND;
  if (f->kind != TF_PAINT || f->revision != rev || rev == UINT32_MAX)
    return TF_CONFLICT;
  uint8_t flags = trash ? TF_FLAG_TRASH : 0;
  if (f->flags != flags) {
    f->flags = flags;
    f->revision++;
  }
  return TF_OK;
}
static void encode_node(uint8_t *b, const TextFile *f) {
  memset(b, 0, 48);
  put32(b, f->id);
  put32(b + 4, f->revision);
  put32(b + 8, f->parent);
  put32(b + 12, f->crc);
  b[16] = (uint8_t)f->length;
  b[17] = (uint8_t)(f->length >> 8);
  b[18] = f->kind;
  b[19] = f->flags;
  b[20] = f->bank;
  memcpy(b + 21, f->name, 24);
}
static void decode_node(TextFile *f, const uint8_t *b) {
  memset(f, 0, sizeof(*f));
  f->id = get32(b);
  f->revision = get32(b + 4);
  f->parent = get32(b + 8);
  f->crc = get32(b + 12);
  f->length = (uint16_t)(b[16] | b[17] << 8);
  f->kind = b[18];
  f->flags = b[19];
  f->bank = b[20];
  memcpy(f->name, b + 21, 24);
}
#undef CAT_BYTES
#define CAT_BYTES (8u + TF_MAX_FILES * CAT_RECORD)
static uint8_t cat_byte(const TextFS *fs, size_t off) {
  if (off < 4)
    return (uint8_t)(fs->next_id >> (off * 8));
  if (off < 8)
    return off == 4 && fs->legacy_paint_imported;
  off -= 8;
  uint8_t b[48];
  encode_node(b, &fs->files[off / 48]);
  return b[off % 48];
}
static bool sane(const TextFS *fs) {
  if (!fs->next_id)
    return false;
  int counts[4] = {0};
  for (int i = 0; i < TF_MAX_FILES; i++) {
    const TextFile *f = &fs->files[i];
    if (!f->id)
      continue;
    if (f->kind < 1 || f->kind > 3 || !memchr(f->name, 0, 24) ||
        !name_valid(f->name, f->kind) || !f->revision || f->id >= fs->next_id ||
        !parent_valid(fs, f->parent) || f->length > max_length(f->kind) ||
        (f->flags & ~TF_FLAG_TRASH) || (f->flags && f->kind != TF_PAINT))
      return false;
    if (f->kind == TF_FOLDER) {
      if (f->length || f->crc || f->bank != TF_NO_BANK)
        return false;
    } else if (f->bank >= 4 ||
               (f->kind == TF_PAINT && f->length != TF_PAINT_BYTES))
      return false;
    counts[f->kind]++;
    for (int j = 0; j < i; j++)
      if (fs->files[j].id &&
          (fs->files[j].id == f->id || (fs->files[j].parent == f->parent &&
                                        !strcmp(fs->files[j].name, f->name))))
        return false;
    char path[128];
    if (tf_path(fs, f->id, path) != TF_OK)
      return false;
  }
  return counts[1] <= 8 && counts[2] <= 8 && counts[3] <= 4;
}
static bool payload_valid(const TextFile *f, int slot) {
  if (f->kind == TF_FOLDER)
    return true;
  uint8_t b[256];
  uint32_t c = ~0u;
  for (size_t off = 0; off < f->length; off += 256) {
    size_t n = f->length - off;
    if (n > 256)
      n = 256;
    if (persist_read_data(payload_key(slot, f->bank, off / 256), b, n) !=
        (int)n)
      return false;
    for (size_t j = 0; j < n; j++)
      c = crc_byte(c, b[j]);
  }
  return ~c == f->crc;
}
static bool load_catalog(TextFS *fs, int bank, uint32_t *generation) {
  uint8_t h[24], buf[256], record[48];
  uint32_t base = TF_CATALOG_BASE + bank * 5;
  if (persist_read_data(base, h, 24) != 24 || get32(h) != CAT_MAGIC ||
      get32(h + 4) != 2 || get32(h + 12) != CAT_BYTES ||
      get32(h + 20) != tf_crc32(h, 20))
    return false;
  uint32_t c = ~0u;
  memset(fs->files, 0, sizeof(fs->files));
  fs->next_id = 0;
  fs->legacy_paint_imported = false;
  for (size_t off = 0; off < CAT_BYTES; off += 256) {
    size_t n = CAT_BYTES - off;
    if (n > 256)
      n = 256;
    if (persist_read_data(base + 1 + off / 256, buf, n) != (int)n)
      return false;
    for (size_t j = 0; j < n; j++) {
      uint8_t b = buf[j];
      c = crc_byte(c, b);
      size_t p = off + j;
      if (p < 4)
        fs->next_id |= (uint32_t)b << (p * 8);
      else if (p < 8) {
        if (p == 4)
          fs->legacy_paint_imported = b != 0;
      } else {
        p -= 8;
        record[p % 48] = b;
        if (p % 48 == 47)
          decode_node(&fs->files[p / 48], record);
      }
    }
  }
  if (~c != get32(h + 16) || !sane(fs))
    return false;
  for (int i = 0; i < TF_MAX_FILES; i++)
    if (fs->files[i].id && !payload_valid(&fs->files[i], i))
      return false;
  *generation = get32(h + 8);
  return true;
}
TFResult tf_save(TextFS *fs) {
  if (!sane(fs))
    return TF_CORRUPT;
  for (int i = 0; i < TF_MAX_FILES; i++)
    if (fs->files[i].id && !payload_valid(&fs->files[i], i))
      return TF_CORRUPT;
  int bank = fs->active_bank == 0 ? 1 : 0;
  uint32_t base = TF_CATALOG_BASE + bank * 5;
  if (persist_exists(base) && persist_delete(base) < 0)
    return TF_IO;
  uint8_t b[256];
  uint32_t c = ~0u;
  for (size_t off = 0; off < CAT_BYTES; off += 256) {
    size_t n = CAT_BYTES - off;
    if (n > 256)
      n = 256;
    for (size_t j = 0; j < n; j++) {
      b[j] = cat_byte(fs, off + j);
      c = crc_byte(c, b[j]);
    }
    if (persist_write_data(base + 1 + off / 256, b, n) != (int)n)
      return TF_IO;
  }
  uint8_t h[24];
  put32(h, CAT_MAGIC);
  put32(h + 4, 2);
  put32(h + 8, fs->generation + 1);
  put32(h + 12, CAT_BYTES);
  put32(h + 16, ~c);
  put32(h + 20, tf_crc32(h, 20));
  if (persist_write_data(base, h, 24) != 24)
    return TF_IO;
  fs->active_bank = (int8_t)bank;
  fs->generation++;
  for (int i = 0; i < TF_MAX_FILES; i++)
    fs->references[bank][i] = fs->files[i].id && fs->files[i].kind != TF_FOLDER
                                  ? fs->files[i].bank
                                  : TF_NO_BANK;
  return TF_OK;
}
static bool old_header(int bank, uint8_t *h) {
  return persist_read_data(300 + bank * 67, h, 24) == 24 &&
         get32(h) == 0x31534654u && get32(h + 4) == 1 &&
         get32(h + 12) == OLD_BYTES && get32(h + 20) == tf_crc32(h, 20);
}
static bool old_scan(int bank, uint32_t expected) {
  uint8_t b[256];
  uint32_t c = ~0u;
  for (size_t off = 0; off < OLD_BYTES; off += 256) {
    size_t n = OLD_BYTES - off;
    if (n > 256)
      n = 256;
    if (persist_read_data(301 + bank * 67 + off / 256, b, n) != (int)n)
      return false;
    for (size_t j = 0; j < n; j++)
      c = crc_byte(c, b[j]);
  }
  return ~c == expected;
}
static bool old_read(int bank, size_t off, void *out, size_t n) {
  uint8_t b[256];
  uint8_t *p = out;
  while (n) {
    size_t chunk = off / 256, at = off % 256, count = OLD_BYTES - chunk * 256;
    if (count > 256)
      count = 256;
    if (persist_read_data(301 + bank * 67 + chunk, b, count) != (int)count)
      return false;
    size_t take = count - at;
    if (take > n)
      take = n;
    memcpy(p, b + at, take);
    p += take;
    off += take;
    n -= take;
  }
  return true;
}
static TFResult migrate_old(TextFS *fs) {
  uint8_t h[2][24];
  bool ok[2], any = false;
  for (int b = 0; b < 2; b++) {
    for (unsigned k = 0; k < 67; k++)
      any |= persist_exists(300 + b * 67 + k);
    ok[b] = old_header(b, h[b]) && old_scan(b, get32(h[b] + 16));
  }
  int first =
      ok[1] && (!ok[0] || (int32_t)(get32(h[1] + 8) - get32(h[0] + 8)) > 0) ? 1
                                                                            : 0;
  for (int attempt = 0; attempt < 2; attempt++) {
    int bank = first ^ attempt;
    if (!ok[bank])
      continue;
    tf_init(fs);
    bool good = true;
    uint8_t next[4];
    if (!old_read(bank, 0, next, 4))
      return TF_IO;
    uint32_t old_next = get32(next);
    for (int i = 0; i < 8 && good; i++) {
      uint8_t meta[34];
      if (!old_read(bank, 4 + i * 2082, meta, 34))
        return TF_IO;
      uint32_t id = get32(meta), rev = get32(meta + 4);
      if (!id)
        continue;
      size_t len = meta[8] | meta[9] << 8;
      if (!rev || id >= old_next || len > 2048 || !memchr(meta + 10, 0, 24) ||
          !name_valid((char *)meta + 10, TF_TEXT)) {
        good = false;
        break;
      }
      if (!old_read(bank, 4 + i * 2082 + 34, fs->cache, len))
        return TF_IO;
      fs->cache[len] =
          0; /* Use the old stable ID as next creation ID during migration. */
      fs->next_id = id;
      uint32_t created;
      TFResult r = tf_create_node(fs, 0, TF_TEXT, (char *)meta + 10, fs->cache,
                                  len, &created);
      if (r != TF_OK) {
        if (r == TF_IO)
          return r;
        good = false;
        break;
      }
      TextFile *f = tf_by_id(fs, created);
      f->revision = rev;
      for (int j = 0; j < TF_MAX_FILES; j++)
        if (&fs->files[j] != f && fs->files[j].id == id)
          good = false;
    }
    if (good) {
      fs->next_id = old_next;
      if (sane(fs)) {
        TFResult r = tf_save(fs);
        if (r != TF_OK)
          return r;
        return TF_OK;
      }
    }
  }
  tf_init(fs);
  return any ? TF_CORRUPT : TF_NOT_FOUND;
}
TFResult tf_load(TextFS *fs) {
  tf_init(fs);
  bool ok[2];
  uint32_t gen[2] = {0};
  bool any = false;
  for (int bank = 0; bank < 2; bank++) {
    for (unsigned k = 0; k < 5; k++)
      any |= persist_exists(TF_CATALOG_BASE + bank * 5 + k);
    ok[bank] = load_catalog(fs, bank, &gen[bank]);
    if (ok[bank])
      for (int i = 0; i < TF_MAX_FILES; i++)
        fs->references[bank][i] =
            fs->files[i].id && fs->files[i].kind != TF_FOLDER
                ? fs->files[i].bank
                : TF_NO_BANK;
  }
  int chosen = ok[1] && (!ok[0] || (int32_t)(gen[1] - gen[0]) > 0) ? 1 : 0;
  if (ok[chosen]) {
    uint32_t generation;
    if (!load_catalog(fs, chosen, &generation)) {
      tf_init(fs);
      return TF_CORRUPT;
    }
    fs->generation = generation;
    fs->active_bank = (int8_t)chosen;
    fs->cache_id = 0;
    return TF_OK;
  }
  if (persist_exists(TF_CATALOG_BASE) || persist_exists(TF_CATALOG_BASE + 5)) {
    tf_init(fs);
    return TF_CORRUPT;
  }
  TFResult legacy = migrate_old(fs);
  if (legacy == TF_NOT_FOUND && any)
    return TF_CORRUPT;
  return legacy;
}
static TFResult split_path(const TextFS *fs, const char *path, uint32_t *parent,
                           char name[24]) {
  if (!path)
    return TF_BAD_NAME;
  size_t len = 0;
  while (len <= 127 && path[len])
    len++;
  if (!len || len > 127)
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
    TFResult r = tf_lookup(fs, dir, &f);
    if (r != TF_OK)
      return r;
    if (f->kind != TF_FOLDER)
      return TF_NOT_FOUND;
    *parent = f->id;
  }
  return TF_OK;
}
TFResult tf_create(TextFS *fs, const char *path, const char *data, size_t len,
                   uint32_t *id) {
  uint32_t parent;
  char name[24];
  TFResult r = split_path(fs, path, &parent, name);
  return r == TF_OK ? tf_create_node(fs, parent, TF_TEXT, name, data, len, id)
                    : r;
}
TFResult tf_read(const TextFS *fs, const char *path, const TextFile **out) {
  return tf_lookup(fs, path, out);
}
TFResult tf_write(TextFS *fs, const char *path, uint32_t rev, const char *data,
                  size_t len) {
  const TextFile *f;
  TFResult r = tf_lookup(fs, path, &f);
  return r == TF_OK ? tf_write_id(fs, f->id, rev, data, len) : r;
}
TFResult tf_rename(TextFS *fs, const char *path, const char *name,
                   uint32_t rev) {
  const TextFile *f;
  TFResult r = tf_lookup(fs, path, &f);
  return r == TF_OK ? tf_rename_id(fs, f->id, name, rev) : r;
}
TFResult tf_delete(TextFS *fs, const char *path, uint32_t rev) {
  const TextFile *f;
  TFResult r = tf_lookup(fs, path, &f);
  return r == TF_OK ? tf_delete_id(fs, f->id, rev) : r;
}
TFResult tf_legacy_paint(TextFS *fs, const void *pixels, bool trash,
                         uint32_t *id) {
  if (id)
    *id = 0;
  if (fs->legacy_paint_imported) {
    for (int i = 0; i < TF_MAX_FILES; i++)
      if (fs->files[i].id && fs->files[i].kind == TF_PAINT) {
        if (id)
          *id = fs->files[i].id;
        break;
      }
    return TF_OK;
  }
  uint32_t created, old_next = fs->next_id;
  TFResult r =
      tf_create_node(fs, 0, TF_PAINT, "Painting.paint", pixels, 3072, &created);
  if (r != TF_OK)
    return r;
  TextFile *f = tf_by_id(fs, created);
  f->flags = trash ? TF_FLAG_TRASH : 0;
  fs->legacy_paint_imported = true;
  r = tf_save(fs);
  if (r != TF_OK) {
    memset(f, 0, sizeof(*f));
    fs->next_id = old_next;
    fs->legacy_paint_imported = false;
    return r;
  }
  if (id)
    *id = created;
  return TF_OK;
}
const char *tf_result_str(TFResult r) {
  static const char *const names[] = {"OK",
                                      "Not found",
                                      "Already exists",
                                      "Filesystem full",
                                      "File too large",
                                      "Invalid filename",
                                      "Revision conflict",
                                      "Storage error",
                                      "Corrupt filesystem"};
  return (unsigned)r < sizeof(names) / sizeof(names[0]) ? names[r]
                                                        : "Unknown error";
}

TFResult tf_duplicate(TextFS *fs, uint32_t source, uint32_t parent,
                      const char *name, uint32_t *id) {
  const TextFile *f = tf_by_id_const(fs, source);
  if (!f)
    return TF_NOT_FOUND;
  if (f->kind == TF_FOLDER)
    return TF_BAD_NAME;
  uint32_t revision = f->revision;
  size_t len = f->length;
  uint32_t crc = f->crc;
  TFStage stage;
  TFResult r =
      tf_stage_begin(fs, &stage, 0, parent, (TFKind)f->kind, name, len, 0);
  uint8_t buf[256];
  for (size_t off = 0; r == TF_OK && off < len; off += 256) {
    size_t n = len - off;
    if (n > 256)
      n = 256;
    r = tf_read_bytes(fs, source, revision, off, buf, n);
    if (r == TF_OK)
      r = tf_stage_data(&stage, buf, n);
  }
  if (r == TF_OK)
    r = tf_stage_finish(fs, &stage, crc, id);
  tf_stage_cancel(&stage);
  return r;
}

TFResult tf_relocate(TextFS*fs,uint32_t id,uint32_t parent,const char*name,uint32_t revision){
 TextFile*f=tf_by_id(fs,id);if(!f)return TF_NOT_FOUND;
 if(f->revision!=revision||revision==UINT32_MAX)return TF_CONFLICT;
 if(!name_valid(name,f->kind))return TF_BAD_NAME;
 if(!parent_valid(fs,parent))return TF_NOT_FOUND;
 const TextFile*dup=sibling(fs,parent,name);if(dup&&dup!=f)return TF_EXISTS;
 uint32_t at=parent;for(int n=0;at&&n<TF_MAX_FILES;n++){if(at==id)return TF_CONFLICT;const TextFile*p=tf_by_id_const(fs,at);if(!p)return TF_CORRUPT;at=p->parent;}if(at)return TF_CORRUPT;
 TextFile old=*f;f->parent=parent;strcpy(f->name,name);char path[TF_PATH_MAX+1];
 for(int i=0;i<TF_MAX_FILES;i++)if(fs->files[i].id&&tf_path(fs,fs->files[i].id,path)!=TF_OK){*f=old;return TF_BAD_NAME;}
 f->revision++;return TF_OK;
}
