#include "terminal.h"
#include "terminal_messages.inc"
#include <ctype.h>
#include <pebble.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
enum { WORD, PIPE, AND, SEQ, OUT, APPEND, IN };
static const char *const commands[] = {
    "help", "pwd",  "ls",    "cd",   "cat",   "head", "tail", "more",
    "wc",   "date", "sleep", "true", "false", "open", "run",  "mkdir",
    "cp",   "mv",   "rm",    "save", "clear", "echo", "js"};
enum {
  HELP,
  PWD,
  LS,
  CD,
  CAT,
  HEAD,
  TAIL,
  MORE,
  WC,
  DATE,
  SLEEP,
  TRUE,
  FALSE,
  OPEN,
  RUN,
  MKDIR,
  CP,
  MV,
  RM,
  SAVE,
  CLEAR,
  ECHO,
  JS
};
static char *work(Terminal *t) {
  t->fs->cache_id = 0;
  return t->fs->cache;
}
/* Private ephemeral REPL source: outside catalog/payload key ranges.
 * Only append-touched pages are written; no editor/painting buffer is borrowed.
 */
#define TERM_SOURCE_KEY 3500
static bool source_load(Terminal *t) {
  char *w = work(t);
  for (unsigned off = 0; off < t->source_len; off += 256) {
    unsigned n = t->source_len - off;
    if (n > 256)
      n = 256;
    if (persist_read_data(TERM_SOURCE_KEY + off / 256, w + off, n) != (int)n)
      return false;
  }
  w[t->source_len] = 0;
  return true;
}
static bool source_store(Terminal *t, unsigned from) {
  char *w = work(t);
  for (unsigned off = (from / 256) * 256; off < t->source_len; off += 256) {
    unsigned n = t->source_len - off;
    if (n > 256)
      n = 256;
    if (persist_write_data(TERM_SOURCE_KEY + off / 256, w + off, n) != (int)n)
      return false;
  }
  return true;
}
void term_put(Terminal *t, const char *s) {
  size_t n = strlen(s);
  if (n >= TERM_OUTPUT) {
    s += n - (TERM_OUTPUT - 1);
    n = TERM_OUTPUT - 1;
    t->truncated = true;
  }
  if (t->output_len + n >= TERM_OUTPUT) {
    size_t drop = t->output_len + n - (TERM_OUTPUT - 1);
    memmove(t->output, t->output + drop, t->output_len - drop);
    t->output_len -= drop;
    t->truncated = true;
  }
  memcpy(t->output + t->output_len, s, n + 1);
  t->output_len += n;
  static const char notice[] = "[older output omitted]\n";
  if (t->truncated && strncmp(t->output, notice, sizeof notice - 1)) {
    size_t keep = TERM_OUTPUT - sizeof notice;
    if (t->output_len > keep) {
      size_t drop = t->output_len - keep;
      memmove(t->output, t->output + drop, keep + 1);
      t->output_len = keep;
    }
    memmove(t->output + sizeof notice - 1, t->output, t->output_len + 1);
    memcpy(t->output, notice, sizeof notice - 1);
    t->output_len += sizeof notice - 1;
  }
  t->scroll = 0;
}
static int error(Terminal *t, const char *s) {
  term_put(t, s);
  term_put(t, "\n");
  t->status = 1;
  return -1;
}
static __attribute__((noinline)) int failure(Terminal *t, unsigned id) {
  return error(t, terminal_message(id));
}
static int fs_error(Terminal *t, TFResult r) {
  static const char *const msg[] = {"OK",
                                    "Not found",
                                    "Name already exists",
                                    "Filesystem full",
                                    "File too large",
                                    "Invalid name/path",
                                    "File changed or wrong type",
                                    "Storage error",
                                    "Corrupt file"};
  return r == TF_OK ? 0 : error(t, msg[r <= TF_CORRUPT ? r : TF_IO]);
}
static bool number(const char *s, unsigned *out) {
  unsigned n = 0;
  if (!*s)
    return false;
  for (; *s; s++) {
    if (*s < '0' || *s > '9' || n > 100000)
      return false;
    n = n * 10 + *s - '0';
  }
  *out = n;
  return true;
}
static bool approve(Terminal *t, const char *s) {
  if (t->approved)
    return true;
  snprintf(t->question, sizeof t->question, "%s", s);
  t->waiting = true;
  return false;
}
static bool path(Terminal *t, const char *arg, char *out) {
  out[0] = 0;
  if (*arg != '/' && t->cwd && tf_path(t->fs, t->cwd, out) != TF_OK)
    return false;
  while (*arg) {
    while (*arg == '/')
      arg++;
    if (!*arg)
      break;
    const char *start = arg;
    while (*arg && *arg != '/')
      arg++;
    size_t n = arg - start;
    if (n == 1 && *start == '.')
      continue;
    if (n == 2 && start[0] == '.' && start[1] == '.') {
      char *q = strrchr(out, '/');
      if (q)
        *q = 0;
      else
        *out = 0;
      continue;
    }
    size_t l = strlen(out);
    if (n > TF_NAME_MAX || l + n + (l ? 1 : 0) > TF_PATH_MAX)
      return false;
    if (l)
      out[l++] = '/';
    memcpy(out + l, start, n);
    out[l + n] = 0;
    const char *remaining = arg;
    while (*remaining == '/')
      remaining++;
    if (*remaining) {
      const TextFile *f = NULL;
      if (tf_lookup(t->fs, out, &f) != TF_OK || !f || f->kind != TF_FOLDER ||
          (f->flags & TF_FLAG_TRASH))
        return false;
    }
  }
  return true;
}
static const TextFile *lookup(Terminal *t, const char *s) {
  char p[TF_PATH_MAX + 1];
  const TextFile *f = NULL;
  if (!path(t, s, p)) {
    failure(t, 0);
    return NULL;
  }
  TFResult r = tf_lookup(t->fs, p, &f);
  if (r != TF_OK || !f || (f->flags & TF_FLAG_TRASH)) {
    fs_error(t, r == TF_OK ? TF_NOT_FOUND : r);
    return NULL;
  }
  return f;
}
#include "terminal_complete.inc"
static bool destination(Terminal *t, const char *s, uint32_t *parent,
                        char *name, const TextFile **existing) {
  char p[TF_PATH_MAX + 1];
  if (!path(t, s, p)) {
    failure(t, 1);
    return false;
  }
  *existing = NULL;
  if (!*p) {
    *parent = 0;
    name[0] = 0;
    return true;
  }
  tf_lookup(t->fs, p, existing);
  if (*existing && ((*existing)->flags & TF_FLAG_TRASH)) {
    failure(t, 2);
    return false;
  }
  char *q = strrchr(p, '/');
  *parent = 0;
  if (q) {
    *q = 0;
    const TextFile *f = NULL;
    if (tf_lookup(t->fs, p, &f) != TF_OK || !f || f->kind != TF_FOLDER ||
        (f->flags & TF_FLAG_TRASH)) {
      failure(t, 3);
      return false;
    }
    *parent = f->id;
    q++;
  } else
    q = p;
  if (strlen(q) > TF_NAME_MAX) {
    failure(t, 4);
    return false;
  }
  strcpy(name, q);
  return true;
}
static int read_file(Terminal *t, const char *name) {
  const TextFile *f = lookup(t, name);
  if (!f)
    return -1;
  if (f->kind != TF_TEXT)
    return failure(t, 5);
  uint32_t id = f->id, rev = f->revision;
  size_t n = f->length;
  char *w = work(t);
  TFResult r = tf_read_bytes(t->fs, id, rev, 0, w, n);
  if (fs_error(t, r))
    return -1;
  w[n] = 0;
  t->work_len = n;
  return 0;
}
/* Payload publication is separate from the durable catalog commit. */
static int commit_node(Terminal *t, uint32_t id, const TextFile *old,
                       uint32_t next) {
  TFResult r = tf_save(t->fs);
  if (r != TF_OK) {
    TextFile *f = tf_by_id(t->fs, id);
    if (f) {
      if (old)
        *f = *old;
      else
        memset(f, 0, sizeof *f);
    }
    t->fs->next_id = next;
    t->fs->cache_id = 0;
    return fs_error(t, r);
  }
  t->changed = true;
  return 0;
}
static int write_file(Terminal *t, const char *name, const char *data, size_t n,
                      bool append) {
  uint32_t parent;
  char base[TF_NAME_MAX + 1];
  const TextFile *f;
  if (!destination(t, name, &parent, base, &f))
    return -1;
  if (!base[0] || (f && f->kind != TF_TEXT))
    return failure(t, 6);
  if (n > TF_CONTENT_MAX || (append && f && f->length + n > TF_CONTENT_MAX))
    return failure(t, 7);
  TextFile old = {0};
  if (f)
    old = *f;
  uint32_t old_next = t->fs->next_id, id = 0;
  TFStage stage;
  TFResult r =
      tf_stage_begin(t->fs, &stage, f ? f->id : 0, parent, TF_TEXT, base,
                     (append && f ? f->length : 0) + n, f ? f->revision : 0);
  uint32_t crc = ~0u; /* CRC is computed over exactly the staged content. */
  (void)crc;
  if (r == TF_OK && append && f) {
    unsigned char chunk[128];
    for (size_t off = 0; off < f->length && r == TF_OK; off += sizeof chunk) {
      size_t k = f->length - off;
      if (k > sizeof chunk)
        k = sizeof chunk;
      r = tf_read_bytes(t->fs, f->id, f->revision, off, chunk, k);
      if (r == TF_OK)
        r = tf_stage_data(&stage, chunk, k);
    }
  }
  if (r == TF_OK)
    r = tf_stage_data(&stage, data, n);
  /* The stage maintains its rolling CRC, before the final complement. */
  if (r == TF_OK)
    r = tf_stage_finish(t->fs, &stage, ~stage.crc, &id);
  tf_stage_cancel(&stage);
  if (fs_error(t, r))
    return -1;
  return commit_node(t, id, old.id ? &old : NULL, old_next);
}
static int lex(Terminal *t, const char *s) {
  unsigned w = 0, n = 0;
  while (*s) {
    while (isspace((unsigned char)*s))
      s++;
    if (!*s)
      break;
    if (n == TERM_TOKENS)
      return failure(t, 8);
    t->offset[n] = w;
    t->kind[n] = WORD;
    if (strchr("|&;><", *s)) {
      char c = *s++;
      int k = c == '|'   ? PIPE
              : c == '&' ? AND
              : c == ';' ? SEQ
              : c == '>' ? OUT
                         : IN;
      if (c == '&') {
        if (*s++ != '&')
          return failure(t, 9);
      } else if (c == '>' && *s == '>') {
        s++;
        k = APPEND;
      }
      if (c == '|' && *s == '|')
        return failure(t, 10);
      t->kind[n++] = k;
      continue;
    }
    char quote = 0;
    while (*s &&
           (quote || (!isspace((unsigned char)*s) && !strchr("|&;><", *s)))) {
      char c = *s++;
      if (c == '\\' && quote != '\'') {
        if (!*s)
          return failure(t, 11);
        c = *s++;
      } else if (c == '\'' || c == '"') {
        if (!quote) {
          quote = c;
          continue;
        }
        if (quote == c) {
          quote = 0;
          continue;
        }
      }
      if (w >= TERM_INPUT - 1)
        return failure(t, 12);
      t->job[w++] = c;
    }
    if (quote)
      return failure(t, 13);
    if (w >= TERM_INPUT)
      return failure(t, 12);
    t->job[w++] = 0;
    n++;
  }
  t->tokens = n;
  bool command = false, need = true;
  unsigned in = 0, out = 0;
  for (unsigned i = 0; i < n; i++) {
    int k = t->kind[i];
    if (k == WORD) {
      command = true;
      need = false;
    } else if (k >= OUT) {
      if (i + 1 >= n || t->kind[i + 1] != WORD)
        return failure(t, 14);
      if (k == IN) {
        if (in++)
          return failure(t, 15);
      } else if (out++)
        return failure(t, 16);
      i++;
    } else {
      if (!command || need)
        return failure(t, 17);
      command = false;
      need = true;
      in = out = 0;
    }
  }
  if (n && (!command || need))
    return failure(t, 17);
  return 0;
}
void term_init(Terminal *t, TextFS *fs, CodeRuntime *r,
               void (*date)(char *, size_t)) {
  memset(t, 0, sizeof *t);
  t->fs = fs;
  t->runtime = r;
  t->date = date;
  t->page_lines = 7;
  t->page_columns = 23;
  t->page_width = 23;
  for (int i = 0; i < 8; i++)
    if (persist_exists(TERM_SOURCE_KEY + i))
      persist_delete(TERM_SOURCE_KEY + i);
  term_put(t, "Pebbletosh Terminal\nType help for commands.\n");
}
void term_stop(Terminal *t) {
  if (t->busy) {
    term_put(t, "[Stopped]\n");
    t->input[0] = 0;
  }
  t->busy = t->waiting = t->pager = false;
  t->wait_ms = 0;
  t->remove_mask = 0;
  t->open_id = 0;
  t->graphics = t->graphics_seen = false;
  t->js_mode = 0;
  cr_stop(t->runtime);
  t->status = 130;
}
void term_confirm(Terminal *t, bool yes) {
  t->waiting = false;
  t->approved = yes;
  if (!yes)
    term_stop(t);
}
static bool incomplete(const char *s) {
  int depth = 0;
  char quote = 0;
  bool escape = false, block = false, line = false;
  for (; *s; s++) {
    char c = *s;
    if (line) {
      if (c == '\n')
        line = false;
      continue;
    }
    if (block) {
      if (c == '*' && s[1] == '/') {
        block = false;
        s++;
      }
      continue;
    }
    if (escape) {
      escape = false;
      continue;
    }
    if (quote) {
      if (c == '\\')
        escape = true;
      else if (c == quote)
        quote = 0;
      continue;
    }
    if (c == '/' && s[1] == '/') {
      line = true;
      s++;
      continue;
    }
    if (c == '/' && s[1] == '*') {
      block = true;
      s++;
      continue;
    }
    if (c == '\'' || c == '"') {
      quote = c;
      continue;
    }
    if (c == '{' || c == '(' || c == '[')
      depth++;
    if (c == '}' || c == ')' || c == ']')
      depth--;
  }
  return quote || block || depth > 0;
}
bool term_submit(Terminal *t) {
  if (t->busy)
    return false;
  size_t n = strlen(t->input);
  if (!n)
    return false;
  t->graphics = t->graphics_seen = false;
  strcpy(t->history, t->input);
  term_put(t, t->repl ? "js> " : "$ ");
  term_put(t, t->input);
  term_put(t, "\n");
  t->status = 0;
  if (t->repl && t->input[0] != ':') {
    if (!source_load(t)) {
      failure(t, 18);
      return false;
    }
    if (t->source_len + n + 1 > TF_CONTENT_MAX) {
      failure(t, 19);
      t->input[0] = 0;
      return false;
    }
    if (!t->multiline)
      t->previous_len = t->source_len;
    unsigned old_len = t->source_len;
    memcpy(work(t) + t->source_len, t->input, n);
    t->source_len += n;
    work(t)[t->source_len++] = '\n';
    work(t)[t->source_len] = 0;
    if (!source_store(t, old_len)) {
      t->source_len = old_len;
      work(t)[t->source_len] = 0;
      failure(t, 18);
      return false;
    }
    t->input[0] = 0;
    t->multiline = incomplete(work(t) + t->previous_len);
    if (t->multiline)
      return true;
    cr_continue(t->runtime, work(t) + t->previous_len,
                t->source_len - t->previous_len);
    t->js_mode = 2;
    t->busy = true;
    return true;
  }
  if (t->repl && t->input[0] == ':') {
    if (!strcmp(t->input, ":clear")) {
      t->output[0] = 0;
      t->output_len = 0;
      t->truncated = false;
      t->input[0] = 0;
      return true;
    }
    if (!strcmp(t->input, ":exit")) {
      t->repl = false;
      t->input[0] = 0;
      return true;
    }
    if (!strcmp(t->input, ":help")) {
      term_put(t, ":help :save file.js :clear :reset :exit\n");
      t->input[0] = 0;
      return true;
    }
    if (!strcmp(t->input, ":reset")) {
      if (t->source_len && !approve(t, terminal_message(20))) {
        t->busy = true;
        t->js_mode = 4;
        return true;
      }
      t->source_len = 0;
      work(t)[0] = 0;
      t->multiline = false;
      cr_start(t->runtime, "", 0);
      t->js_mode = 3;
      t->busy = true;
      t->input[0] = 0;
      return true;
    }
    if (!strncmp(t->input, ":save ", 6))
      memmove(t->input, t->input + 1, strlen(t->input));
    else {
      failure(t, 21);
      t->input[0] = 0;
      return false;
    }
  }
  const char *shell = t->history;
  if (t->repl && !strncmp(shell, ":save ", 6))
    shell++;
  if (lex(t, shell) < 0) {
    strcpy(t->input, t->history);
    return false;
  }
  if (!t->tokens) {
    t->input[0] = 0;
    return false;
  }
  t->pc = t->stage = 0;
  t->end = 0;
  t->busy = true;
  t->connected = false;
  t->work_len = 0;
  t->approved = false;
  return true;
}
static int descendant(TextFS *fs, uint32_t id, uint32_t parent) {
  for (int n = 0; id && n < TF_MAX_FILES; n++) {
    if (id == parent)
      return 1;
    const TextFile *f = tf_by_id_const(fs, id);
    if (!f)
      break;
    id = f->parent;
  }
  return 0;
}
static int remove_files(Terminal *t, int argc, char **argv) {
  uint32_t mask = t->remove_mask;
  if (!mask) {
    bool recursive = argc > 1 && !strcmp(argv[1], "-r");
    int first = recursive ? 2 : 1;
    if (argc <= first)
      return failure(t, 22);

    for (int i = first; i < argc; i++) {
      const TextFile *f = lookup(t, argv[i]);
      if (!f)
        return -1;
      if (descendant(t->fs, t->cwd, f->id))
        return failure(t, 23);
      int slot = f - t->fs->files;
      mask |= 1u << slot;
      for (int j = 0; j < TF_MAX_FILES; j++) {
        const TextFile *c = &t->fs->files[j];
        if (c->id && c->id != f->id && descendant(t->fs, c->id, f->id)) {
          if (!recursive)
            return failure(t, 24);
          mask |= 1u << j;
        }
      }
    }
    for (int i = 0; i < TF_MAX_FILES; i++)
      if (mask & (1u << i)) {
        const TextFile *f = &t->fs->files[i];
        if (f->kind == TF_PAINT && f->parent)
          for (int j = 0; j < TF_MAX_FILES; j++) {
            const TextFile *g = &t->fs->files[j];
            if (g->id && g->id != f->id && !g->parent &&
                !strcmp(f->name, g->name))
              return fs_error(t, TF_EXISTS);
          }
      }
    if (!approve(t, terminal_message(25)))
      return 1;
  }
  for (int j = 0; j < TF_MAX_FILES; j++)
    if (mask & (1u << j)) {
      TextFile *f = &t->fs->files[j];
      bool child = false;
      for (int k = 0; k < TF_MAX_FILES; k++)
        if ((mask & (1u << k)) && t->fs->files[k].parent == f->id)
          child = true;
      if (child)
        continue;
      TextFile old = *f;
      TFResult r;
      if (f->kind == TF_PAINT) {
        r = tf_move(t->fs, f->id, 0, f->revision);
        if (r == TF_OK)
          r = tf_set_trash(t->fs, f->id, f->revision, true);
      } else
        r = tf_delete_id(t->fs, f->id, f->revision);
      if (r == TF_OK)
        r = tf_save(t->fs);
      if (r != TF_OK) {
        *f = old;
        t->remove_mask = 0;
        failure(t, 27);
        return fs_error(t, r);
      }
      mask &= ~(1u << j);
      t->changed = true;
      t->remove_mask = mask;
      return mask ? 1 : 0;
    }
  t->remove_mask = 0;
  return mask ? failure(t, 28) : 0;
}
static int execute(Terminal *t, int argc, char **argv, bool piped, bool last) {
  char *w = work(t);
  int cmd = -1;
  for (unsigned i = 0; i < sizeof commands / sizeof *commands; i++)
    if (!strcmp(argv[0], commands[i]))
      cmd = i;
  if (cmd < 0)
    return failure(t, 29);
  if ((piped || !last) &&
      (cmd == CD || cmd == OPEN || cmd == MKDIR || cmd == CP || cmd == MV ||
       cmd == RM || cmd == SAVE || cmd == CLEAR || cmd == SLEEP ||
       (cmd == JS && argc == 1)))
    return failure(t, 30);
  if (cmd == HELP) {
    if (argc == 2) {
      int target = -1;
      for (unsigned i = 0; i < sizeof commands / sizeof *commands; i++)
        if (!strcmp(argv[1], commands[i]))
          target = i;
      if (target < 0)
        return failure(t, 29);
      static const uint8_t usage[] = {56, 57, 58, 59, 60, 61, 62, 63,
                                      64, 65, 66, 67, 68, 69, 70, 71,
                                      72, 73, 74, 75, 76, 77, 78};
      strcpy(w, terminal_message(usage[target]));
      strcat(w, "\n");
    } else {
      strcpy(w, "help pwd ls cd cat head tail more wc date\nsleep true false "
                "open run mkdir cp mv rm\nsave clear echo js\nQuotes, > >> < | "
                "&& ; supported.\njs: :help :save :reset :exit\n");
    }
  } else if (cmd == PWD) {
    w[0] = '/';
    if (t->cwd) {
      if (fs_error(t, tf_path(t->fs, t->cwd, w + 1)))
        return -1;
    } else
      w[1] = 0;
    strcat(w, "\n");
  } else if (cmd == LS || cmd == CD) {
    if (argc > 2)
      return failure(t, 31);
    const TextFile *f = NULL;
    char p[128];
    uint32_t id = cmd == CD && argc == 1 ? 0 : t->cwd;
    if (argc == 2) {
      if (!path(t, argv[1], p))
        return failure(t, 0);
      if (*p) {
        f = lookup(t, argv[1]);
        if (!f)
          return -1;
        id = f->id;
      } else
        id = 0;
    }
    if (cmd == CD) {
      if (f && f->kind != TF_FOLDER)
        return failure(t, 32);
      t->cwd = id;
      w[0] = 0;
    } else {
      w[0] = 0;
      for (int i = 0; i < TF_MAX_FILES; i++) {
        const TextFile *a = &t->fs->files[i];
        if (a->id && !(a->flags & TF_FLAG_TRASH) &&
            ((f && f->kind != TF_FOLDER) ? a->id == id : a->parent == id)) {
          strcat(w, a->name);
          strcat(w, a->kind == TF_FOLDER ? "/\n" : "\n");
        }
      }
    }
  } else if (cmd == CAT || cmd == HEAD || cmd == TAIL || cmd == MORE ||
             cmd == WC) {
    unsigned count = 10;
    int at = 1;
    const char *flags = "lwc";
    if ((cmd == HEAD || cmd == TAIL) && argc > 1 && !strcmp(argv[1], "-n")) {
      if (argc < 3 || !number(argv[2], &count))
        return failure(t, 33);
      at = 3;
    }
    if (cmd == WC && argc > 1 && argv[1][0] == '-') {
      flags = argv[1] + 1;
      at = 2;
      if (!*flags || strspn(flags, "lwc") != strlen(flags))
        return failure(t, 34);
    }
    if (argc > at + 1)
      return failure(t, 35);
    if (argc > at) {
      if (piped)
        return failure(t, 36);
      if (read_file(t, argv[at]))
        return -1;
    } else if (!t->input_ready && !piped)
      return failure(t, 37);
    size_t len = strlen(w);
    if (cmd == HEAD) {
      unsigned lines = 0;
      size_t end = 0;
      while (end < len && lines < count)
        if (w[end++] == '\n')
          lines++;
      w[end] = 0;
    }
    if (cmd == TAIL) {
      size_t start = len;
      unsigned lines = 0;
      if (start && w[start - 1] == '\n')
        start--;
      while (start && lines < count) {
        if (w[start - 1] == '\n')
          lines++;
        if (lines < count)
          start--;
        else
          break;
      }
      if (!count)
        start = len;
      memmove(w, w + start, len - start + 1);
    }
    if (cmd == WC) {
      unsigned lines = 0, words = 0;
      bool inword = false;
      for (size_t i = 0; i < len; i++) {
        lines += w[i] == '\n';
        bool space = isspace((unsigned char)w[i]);
        if (!space && !inword)
          words++;
        inword = !space;
      }
      char result[64];
      result[0] = 0;
      for (const char *f = "lwc"; *f; f++) {
        if (!strchr(flags, *f))
          continue;
        char b[16];
        snprintf(b, sizeof b, "%u ",
                 *f == 'l'   ? lines
                 : *f == 'w' ? words
                             : (unsigned)len);
        strcat(result, b);
      }
      strcat(result, "\n");
      strcpy(w, result);
    }
    if (cmd == MORE) {
      if (!last)
        return failure(t, 38);
      t->pager = true;
      t->page_pos = 0;
      t->work_len = strlen(w);
      term_page(t);
      return 1;
    }
  } else if (cmd == DATE) {
    if (t->date)
      t->date(w, 128);
    else
      strcpy(w, "Date unavailable\n");
  } else if (cmd == SLEEP) {
    unsigned seconds;
    if (argc != 2 || !number(argv[1], &seconds) || seconds > 3600)
      return failure(t, 39);
    t->wait_ms = seconds * 1000;
    w[0] = 0;
    if (t->wait_ms)
      return 1;
  } else if (cmd == TRUE || cmd == FALSE) {
    w[0] = 0;
    if (cmd == FALSE)
      t->status = 1;
  } else if (cmd == ECHO) {
    w[0] = 0;
    for (int i = 1; i < argc; i++) {
      if (i > 1)
        strcat(w, " ");
      strcat(w, argv[i]);
    }
    strcat(w, "\n");
  } else if (cmd == CLEAR) {
    t->output[0] = 0;
    t->output_len = 0;
    t->truncated = false;
    w[0] = 0;
  } else if (cmd == OPEN) {
    if (argc != 2)
      return failure(t, 40);
    char root_path[128];
    if (!path(t, argv[1], root_path))
      return failure(t, 0);
    if (!root_path[0])
      t->open_id = UINT32_MAX;
    else {
      const TextFile *f = lookup(t, argv[1]);
      if (!f)
        return -1;
      t->open_id = f->id;
    }
    w[0] = 0;
  } else if (cmd == MKDIR) {
    if (argc != 2)
      return failure(t, 41);
    uint32_t parent, id, old_next = t->fs->next_id;
    char name[TF_NAME_MAX + 1];
    const TextFile *f;
    if (!destination(t, argv[1], &parent, name, &f))
      return -1;
    if (f)
      return failure(t, 42);
    if (fs_error(t,
                 tf_create_node(t->fs, parent, TF_FOLDER, name, NULL, 0, &id)))
      return -1;
    if (commit_node(t, id, NULL, old_next))
      return -1;
    w[0] = 0;
  } else if (cmd == CP || cmd == MV) {
    if (argc != 3)
      return failure(t, 43);
    const TextFile *source = lookup(t, argv[1]);
    if (!source)
      return -1;
    uint32_t id = source->id, parent;
    char name[TF_NAME_MAX + 1];
    const TextFile *f;
    if (!destination(t, argv[2], &parent, name, &f))
      return -1;
    if (!name[0] || (f && f->kind == TF_FOLDER)) {
      if (f)
        parent = f->id;
      strcpy(name, source->name);
      f = NULL;
      for (int i = 0; i < TF_MAX_FILES; i++)
        if (t->fs->files[i].id && t->fs->files[i].parent == parent &&
            !strcmp(t->fs->files[i].name, name))
          f = &t->fs->files[i];
    }
    if (f)
      return failure(t, 44);
    if (cmd == CP) {
      if (source->kind == TF_FOLDER)
        return failure(t, 45);
      uint32_t created, old_next = t->fs->next_id;
      if (fs_error(t, tf_duplicate(t->fs, id, parent, name, &created)))
        return -1;
      if (commit_node(t, created, NULL, old_next))
        return -1;
    } else {
      TextFile *node = tf_by_id(t->fs, id), old = *node;
      TFResult r = tf_relocate(t->fs, id, parent, name, node->revision);
      if (r == TF_OK)
        r = tf_save(t->fs);
      if (r != TF_OK) {
        *node = old;
        return fs_error(t, r);
      }
    }
    t->changed = true;
    w[0] = 0;
  } else if (cmd == RM) {
    int r = remove_files(t, argc, argv);
    if (r)
      return r;
    w[0] = 0;
  } else if (cmd == SAVE) {
    bool output = argc == 3 && !strcmp(argv[1], "--output");
    if (argc != (output ? 3 : 2))
      return failure(t, 46);
    const char *name = argv[output ? 2 : 1];
    if (!output && !source_load(t))
      return failure(t, 18);
    const char *data = output ? t->output : work(t);
    size_t n = strlen(data);
    if (!n)
      return failure(t, 47);
    uint32_t parent;
    char base[24];
    const TextFile *f;
    if (!destination(t, name, &parent, base, &f))
      return -1;
    if (f && !approve(t, terminal_message(48)))
      return 1;
    if (write_file(t, name, data, n, false))
      return -1;
    w[0] = 0;
  } else if (cmd == JS || cmd == RUN) {
    if (cmd == JS && argc == 1) {
      if (t->source_len && !approve(t, terminal_message(49)))
        return 1;
      t->source_len = 0;
      work(t)[0] = 0;
      t->repl = true;
      cr_start(t->runtime, "", 0);
      t->js_mode = 1;
      return 1;
    }
    if (cmd == RUN) {
      if (argc != 2)
        return failure(t, 50);
      if (read_file(t, argv[1]))
        return -1;
      cr_start(t->runtime, w, strlen(w));
    } else {
      if (argc != 2)
        return failure(t, 51);
      cr_start(t->runtime, argv[1], strlen(argv[1]));
    }
    t->js_mode = 1;
    return 1;
  }
  t->work_len = strlen(w);
  return 0;
}
static int arguments(Terminal *t, unsigned begin, unsigned end, char **argv,
                     int *in, int *out, int *mode) {
  int argc = 0;
  *in = *out = -1;
  *mode = 0;
  for (unsigned i = begin; i < end; i++) {
    int k = t->kind[i];
    if (k >= OUT) {
      if (k == IN)
        *in = i + 1;
      else {
        *out = i + 1;
        *mode = k;
      }
      i++;
    } else if (k == WORD) {
      if (argc == 8)
        return failure(t, 52);
      argv[argc++] = t->job + t->offset[i];
    }
  }
  return argc;
}
static void finish(Terminal *t) {
  unsigned end = t->end;
  int out = -1, mode = 0;
  for (unsigned i = t->pc; i < end; i++)
    if (t->kind[i] == OUT || t->kind[i] == APPEND) {
      mode = t->kind[i];
      out = ++i;
    }
  if (!t->status && out >= 0) {
    if (write_file(t, t->job + t->offset[out], work(t), t->work_len,
                   mode == APPEND))
      t->status = 1;
  } else if (!t->status && t->work_len)
    term_put(t, work(t));
  t->approved = false;
  t->connected = false;
  t->input_ready = false;
  t->work_len = 0;
  if (end >= t->tokens) {
    t->busy = false;
    t->input[0] = 0;
    return;
  }
  unsigned next = end + 1;
  if (t->status && t->kind[end] == AND) {
    while (next < t->tokens) {
      while (next < t->tokens && t->kind[next] != SEQ)
        next++;
      if (next < t->tokens) {
        next++;
        break;
      }
    }
  }
  t->pc = t->stage = next;
  t->end = 0;
  if (next >= t->tokens) {
    t->busy = false;
    t->input[0] = 0;
  }
}
void term_page(Terminal *t) {
  if (!t->pager)
    return;
  char *w = work(t);
  unsigned lines = 0, column = 0;
  char piece[TERM_OUTPUT];
  size_t n = 0;
  while (t->page_pos < t->work_len && n < sizeof(piece) - 1 &&
         lines < t->page_lines) {
    char c = w[t->page_pos];
    unsigned advance = c == '\n' ? 0 : (t->measure ? t->measure(c) : 1);
    if (c != '\n' && column && column + advance > t->page_width) {
      column = 0;
      if (++lines >= t->page_lines)
        break;
    }
    piece[n++] = c;
    t->page_pos++;
    if (c == '\n') {
      lines++;
      column = 0;
    } else
      column += advance;
  }
  piece[n] = 0;
  term_put(t, piece);
  if (t->page_pos >= t->work_len) {
    t->pager = false;
    t->work_len = 0;
    t->js_mode = 5;
  }
}
void term_step(Terminal *t, unsigned elapsed) {
  if (!t->busy || t->waiting)
    return;
  if (t->js_mode == 4) {
    t->source_len = 0;
    work(t)[0] = 0;
    t->multiline = false;
    t->input[0] = 0;
    t->approved = false;
    cr_start(t->runtime, "", 0);
    t->js_mode = 3;
  }
  if (t->js_mode) {
    unsigned mode = t->js_mode;
    if (mode != 5) {
      bool running = cr_step(t->runtime);
      if (!t->graphics_seen && t->runtime->command_count) {
        t->graphics = t->graphics_seen = true;
      }
      if (t->runtime->error)
        t->graphics = false;
      if (running)
        return;
    }
    t->js_mode = 0;
    if (mode == 2 || mode == 3) {
      term_put(t, t->runtime->output);
      if (t->runtime->error && mode == 2) {
        t->source_len = t->previous_len;
        work(t)[t->source_len] = 0;
        t->status = 1;
      }
      t->busy = false;
      return;
    }
    if (mode != 5 && t->runtime->error) {
      term_put(t, t->runtime->output);
      t->status = 1;
      finish(t);
      return;
    }
    if (mode != 5) {
      strcpy(work(t), t->runtime->output);
      t->work_len = strlen(work(t));
    }
    /* Complete the asynchronous stage, then advance below. */
  } else if (t->wait_ms) {
    if (t->wait_ms > elapsed) {
      t->wait_ms -= elapsed;
      return;
    }
    t->wait_ms = 0;
    t->work_len = 0;
  } else if (t->pager) {
    return;
  } else if (t->remove_mask) {
    if (remove_files(t, 0, NULL) > 0)
      return;
    if (t->status) {
      finish(t);
      return;
    }
    t->work_len = 0;
    work(t)[0] = 0;
  } else {
    if (!t->end) {
      t->status = 0;
      t->end = t->pc;
      while (t->end < t->tokens && t->kind[t->end] != AND &&
             t->kind[t->end] != SEQ)
        t->end++;
      for (unsigned i = t->pc; i < t->end; i++)
        if (t->kind[i] == OUT || t->kind[i] == APPEND) {
          unsigned target = i + 1;
          uint32_t parent;
          char name[24];
          const TextFile *f;
          if (!destination(t, t->job + t->offset[target], &parent, name, &f)) {
            finish(t);
            return;
          }
          if (!name[0] || (f && f->kind != TF_TEXT)) {
            fs_error(t, TF_CONFLICT);
            finish(t);
            return;
          }
          if (f && t->kind[i] == OUT && !approve(t, terminal_message(53))) {
            t->end = 0;
            return;
          }
          i++;
        }
    }
    unsigned end = t->stage;
    while (end < t->end && t->kind[end] != PIPE)
      end++;
    char *argv[8];
    int in, out, mode;
    int argc = arguments(t, t->stage, end, argv, &in, &out, &mode);
    if (argc <= 0) {
      failure(t, 17);
      finish(t);
      return;
    }
    if (out >= 0 && end < t->end) {
      failure(t, 54);
      finish(t);
      return;
    }
    if (in >= 0) {
      if (t->connected) {
        failure(t, 55);
        finish(t);
        return;
      }
      if (read_file(t, t->job + t->offset[in])) {
        finish(t);
        return;
      }
      t->input_ready = true;
    }
    t->status = 0;
    int result = execute(t, argc, argv, t->connected, end == t->end);
    if (result > 0)
      return;
    if (result < 0) {
      finish(t);
      return;
    }
  }
  unsigned next = t->stage;
  while (next < t->end && t->kind[next] != PIPE)
    next++;
  if (next < t->end) {
    t->stage = next + 1;
    t->connected = true;
    t->input_ready = true;
  } else
    finish(t);
}
