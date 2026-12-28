# Terminal

Commands, completion, fonts, the JavaScript REPL, and terminal limits.

[Documentation index](README.md) · [Project overview](../README.md)

The native Terminal window shares Finder's documents and folders and uses the watch keyboard. It is directly below Code Editor in the desktop menu; System Disk is accessed from its desktop icon instead of that menu. Existing app IDs, saved documents and preferences are preserved.

## Commands and file operations

Commands: `help [command]`, `pwd`, `ls`, `cd`, `cat`, `head`, `tail`, `more`, `wc`, `date`, `sleep`, `true`, `false`, `open`, `run`, `mkdir`, `cp`, `mv`, `rm`, `save`, `clear`, `echo` and `js`. Quotes, `>`, `>>`, `<`, `|`, `&&` and `;` are supported. Text writes are staged; existing replacement/deletion requires confirmation. Paintings go to Trash. Recursive removal yields between files and reports partial completion on failure. `/` is the Documents root, not a host OS filesystem.

## Themes and fonts

The theme dialogs for **Code Editor** and **Terminal** each offer **Gothic** and **Fira Mono** font buttons plus a **Size** row above the color palettes. Gothic supports 14, 18 and 24 px; Fira Mono supports 12, 14 and 18 px. Each app remembers its own font and size across restarts. Code Editor defaults to Gothic 14; Terminal defaults to Fira Mono 12. Both fonts work in System 3 and Mac OS 9. Source wrapping, caret placement, Terminal pagination and prompt scrolling follow the selected font's metrics; changing fonts preserves source text, selections and Undo. Note Pad and interface labels keep their existing font.

Fira Mono uses fixed advances of 7, 8 and 11 px at its three sizes. The font and its SIL Open Font License are included in the source and watch resources. The 32-byte preference record retains each app’s font and size when upgrading older versions. Earlier preferences retain their fonts and original text sizes.

## Tab completion

Press **Tab** on the watch keyboard to complete a command or a Finder path at the end of the input. A unique command/file adds a space; folders add `/`. Ambiguous matches extend the common prefix and list the choices. Completion is case-sensitive and supports absolute/relative paths, quoted or escaped names, pipes, chaining and redirection. `cd` completes folders. No command runs until Return. In the JS REPL, Tab keeps its four-space indentation behavior.

## JavaScript REPL

`js` starts a stateful REPL with `:help`, `:save file.js`, `:clear`, `:reset` and `:exit`. `js "1 + 2;"` evaluates once. REPL inputs can continue across lines; functions and variables remain available in the active session. Switching apps ends the execution session while preserving its source for `save`. The [JavaScript engine’s language and execution limits](JAVASCRIPT.md) still apply. Save source with `save name.js`, or visible terminal output with `save --output log.txt`.

## Limits and persistence

Limits: 191 input characters, 40 tokens, 8 command arguments, one previous-command recall, 511 bytes of displayed scrollback and 2,048 bytes of REPL source/file/pipeline data. The bounded pipeline workspace reuses the filesystem's invalidated read cache, not editor or painting buffers. Error output stays visible during redirection; a failed/cancelled/oversize write retains the old file. `more` pages long wrapped text; Up/Down toolbar controls scroll, Return advances a page, and Back/Stop cancels the active job. Each sleep is limited to 3,600 seconds and uses a timer rather than blocking the UI.

REPL source uses private scratch persistence keys 3500–3507, beyond document catalog/payload ranges. Only append-touched pages are written per input. Source is not included in backups or automatically restored after app relaunch. Default/example emulator documents are separate from user watch data.

The original Terminal scope and acceptance criteria are in [the plan](TERMINAL_PLAN.md). The release includes corresponding source and uses matching store/GitHub bundles.
