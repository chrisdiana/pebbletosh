#pragma once
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#define TF_MAX_FILES 20
#define TF_TEXT_MAX 8
#define TF_FOLDER_MAX 8
#define TF_PAINT_MAX 4
#define TF_NAME_MAX 23
#define TF_PATH_MAX 127
#define TF_CONTENT_MAX 2048
#define TF_PAINT_BYTES 3072
#define TF_PERSIST_BASE 300 /* Legacy flat filesystem only. */
#define TF_CATALOG_BASE 2000
#define TF_PAYLOAD_BASE 2100
#define TF_FLAG_TRASH 1
#define TF_NO_BANK 255
/* Kind values are also the phone transfer type values. */
typedef enum { TF_TEXT = 1, TF_FOLDER = 2, TF_PAINT = 3 } TFKind;
typedef enum {
  TF_OK,
  TF_NOT_FOUND,
  TF_EXISTS,
  TF_FULL,
  TF_TOO_LARGE,
  TF_BAD_NAME,
  TF_CONFLICT,
  TF_IO,
  TF_CORRUPT
} TFResult;
typedef struct {
  uint32_t id, revision, parent, crc;
  uint16_t length;
  uint8_t kind, flags, bank;
  char name[TF_NAME_MAX + 1];
} TextFile;
typedef struct {
  TextFile files[TF_MAX_FILES];
  uint32_t next_id, generation, cache_id, cache_revision;
  bool legacy_paint_imported;
  int8_t active_bank;
  uint8_t references[2][TF_MAX_FILES];
  uint8_t reservations[TF_MAX_FILES];
  char cache[TF_CONTENT_MAX + 1];
} TextFS;
/* A staged upload uses one 256-byte chunk; publication occurs only at finish.
 */
typedef struct {
  TextFS *owner;
  TextFile node;
  uint32_t received, crc;
  uint16_t used;
  uint8_t slot, bank;
  bool active;
  uint8_t buffer[256];
} TFStage;
void tf_init(TextFS *);
TFResult tf_load(TextFS *);
TFResult tf_save(TextFS *);
TextFile *tf_by_id(TextFS *, uint32_t id);
const TextFile *tf_by_id_const(const TextFS *, uint32_t id);
TFResult tf_path(const TextFS *, uint32_t id, char path[TF_PATH_MAX + 1]);
TFResult tf_lookup(const TextFS *, const char *path, const TextFile **);
/* Cache pointer remains valid until the next content read or mutation. */
TFResult tf_content(TextFS *, uint32_t id, const char **content);
TFResult tf_duplicate(TextFS *, uint32_t source, uint32_t parent,
                      const char *name, uint32_t *id);
TFResult tf_legacy_paint(TextFS *, const void *pixels, bool trashed,
                         uint32_t *id);
TFResult tf_read_bytes(const TextFS *, uint32_t id, uint32_t revision,
                       size_t offset, void *buffer, size_t length);
TFResult tf_create_node(TextFS *, uint32_t parent, TFKind kind,
                        const char *name, const void *data, size_t length,
                        uint32_t *id);
TFResult tf_write_id(TextFS *, uint32_t id, uint32_t revision, const void *data,
                     size_t length);
TFResult tf_rename_id(TextFS *, uint32_t id, const char *name,
                      uint32_t revision);
TFResult tf_move(TextFS *, uint32_t id, uint32_t parent, uint32_t revision);
TFResult tf_delete_id(TextFS *, uint32_t id, uint32_t revision);
TFResult tf_set_trash(TextFS *, uint32_t id, uint32_t revision, bool trashed);
TFResult tf_stage_begin(TextFS *, TFStage *, uint32_t id, uint32_t parent,
                        TFKind kind, const char *name, size_t length,
                        uint32_t revision);
TFResult tf_stage_data(TFStage *, const void *data, size_t length);
TFResult tf_stage_finish(TextFS *, TFStage *, uint32_t expected_crc,
                         uint32_t *id);
void tf_stage_cancel(TFStage *);
uint32_t tf_crc32(const void *, size_t);
/* Compatibility adapters resolve full paths, with root Documents as parent0. */
TFResult tf_create(TextFS *, const char *, const char *, size_t, uint32_t *);
TFResult tf_read(const TextFS *, const char *, const TextFile **);
TFResult tf_write(TextFS *, const char *, uint32_t, const char *, size_t);
TFResult tf_rename(TextFS *, const char *, const char *, uint32_t);
TFResult tf_delete(TextFS *, const char *, uint32_t);
const char *tf_result_str(TFResult);

TFResult tf_relocate(TextFS *,uint32_t id,uint32_t parent,const char *name,uint32_t revision);
