#include "file_transfer.h"
#include <assert.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>
static unsigned char disk[4096][256];
static int sizes[4096], fail = -1;
bool persist_exists(uint32_t k) { return sizes[k] > 0; }
int persist_read_data(uint32_t k, void *p, size_t n) {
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
static TextFS fs;
static bool ready = true;
static unsigned changes;
static uint32_t changed_id;
static bool before(void) { return ready; }
static void after(uint32_t id) {
  changes++;
  changed_id = id;
}
static FTResponse response;
static void request(FTRequest *q, uint32_t expected) {
  ft_handle(q, &response);
  assert(response.status == expected);
  assert(response.op == q->op && response.seq == q->seq);
}
static FTRequest begin(const char *name, const char *text, bool overwrite,
                       uint32_t id, uint32_t revision) {
  FTRequest q = {.op = FT_BEGIN,
                 .seq = 1,
                 .length = (uint32_t)strlen(text),
                 .crc = ft_crc32(text, strlen(text)),
                 .overwrite = overwrite,
                 .id = id,
                 .revision = revision};
  strcpy(q.name, name);
  request(&q, 0);
  return q;
}
static void upload(const char *text) {
  FTRequest q = {
      .op = FT_DATA, .seq = 2, .data_length = (uint16_t)strlen(text)};
  strcpy(q.data, text);
  request(&q, 0);
  request(&q, 0);
  q.op = FT_COMMIT;
  q.seq = 3;
  request(&q, 0);
}
static const char *content(uint32_t id) {
  const char *p = NULL;
  assert(tf_content(&fs, id, &p) == TF_OK);
  return p;
}
int main(void) {
  tf_init(&fs);
  ft_init(&fs, before, after);
  assert(ft_crc32("123456789", 9) == 0xcbf43926);
  FTRequest q = {.op = FT_LIST, .seq = 1};
  request(&q, FT_LIST_END);
  begin("hello.js", "console.log(42);", false, 0, 0);
  upload("console.log(42);");
  assert(changes == 1 && changed_id == 1);
  q = (FTRequest){.op = FT_LIST};
  request(&q, 0);
  assert(response.id == 1 && !strcmp(response.name, "hello.js") &&
         response.revision == 1);
  q = (FTRequest){.op = FT_GET, .id = 1, .revision = 1};
  request(&q, 0);
  assert(!strcmp(response.data, "console.log(42);") &&
         response.data_length == 16);
  q.revision = 2;
  request(&q, TF_CONFLICT + 1);
  q.id = 88;
  request(&q, TF_NOT_FOUND + 1);
  q = (FTRequest){.op = FT_BEGIN, .length = 2049};
  strcpy(q.name, "a.txt");
  request(&q, TF_TOO_LARGE + 1);
  q.length = 0;
  strcpy(q.name, "a.exe");
  request(&q, TF_BAD_NAME + 1);
  strcpy(q.name, "hello.js");
  request(&q, TF_EXISTS + 1);
  q.overwrite = true;
  q.id = 1;
  q.revision = 8;
  request(&q, TF_CONFLICT + 1);
  begin("hello.js", "new", true, 1, 1);
  q = (FTRequest){.op = FT_DATA, .offset = 1, .data_length = 1};
  strcpy(q.data, "x");
  request(&q, TF_CONFLICT + 1);
  q.offset = 0;
  q.data[0] = 1;
  request(&q, TF_CORRUPT + 1);
  q = (FTRequest){.op = FT_COMMIT};
  request(&q, TF_CORRUPT + 1);
  q = (FTRequest){.op = FT_DATA, .data_length = 3};
  strcpy(q.data, "new");
  request(&q, 0);
  q.op = FT_COMMIT;
  ready = false;
  request(&q, TF_CONFLICT + 1);
  ready = true;
  fail = 0;
  request(&q, TF_IO + 1);
  fail = -1;
  assert(fs.files[0].revision == 1 && !strcmp(content(1), "console.log(42);") &&
         changes == 1);
  request(&q, 0);
  assert(changes == 2 && fs.files[0].revision == 2 &&
         !strcmp(content(1), "new"));
  begin("fresh.txt", "fresh", false, 0, 0);
  q = (FTRequest){.op = FT_DATA, .data_length = 5};
  strcpy(q.data, "fresh");
  request(&q, 0);
  q.op = FT_COMMIT;
  fail = 0;
  request(&q, TF_IO + 1);
  fail = -1;
  assert(fs.next_id == 2 && !fs.files[1].id);
  request(&q, 0);
  assert(fs.next_id == 3 && fs.files[1].id == 2);
  begin("hello.js", "stale", true, 1, 2);
  assert(tf_write(&fs, "hello.js", 2, "external", 8) == TF_CONFLICT);
  fs.files[0]
      .revision++; /* Simulate an external metadata change during upload. */
  q = (FTRequest){.op = FT_DATA, .data_length = 5};
  strcpy(q.data, "stale");
  request(&q, 0);
  q.op = FT_COMMIT;
  request(&q, TF_CONFLICT + 1);
  assert(!strcmp(content(1), "new"));
  char full[2049];
  memset(full, 'a', 2048);
  full[2048] = 0;
  begin("full.txt", full, false, 0, 0);
  for (unsigned off = 0; off < 2048; off += 192) {
    unsigned n = 2048 - off;
    if (n > 192)
      n = 192;
    q = (FTRequest){.op = FT_DATA, .offset = off, .data_length = n};
    memcpy(q.data, full + off, n);
    request(&q, 0);
  }
  q.op = FT_COMMIT;
  request(&q, 0);
  uint32_t id = response.id, rev = response.revision;
  for (unsigned off = 0; off < 2048; off += 192) {
    q = (FTRequest){.op = FT_GET, .id = id, .revision = rev, .offset = off};
    request(&q, 0);
    assert(response.data_length <= 192 &&
           !memcmp(response.data, full + off, response.data_length));
  }
  assert(tf_write(&fs, "full.txt", rev, "changed", 7) == TF_OK);
  q = (FTRequest){.op = FT_GET, .id = id, .revision = rev, .offset = 192};
  request(&q, TF_CONFLICT + 1);
  TextFS loaded;
  assert(tf_load(&loaded) == TF_OK);
  const TextFile *f;
  assert(tf_read(&loaded, "full.txt", &f) == TF_OK && f->length == 2048);
  q = (FTRequest){.op = FT_BEGIN, .kind = TF_FOLDER};
  strcpy(q.name, "Art");
  request(&q, 0);
  q.op = FT_COMMIT;
  request(&q, 0);
  uint32_t folder = response.id;
  assert(response.kind == TF_FOLDER);
  unsigned char paint[3072];
  memset(paint, 0xa0, sizeof(paint));
  q = (FTRequest){.op = FT_BEGIN,
                  .kind = TF_PAINT,
                  .flags = TF_FLAG_TRASH,
                  .length = 3072,
                  .crc = tf_crc32(paint, sizeof(paint))};
  strcpy(q.name, "Art/Test.paint");
  request(&q, 0);
  for (unsigned off = 0; off < sizeof(paint); off += 192) {
    q = (FTRequest){.op = FT_DATA, .offset = off, .data_length = 192};
    memcpy(q.data, paint + off, 192);
    request(&q, 0);
    request(&q, 0);
  }
  q = (FTRequest){.op = FT_COMMIT};
  fail = 0;
  request(&q, TF_IO + 1);
  fail = -1;
  request(&q, 0);
  uint32_t painting = response.id;
  assert(response.kind == TF_PAINT && response.flags == TF_FLAG_TRASH &&
         !strcmp(response.name, "Art/Test.paint"));
  for (unsigned off = 0; off < sizeof(paint); off += 192) {
    q = (FTRequest){.op = FT_GET, .id = painting, .revision = 1, .offset = off};
    request(&q, 0);
    assert(response.data_length == 192 &&
           !memcmp(response.data, paint + off, 192));
  }
  assert(tf_by_id(&fs, painting)->parent == folder);
  q = (FTRequest){.op = FT_BEGIN, .kind = TF_PAINT, .length = 3072, .crc = 0};
  strcpy(q.name, "bad.paint");
  request(&q, 0);
  q = (FTRequest){.op = FT_DATA, .data_length = 1};
  q.data[0] = (char)0xff;
  request(&q, TF_CORRUPT + 1);
  ft_cancel();
  puts("Transfer manifest/export/import, ASCII/CRC/size/revision validation, "
       "retry ACKs, hooks and rollback tests passed.");
  return 0;
}
