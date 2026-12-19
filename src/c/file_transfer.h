#pragma once
#include "text_fs.h"
#include <stdbool.h>
#define FT_CHUNK_SIZE 192
/* Wire keys shared by AppMessage and the phone bridge. */
enum {
  FT_KEY_OP = 100,
  FT_KEY_SEQ,
  FT_KEY_STATUS,
  FT_KEY_ID,
  FT_KEY_REV,
  FT_KEY_NAME,
  FT_KEY_LENGTH,
  FT_KEY_CRC,
  FT_KEY_OFFSET,
  FT_KEY_DATA,
  FT_KEY_OVERWRITE,
  FT_KEY_KIND,
  FT_KEY_FLAGS
};
enum { FT_LIST = 1, FT_GET, FT_BEGIN, FT_DATA, FT_COMMIT };
enum { FT_SUCCESS = 0, FT_LIST_END = 1 };
/* Errors on the wire are TFResult + 1; success is zero. */
typedef struct {
  uint32_t op, seq, id, revision, length, crc, offset, kind, flags;
  bool overwrite;
  char name[TF_PATH_MAX + 1];
  char data[FT_CHUNK_SIZE + 1];
  uint16_t data_length;
} FTRequest;
typedef struct {
  uint32_t op, seq, status, id, revision, length, crc, offset, kind, flags;
  char name[TF_PATH_MAX + 1];
  char data[FT_CHUNK_SIZE + 1];
  uint16_t data_length;
} FTResponse;
/* One transfer session; no allocation. Hooks flush editors before access and
 * reload a changed active document after a successful durable commit. */
void ft_init(TextFS *fs, bool (*before)(void), void (*after)(uint32_t));
void ft_handle(const FTRequest *request, FTResponse *response);
void ft_cancel(void);
uint32_t ft_crc32(const void *data, size_t length);
