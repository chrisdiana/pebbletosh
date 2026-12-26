#pragma once
#include "code_runtime.h"
#include "text_fs.h"
#define TERM_INPUT 192
#define TERM_OUTPUT 512
#define TERM_TOKENS 40
typedef struct {
  TextFS *fs;
  CodeRuntime *runtime;
  union {
    char input[TERM_INPUT];
    char job[TERM_INPUT];
  };
  char history[TERM_INPUT];
  char output[TERM_OUTPUT], question[80];
  uint8_t offset[TERM_TOKENS], kind[TERM_TOKENS];
  uint32_t cwd, open_id, wait_ms, remove_mask;
  uint16_t source_len, previous_len, output_len, work_len, page_pos, scroll;
  uint8_t tokens, pc, end, stage, status, js_mode, page_lines, page_columns;
  bool busy, repl, multiline, waiting, approved, pager, truncated, connected,
      input_ready;
  bool changed, clear_requested, graphics, graphics_seen;
  void (*date)(char *, size_t);
  int (*measure)(char);
  uint16_t page_width;
} Terminal;
void term_init(Terminal *, TextFS *, CodeRuntime *, void (*)(char *, size_t));
bool term_submit(Terminal *);
void term_step(Terminal *, unsigned elapsed_ms);
void term_stop(Terminal *);
void term_confirm(Terminal *, bool);
void term_page(Terminal *);
void term_put(Terminal *, const char *);

/* Tab: shell commands/paths; REPL retains four-space indentation. */
bool term_complete(Terminal *);
