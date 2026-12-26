#pragma once
#include <stddef.h>
#include <stdint.h>
enum SyntaxRole { SYNTAX_DEFAULT, SYNTAX_KEYWORD, SYNTAX_NUMBER, SYNTAX_STRING, SYNTAX_COMMENT, SYNTAX_FUNCTION, SYNTAX_OPERATOR };
/* Writes exactly length roles. Source need not be NUL terminated. */
void syntax_highlight(const char *source, size_t length, uint8_t *roles);

/* Seven syntax roles packed into3 bits each; writes ceil(length*3/8) bytes.
 * Unused high bits are zero. */
void syntax_highlight_packed(const char *source,size_t length,uint8_t *packed);
uint8_t syntax_packed_get(const uint8_t *packed,size_t length,size_t index);
