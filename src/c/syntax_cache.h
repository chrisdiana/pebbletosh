#pragma once
#include "syntax.h"
#include <stdbool.h>
#define SYNTAX_CACHE_MAX 2048
#define SYNTAX_CACHE_BYTES 1024
typedef struct {
 uint8_t packed[SYNTAX_CACHE_BYTES];
 uint32_t generation;
 size_t length;
 bool valid;
} SyntaxCache;
/* Caller changes generation for every source mutation/load. Source identity
 * is intentionally not inferred from hashes. True means a lex pass occurred.
 * Lengths beyond2048 are clamped. Invalid/EOF indices return default. */
bool syntax_cache_update(SyntaxCache *,const char *source,size_t length,uint32_t generation);
uint8_t syntax_cache_get(const SyntaxCache *,size_t index);
