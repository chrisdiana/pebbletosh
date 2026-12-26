/* End-of-line shell completion. Filesystem reads never borrow the file cache. */
static bool completion_candidate(Terminal *t, bool command, bool folders,
                                 uint32_t parent, unsigned i, char *out) {
  if (command) {
    if (i >= sizeof commands / sizeof *commands)
      return false;
    strcpy(out, commands[i]);
  } else {
    if (i >= TF_MAX_FILES)
      return false;
    const TextFile *f = &t->fs->files[i];
    if (!f->id || f->parent != parent || (f->flags & TF_FLAG_TRASH) ||
        (folders && f->kind != TF_FOLDER))
      return false;
    strcpy(out, f->name);
    if (f->kind == TF_FOLDER)
      strcat(out, "/");
  }
  return true;
}
bool term_complete(Terminal *t) {
  if (t->busy)
    return false;
  size_t len = strlen(t->input);
  if (t->repl) {
    if (len + 4 >= TERM_INPUT)
      return false;
    strcat(t->input, "    ");
    return true;
  }
  char word[TERM_INPUT] = "";
  size_t pos = 0, start = len;
  bool command = true, redirect = false, folders = false;
  while (pos < len) {
    while (isspace((unsigned char)t->input[pos]))
      pos++;
    start = pos;
    word[0] = 0;
    if (!t->input[pos])
      break;
    char c = t->input[pos];
    if (strchr("|&;><", c)) {
      pos++;
      if (c == '&') {
        if (t->input[pos++] != '&')
          return false;
      } else if (c == '>' && t->input[pos] == '>')
        pos++;
      if (c == '<' || c == '>')
        redirect = true;
      else {
        command = true;
        redirect = folders = false;
      }
      start = pos;
      continue;
    }
    char quote = 0;
    unsigned n = 0;
    while (pos < len) {
      c = t->input[pos];
      if (!quote && (isspace((unsigned char)c) || strchr("|&;><", c)))
        break;
      pos++;
      if (c == '\\' && quote != '\'') {
        if (pos == len)
          return false;
        c = t->input[pos++];
      } else if (c == '\'' || c == '"') {
        if (!quote) { quote = c; continue; }
        if (quote == c) { quote = 0; continue; }
      }
      word[n++] = c;
    }
    word[n] = 0;
    if (pos == len)
      break;
    if (command && !redirect) {
      folders = !strcmp(word, "cd");
      command = false;
    }
    redirect = false;
  }
  if (redirect) folders = false;
  command = command && !redirect;
  uint32_t parent = t->cwd;
  size_t base = 0;
  if (!command) {
    char *slash = strrchr(word, '/');
    if (slash) {
      base = slash - word + 1;
      char dir[TF_PATH_MAX + 1], normalized[TF_PATH_MAX + 1];
      if (base > TF_PATH_MAX)
        return false;
      memcpy(dir, word, base); dir[base] = 0;
      if (!path(t, dir, normalized))
        return false;
      parent = 0;
      if (*normalized) {
        const TextFile *f;
        if (tf_lookup(t->fs, normalized, &f) != TF_OK ||
            f->kind != TF_FOLDER || (f->flags & TF_FLAG_TRASH))
          return false;
        parent = f->id;
      }
    }
  }
  char common[TF_NAME_MAX + 2], candidate[TF_NAME_MAX + 2];
  unsigned count = 0, limit = command ? sizeof commands / sizeof *commands : TF_MAX_FILES;
  size_t prefix = strlen(word + base);
  for (unsigned i = 0; i < limit; i++) {
    if (!completion_candidate(t, command, folders, parent, i, candidate) ||
        strncmp(candidate, word + base, prefix))
      continue;
    if (!count)
      strcpy(common, candidate);
    else {
      size_t n = 0;
      while (common[n] && common[n] == candidate[n]) n++;
      common[n] = 0;
    }
    count++;
  }
  if (!count)
    return false;
  bool changed = false;
  if (count == 1 || strlen(common) > prefix) {
    if (base + strlen(common) >= sizeof word)
      return false;
    strcpy(word + base, common);
    char encoded[TERM_INPUT];
    size_t n = start;
    memcpy(encoded, t->input, start);
    for (const char *p = word; *p; p++) {
      bool escape = strchr(" \\'\"|&;><", *p) != NULL;
      if (n + 1 + escape >= sizeof encoded)
        return false;
      if (escape) encoded[n++] = '\\';
      encoded[n++] = *p;
    }
    if (count == 1 && word[strlen(word) - 1] != '/') {
      if (n + 1 >= sizeof encoded)
        return false;
      encoded[n++] = ' ';
    }
    encoded[n] = 0;
    changed = strcmp(encoded, t->input) != 0;
    strcpy(t->input, encoded);
  }
  if (count > 1) {
    /* Match the original prefix even after extending the shared prefix. */
    term_put(t, "\n");
    for (unsigned i = 0; i < limit; i++)
      if (completion_candidate(t, command, folders, parent, i, candidate) &&
          !strncmp(candidate, word + base, prefix)) {
        term_put(t, candidate);
        term_put(t, "  ");
      }
    term_put(t, "\n");
  }
  return changed;
}
