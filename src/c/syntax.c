#include "syntax.h"
#include <stdbool.h>
#include <string.h>
static bool digit(char c) { return c >= '0' && c <= '9'; }
static bool ident(char c) {
  return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_' ||
         c == '$' || (unsigned char)c >= 128;
}
static bool space(char c) {
  return c == ' ' || c == '\t' || c == '\r' || c == '\n';
}
static bool keyword(const char *s, size_t n) {
  static const char *words[] = {
      "let",    "var",   "const",   "function",  "return", "if",
      "else",   "for",   "while",   "do",        "break",  "continue",
      "true",   "false", "null",    "undefined", "typeof", "new",
      "class",  "this",  "throw",   "try",       "catch",  "finally",
      "switch", "case",  "default", "in",        "of",     "delete",
      "void",   "async", "await",   "yield",     "import", "export"};
  for (size_t i = 0; i < sizeof(words) / sizeof(words[0]); i++)
    if (strlen(words[i]) == n && !memcmp(s, words[i], n))
      return true;
  return false;
}
static void write_roles(uint8_t *roles, size_t start, size_t count,
                        uint8_t role, bool packed) {
  if (!packed) {
    memset(roles + start, role, count);
    return;
  }
  for (size_t i = start; i < start + count; i++) {
    size_t bit = i * 3, byte = bit / 8;
    unsigned shift = bit % 8;
    roles[byte] =
        (uint8_t)((roles[byte] & ~(7u << shift)) | ((unsigned)role << shift));
    if (shift > 5)
      roles[byte + 1] = (uint8_t)((roles[byte + 1] & ~(7u >> (8 - shift))) |
                                  ((unsigned)role >> (8 - shift)));
  }
}
static void highlight(const char *s, size_t n, uint8_t *roles, bool packed) {
  if (!roles || !n)
    return;
  memset(roles, SYNTAX_DEFAULT, packed ? (n * 3 + 7) / 8 : n);
  if (!s)
    return;
  size_t i = 0;
  while (i < n) {
    size_t start = i;
    unsigned role = SYNTAX_DEFAULT;
    char c = s[i];
    if (c == '/' && i + 1 < n && s[i + 1] == '/') {
      role = SYNTAX_COMMENT;
      i += 2;
      while (i < n && s[i] != '\n')
        i++;
    } else if (c == '/' && i + 1 < n && s[i + 1] == '*') {
      role = SYNTAX_COMMENT;
      i += 2;
      while (i < n) {
        if (s[i] == '*' && i + 1 < n && s[i + 1] == '/') {
          i += 2;
          break;
        }
        i++;
      }
    } else if (c == '\'' || c == '"' || c == '`') {
      role = SYNTAX_STRING;
      i++;
      while (i < n) {
        char q = s[i++];
        if (q == '\\') {
          if (i < n)
            i++;
        } else if (q == c)
          break;
      }
    } else if (ident(c)) {
      i++;
      while (i < n && (ident(s[i]) || digit(s[i])))
        i++;
      if (keyword(s + start, i - start))
        role = SYNTAX_KEYWORD;
      else {
        size_t look = i;
        while (look < n && space(s[look]))
          look++;
        if (look < n && s[look] == '(')
          role = SYNTAX_FUNCTION;
      }
    } else if (digit(c) || (c == '.' && i + 1 < n && digit(s[i + 1]))) {
      role = SYNTAX_NUMBER;
      i++;
      if (c == '0' && i < n &&
          (s[i] == 'x' || s[i] == 'X' || s[i] == 'b' || s[i] == 'B' ||
           s[i] == 'o' || s[i] == 'O')) {
        char base = s[i++];
        while (i < n && (digit(s[i]) || s[i] == '_' ||
                         ((base == 'x' || base == 'X') &&
                          ((s[i] >= 'a' && s[i] <= 'f') ||
                           (s[i] >= 'A' && s[i] <= 'F')))))
          i++;
      } else {
        while (i < n && (digit(s[i]) || s[i] == '_'))
          i++;
        if (c != '.' && i < n && s[i] == '.') {
          i++;
          while (i < n && (digit(s[i]) || s[i] == '_'))
            i++;
        }
        if (i < n && (s[i] == 'e' || s[i] == 'E')) {
          size_t exp = i++;
          if (i < n && (s[i] == '+' || s[i] == '-'))
            i++;
          size_t first = i;
          while (i < n && digit(s[i]))
            i++;
          if (first == i)
            i = exp;
        }
      }
    } else {
      i++;
      if (strchr("+-*/%=!<>&|^~?:.,;(){}[]", c) && c)
        role = SYNTAX_OPERATOR;
    }
    write_roles(roles, start, i - start, (uint8_t)role, packed);
  }
}

void syntax_highlight(const char *s, size_t n, uint8_t *roles) {
  highlight(s, n, roles, false);
}
void syntax_highlight_packed(const char *s, size_t n, uint8_t *roles) {
  highlight(s, n, roles, true);
}
uint8_t syntax_packed_get(const uint8_t *packed, size_t length, size_t index) {
  if (!packed || index >= length)
    return SYNTAX_DEFAULT;
  size_t bit = index * 3, byte = bit / 8;
  unsigned shift = bit % 8, value = packed[byte] >> shift;
  if (shift > 5)
    value |= (unsigned)packed[byte + 1] << (8 - shift);
  return value & 7;
}
