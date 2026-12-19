#include "text_fs.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static unsigned char disk[4096][256];
static int sizes[4096], fail = -1;
bool persist_exists(uint32_t k) {
  assert(k < 4096);
  return sizes[k] > 0;
}
int persist_read_data(uint32_t k, void *p, size_t n) {
  assert(k < 4096);
  if (sizes[k] != (int)n)
    return -1;
  memcpy(p, disk[k], n);
  return (int)n;
}
int persist_write_data(uint32_t k, const void *p, size_t n) {
  assert(k < 4096 && n <= 256);
  if (fail == 0)
    return -1;
  if (fail > 0)
    fail--;
  memcpy(disk[k], p, n);
  sizes[k] = (int)n;
  return (int)n;
}
int persist_delete(uint32_t k) {
  if (fail == 0)
    return -1;
  if (fail > 0)
    fail--;
  sizes[k] = 0;
  return 0;
}
static void reset(void) {
  memset(sizes, 0, sizeof(sizes));
  memset(disk, 0, sizeof(disk));
  fail = -1;
}
static void text(TextFS *fs, uint32_t id, const char *want) {
  const char *p;
  assert(tf_content(fs, id, &p) == TF_OK && !strcmp(p, want));
}
static void put32(unsigned char *p, uint32_t v) {
  for (int i = 0; i < 4; i++)
    p[i] = (unsigned char)(v >> (8 * i));
}
static void basic(void) {
  TextFS fs, loaded;
  tf_init(&fs);
  assert(tf_load(&fs) == TF_NOT_FOUND);
  uint32_t dir, sub, a, b;
  assert(tf_create_node(&fs, 0, TF_FOLDER, "Work", NULL, 0, &dir) == TF_OK);
  assert(tf_create_node(&fs, dir, TF_FOLDER, "Sub", NULL, 0, &sub) == TF_OK);
  assert(tf_create_node(&fs, dir, TF_TEXT, "a.js", "one", 3, &a) == TF_OK);
  assert(tf_create_node(&fs, sub, TF_TEXT, "a.js", "two", 3, &b) == TF_OK);
  char path[128];
  assert(tf_path(&fs, b, path) == TF_OK && !strcmp(path, "Work/Sub/a.js"));
  const TextFile *f;
  assert(tf_lookup(&fs, path, &f) == TF_OK && f->id == b);
  assert(tf_create(&fs, "Work/a.js", "", 0, NULL) == TF_EXISTS);
  assert(tf_move(&fs, dir, sub, 1) == TF_CONFLICT);
  assert(tf_delete_id(&fs, dir, 1) == TF_CONFLICT);
  assert(tf_write_id(&fs, a, 0, "bad", 3) == TF_CONFLICT);
  assert(tf_write_id(&fs, a, 1, "edited", 6) == TF_OK);
  text(&fs, b, "two");
  text(&fs, a, "edited");
  assert(tf_rename_id(&fs, b, "renamed.txt", 1) == TF_OK);
  assert(tf_move(&fs, b, 0, 2) == TF_OK);
  assert(tf_save(&fs) == TF_OK);
  assert(tf_load(&loaded) == TF_OK);
  text(&loaded, a, "edited");
  text(&loaded, b, "two");
  assert(tf_path(&loaded, b, path) == TF_OK && !strcmp(path, "renamed.txt"));
  uint32_t clone;
  assert(tf_duplicate(&loaded, a, 0, "copy.js", &clone) == TF_OK);
  text(&loaded, clone, "edited");
  assert(tf_duplicate(&loaded, dir, 0, "copy", NULL) == TF_BAD_NAME);
  assert(tf_delete_id(&loaded, b, 3) == TF_OK);
  assert(tf_delete_id(&loaded, sub, 1) == TF_OK);
  assert(tf_save(&loaded) == TF_OK);
  assert(tf_load(&fs) == TF_OK && !tf_by_id(&fs, b));
}
static void failures(void) {
  for (int point = 0; point < 8; point++) {
    reset();
    TextFS fs, read;
    tf_init(&fs);
    uint32_t id;
    assert(tf_create(&fs, "a.txt", "v1", 2, &id) == TF_OK);
    assert(tf_save(&fs) == TF_OK);
    assert(tf_write_id(&fs, id, 1, "v2", 2) == TF_OK);
    assert(tf_save(&fs) == TF_OK);
    assert(tf_write_id(&fs, id, 2, "v3", 2) == TF_OK);
    fail = point;
    TFResult r = tf_save(&fs);
    fail = -1;
    assert(tf_load(&read) == TF_OK);
    text(&read, id, r == TF_OK ? "v3" : "v2");
    if (r != TF_OK) {
      text(&fs, id, "v3");
      assert(tf_save(&fs) == TF_OK);
    }
  }
  /* A failed staged replacement preserves an earlier unsaved payload. */
  reset();
  TextFS fs, read;
  tf_init(&fs);
  uint32_t id;
  assert(tf_create(&fs, "a.txt", "durable", 7, &id) == TF_OK);
  assert(tf_save(&fs) == TF_OK);
  assert(tf_write_id(&fs, id, 1, "pending", 7) == TF_OK);
  fail = 0;
  assert(tf_write_id(&fs, id, 2, "broken", 6) == TF_IO);
  fail = -1;
  text(&fs, id, "pending");
  assert(tf_load(&read) == TF_OK);
  text(&read, id, "durable");
  assert(tf_save(&fs) == TF_OK);
  assert(tf_write_id(&fs, id, 2, "third", 5) == TF_OK);
  assert(tf_save(&fs) == TF_OK);
  TextFile *f = tf_by_id(&fs, id);
  int slot = (int)(f - fs.files);
  disk[TF_PAYLOAD_BASE + slot * 48 + f->bank * 12][0] ^= 1;
  assert(tf_load(&read) == TF_OK);
  text(&read, id, "pending");
}
static void chunk_failures(void) {
  for (int point = 0; point < 10; point++) {
    reset();
    TextFS fs, reboot;
    tf_init(&fs);
    uint32_t id;
    assert(tf_create(&fs, "a.txt", "old", 3, &id) == TF_OK);
    assert(tf_save(&fs) == TF_OK);
    assert(tf_write_id(&fs, id, 1, "pending", 7) == TF_OK);
    char full[2048];
    memset(full, 'z', sizeof(full));
    fail = point;
    TFResult r = tf_write_id(&fs, id, 2, full, sizeof(full));
    fail = -1;
    if (r != TF_OK)
      text(&fs, id, "pending");
    assert(tf_load(&reboot) == TF_OK);
    text(&reboot, id, "old");
    assert(tf_save(&fs) == TF_OK);
    assert(tf_load(&reboot) == TF_OK);
    assert(tf_by_id(&reboot, id)->length == (r == TF_OK ? 2048 : 7));
  }
}
static void painting(void) {
  reset();
  TextFS fs, loaded;
  tf_init(&fs);
  unsigned char paint[3072], out[3072];
  for (unsigned i = 0; i < 3072; i++)
    paint[i] = (unsigned char)i;
  uint32_t id;
  assert(tf_legacy_paint(&fs, paint, true, &id) == TF_OK);
  assert(fs.legacy_paint_imported && tf_by_id(&fs, id)->flags == TF_FLAG_TRASH);
  assert(tf_load(&loaded) == TF_OK && loaded.legacy_paint_imported);
  assert(tf_read_bytes(&loaded, id, 1, 0, out, 3072) == TF_OK &&
         !memcmp(out, paint, 3072));
  uint32_t again;
  assert(tf_legacy_paint(&loaded, paint, false, &again) == TF_OK &&
         again == id);
  assert(tf_set_trash(&loaded, id, 1, false) == TF_OK);
  for (int i = 0; i < 3; i++) {
    char n[24];
    snprintf(n, sizeof(n), "p%d.paint", i);
    assert(tf_create_node(&loaded, 0, TF_PAINT, n, paint, 3072, NULL) == TF_OK);
  }
  assert(tf_create_node(&loaded, 0, TF_PAINT, "full.paint", paint, 3072,
                        NULL) == TF_FULL);
  assert(tf_save(&loaded) == TF_OK);
  assert(tf_load(&fs) == TF_OK && !tf_by_id(&fs, id)->flags);
}
static void legacy(void) {
  reset();
  static unsigned char payload[16660];
  memset(payload, 0, sizeof(payload));
  put32(payload, 19);
  put32(payload + 4, 18);
  put32(payload + 8, 7);
  payload[12] = 6;
  strcpy((char *)payload + 14, "Old.txt");
  memcpy(payload + 38, "legacy", 6);
  for (size_t off = 0; off < sizeof(payload); off += 256) {
    size_t n = sizeof(payload) - off;
    if (n > 256)
      n = 256;
    assert(persist_write_data(301 + off / 256, payload + off, n) == (int)n);
  }
  unsigned char h[24];
  put32(h, 0x31534654u);
  put32(h + 4, 1);
  put32(h + 8, 9);
  put32(h + 12, sizeof(payload));
  put32(h + 16, tf_crc32(payload, sizeof(payload)));
  put32(h + 20, tf_crc32(h, 20));
  assert(persist_write_data(300, h, 24) == 24);
  TextFS fs;
  assert(tf_load(&fs) == TF_OK && fs.next_id == 19);
  text(&fs, 18, "legacy");
  assert(tf_by_id(&fs, 18)->revision == 7);
  assert(persist_exists(300));
  assert(tf_load(&fs) == TF_OK);
  text(&fs, 18, "legacy"); /* Damaged new catalog must not silently re-import
                              stale flat data. */
  disk[TF_CATALOG_BASE][0] ^= 1;
  assert(tf_load(&fs) == TF_CORRUPT);
}
int main(void) {
  reset();
  basic();
  failures();
  chunk_failures();
  painting();
  legacy();
  printf(
      "Document store tests passed; TextFS=%zu TextFile=%zu Stage=%zu bytes.\n",
      sizeof(TextFS), sizeof(TextFile), sizeof(TFStage));
}
