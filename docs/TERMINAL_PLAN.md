# Terminal app plan

Status: implemented for the 2.6.0 release; host and native-emulator verification complete, installed successfully on the watch, and approved for release.

Add an offline Terminal window that shares Finder's actual document filesystem and the existing bounded JavaScript interpreter. It should feel like another desktop accessory in each theme and use the existing relative pointer and compact on-watch keyboard.

## First version

- Commands: `help`, `pwd`, `ls [path]`, `cd [path]`, `cat [file]`, `head [-n N] [file]`, `tail [-n N] [file]`, `more [file]`, `wc [-lwc] [file]`, `date`, `sleep <seconds>`, `true`, `false`, `open <file>`, `run <file.js>`, `mkdir <path>`, `cp <source> <destination>`, `mv <source> <destination>`, `rm [-r] <path...>`, `save <file.js>`, `save --output <file.txt>`, `clear`, `echo <text>`, and `js [expression]`. All are in first-version scope, together with `>`, `>>`, `<`, `|`, `&&` and `;`.
- Resolve relative paths, `/`, `.` and `..` against the current folder. `/` is the Documents root; `cd` without a path returns there. Absolute examples such as `/root/test.txt` refer to a user-created `root` folder, not an operating-system directory. Support quoted names containing spaces. Display useful errors for missing files, folders used as text, long commands and full buffers.
- `open` uses the same file-type dispatch as Finder: text to Note Pad, JavaScript to Code Editor, paintings to Paint. No duplicate file store or automatic overwrites.
- `run` uses the existing interpreter, parser-operation/stack limits, fresh context per run, output limits and Stop action. Switching documents must respect pending-save failures and the existing borrowed-source lifetime rules. Concurrent editor/Terminal execution is not supported.
- Return submits the command. Provide compact keyboard, Stop and Clear icons; wrapped output scrolls, and the prompt remains visible above the keyboard. History can use a small bounded list with accessible previous/next controls.
- System 3: black-and-white themes. Mac OS 9: reuse the editor palettes, with a readable default. Preserve each desktop's theme preference independently.

## File commands

| Command | Planned behavior |
| --- | --- |
| `mkdir <path>` | Create a folder under an existing parent, using Finder's folder count, depth/path and naming limits. Report missing parents; no implicit parent creation. |
| `cp <source> <destination>` | Duplicate a text file or painting into the chosen folder/name. Preserve the painting format. Reject folder copies in the first version; never silently replace an existing file. |
| `mv <source> <destination>` | Rename or move a file/folder, preserving its ID. Reject sibling collisions, moving a folder into itself/its descendants, and invalid names. |
| `rm [-r] <path...>` | Accept multiple targets. Files and empty folders work without `-r`; nonempty folders require it. Preflight the targets and confirm a summary of affected files/folders. Text files and folders are deleted; paintings move to Trash. Use Finder and its separate confirmation to permanently remove an already trashed painting. No force flag. |
| `save <file.js>` | Save the current or most recent REPL source as an editable JavaScript file shared with Code Editor. Report an empty session instead of creating a misleading blank script. Existing destinations require explicit replacement confirmation. |
| `save --output <file.txt>` | Save a snapshot of bounded terminal scrollback as a text document; make any earlier output truncation visible in the saved snapshot. |
| `clear` | Clear terminal output and reset its scroll position. Preserve the current folder, REPL variables and unsaved REPL source. |

Paths follow the same relative/absolute and quoted-name rules as the read commands. A destination naming an existing folder means copy/move into that folder using the source basename. Mutations use filesystem revisions and the existing save-failure protections; errors keep the current document/source intact. Keep Finder selection, open-file titles and active-paint identities synchronized after changes. Directory deletion must not leave the terminal's working directory pointing at a missing folder. Saving obeys the existing eight-text-file, 2,048-character and filename limits; oversize saves fail without truncating or replacing files.

## Reading and utility commands

| Command | Planned behavior |
| --- | --- |
| `head [-n N] [file]` | Show the first N lines, default 10. Accept zero; reject negative, malformed or out-of-range counts. Read standard input when the file is omitted. |
| `tail [-n N] [file]` | Show the last N lines, default 10, with the same count validation and standard-input support. Use bounded storage or a seek/re-read strategy. |
| `more [file]` | Paginate a file or standard input using the actual resized viewport and keyboard height. Show page/scroll controls; Back leaves the pager before affecting the window. |
| `wc [-lwc] [file]` | Count newline characters, whitespace-delimited words and characters. Default to all three counts; allow combined flags. Current files are ASCII, so byte and character counts coincide. Read standard input if no file is supplied. |
| `date` | Print local watch date/time, respecting the Control Panel's 12/24-hour setting. |
| `sleep <seconds>` | Wait for a bounded nonnegative duration with an app timer. Keep pointer, window controls and Stop responsive; no blocking loop. |
| `true` | Produce no output and return success. |
| `false` | Produce no output and return failure. |

`cat [file]` also accepts standard input when no file is given. With neither a file nor connected input, reading commands report that input is required rather than waiting indefinitely. Utilities that produce text may be piped or redirected without first rendering their output into visible scrollback.

## Redirection, pipes and chaining

| Syntax | Planned behavior |
| --- | --- |
| `command > path` | Write standard output to a text file. Confirm replacement of an existing destination. |
| `command >> path` | Append standard output to a text file, creating it if missing. Validate the combined size before publication. |
| `command < path` | Read standard input from a text file. |
| `left | right` | Feed left's standard output directly into right's standard input. |
| `left && right` | Run right only when left returns success. |
| `left ; right` | Run right after left finishes, regardless of left's status. An explicit user cancellation stops the remaining chain. |

- Every command has an input reader, output writer, separate error output and numeric exit status: zero succeeds, nonzero fails or is cancelled. Error messages remain visible when standard output is redirected. A pipeline returns the last command's status; an upstream execution or I/O failure must also be shown and must prevent an incomplete redirected file from being published.
- Parse quotes and escaped characters before recognizing operators, so `echo "a > b"` prints literal text. Bind redirections to their command, pipes before `&&`, and `&&` before `;`; evaluate each operator group left to right. Reject missing operands, unsupported syntax and overly long/deep chains before executing any part.
- Use bounded, incremental readers/writers and a cooperative scheduler. Do not allocate a full file or scrollback buffer for every pipeline stage. Downstream `head` finishing early closes its input cleanly; Stop cancels the whole active pipeline/chain, including a pending `sleep`, and releases staged writes.
- Redirection accepts text files only and obeys the existing 2,048-character, ASCII, naming, path and file-count limits. Stage each write/append and commit only when that command/pipeline completes successfully. Failed, cancelled or oversize writes retain the old destination. Capture input before replacing a destination that names the same file; never truncate it before reading.
- Keep the visible scrollback cap separate from pipeline/file output. A screen truncation must not silently truncate `wc`, a pipe or a saved file. `save --output` intentionally saves the bounded displayed transcript and includes its truncation notice.
- Stateful commands such as `cd`, interactive `js`, and commands opening another app or a pager are standalone or chain elements, not pipeline stages. `js <expression>` may produce piped text; `more` is allowed as the final interactive pipeline consumer. Reject invalid interactive placements clearly. In interactive REPL mode, JavaScript is parsed directly; for a one-off shell invocation containing shell operators, quote the JavaScript input, such as `js "1 + 2;"`.
- Bound source tokens, pipeline stages, chain length and total wait duration explicitly. Determine final numeric caps from the watch memory measurements rather than promising arbitrary shell-script sizes.

### Recursive and multi-target deletion

Resolve and deduplicate all requested targets before confirmation, including overlapping parent/child targets. Reject the Documents root, the current working directory and its ancestors. Traverse a bounded snapshot of the existing catalog child first, respecting file IDs and revisions. Move paintings into the root Trash before deleting their parent folders so their parent IDs remain valid. Flush pending editor/painting changes before mutation and stop on a save or filesystem failure. Multi-file deletion is not atomic: report completed and remaining targets accurately after a failure; never claim a rollback that the filesystem cannot provide.

## JavaScript REPL

- `js` enters an interactive `js>` prompt. `js <expression>` evaluates a single input and returns to the normal prompt in a fresh context.
- Keep variables and functions between inputs during an interactive session. Print expression results as well as `print(...)`/`console.log(...)` output; show errors without closing the terminal. Use the existing Elk subset and bounded execution, not browser/Node or Python semantics.
- Return evaluates a complete input. A visibly incomplete block can continue at a secondary `...>` prompt within the source-length limit. Stop interrupts execution and returns control to the prompt.
- REPL controls: `:help`, `:exit`, `:reset`, and `:save <file.js>`. `:save` is the in-session spelling of `save`; ordinary JavaScript identifiers must not collide with shell commands. `:exit` preserves accumulated source for `save` at the shell prompt. Resetting or starting a replacement session must offer a chance to save unsaved source.
- Record submitted source in a bounded script buffer, excluding prompts and printed results. Track whether an input failed and let the user discard/correct that entry before saving a runnable script. Do not silently grow history or source when the buffer is full.
- The current `cr_start` resets the interpreter on every run. Add an explicit incremental-session interface rather than pretending repeated fresh runs form a REPL. Reuse the single engine and reset parser fuel, stack accounting and output bounds for each evaluation.
- Audit engine ownership of source/string data across evaluations. Session backing storage must remain valid until all references are released; editor edits/imports and file switching must not invalidate retained values. Starting an editor Run or REPL session must end the other execution mode safely.

## Integration and memory

- Append Terminal as app ID 8 to preserve existing app IDs and saved-data compatibility. Add a distinct terminal icon in Finder Applications and the desktop app menu; keep normal close/zoom/drag/resize controls.
- User-approved menu revision: remove System Disk from this menu, retain its desktop icon, and place Terminal below Code Editor. This keeps the existing menu height and Screensaver/Exit reachable without scrolling.
- The published 2.5.2 baseline had 4,475 bytes of reported heap capacity. Share `CodeRuntime` rather than allocating another 10 KB runtime. Start with a 96-character command input, short history and roughly 512–768 bytes of scrollback. Budget REPL source storage explicitly against the 2,048-character document limit; share storage only where editor/Undo and interpreter source-lifetime guarantees remain intact. Measure the combined REPL, scrollback, keyboard and existing clipboard/Undo workload before fixing final limits.
- Budget parser tokens, pipeline state, pending timers and staged filesystem writes alongside REPL storage and scrollback. File readers, `tail` and `more` must handle full-sized documents without duplicating them per stage.
- Keep terminal commands and presentation in separate modules. Reuse filesystem lookup/path APIs and file-opening controllers; do not access persistence banks directly or alter text-editor clipboard/Undo state.
- Persist only settings that need to survive relaunch. Do not persist output/history by default or increase the document limit.

## Outside the initial scope

Recursive folder copies, wildcard/glob expansion, environment-variable expansion, command substitution, background jobs, networking, arbitrary host access, Python and a full Unix shell are outside this plan. Recursive deletion, redirection, pipes, chaining, the reading/utility commands and the JavaScript REPL are explicitly in first-version scope.

## Acceptance checks

Test path resolution and quoted names; copy/move destination rules, ID preservation and folder cycles; name collisions and file/folder limits; deletion confirmation, painting Trash and current-folder deletion; replacement confirmation and failed saves; REPL source/output saves and full buffers; `clear` preserving state; persistent REPL bindings, errors, incomplete input, reset/exit and source ownership; shared-file visibility between Terminal/Finder/editors; output/history bounds; Run/Stop and per-input engine limits; closing, switching apps and import during execution; theme changes; and keyboard/window minimum sizes. Verify the extra menu entry in both themes, including Screensaver/Exit accessibility. Measure free heap under long-output, clipboard/Undo and graphics workloads, then test touch and keyboard behavior on the physical watch before release.


Additional command/shell checks: `head`/`tail` defaults and `-n 0`, malformed counts, empty files and missing final newlines; `wc` combinations and whitespace; pagination after resize and keyboard changes; date in both time formats; `cd` with no argument; responsive/cancellable zero and long sleeps; `true`/`false` with `&&` and `;`; quoted/escaped operator characters and precedence; missing pipe/redirection operands; upstream/downstream errors and early `head` termination; text append/replace limits and failed-write retention, including same-file input/output; interactive-command placement; recursive/multi-target deletion, duplicate/overlapping targets, working-directory protection, painting Trash reparenting and partial failures. Measure the maximum supported pipeline/chain/REPL combination on the physical watch.


## Implementation choices

The bounded text pipeline uses one 2,048-byte workspace shared with the filesystem read cache, sequentially reused by filters; each supported producer fits that document limit or fails visibly. REPL source is kept in append-only private scratch persistence to avoid another resident 2 KB buffer. The editor/painting buffers, their Undo data and clipboard remain separate. Native builds use size-optimized Clang with the SDK ARM ABI and libraries. The development UI has 191 input characters, 40 tokens, 8 arguments, one-command recall and 511 displayed output bytes. More pagination includes wrapped lines, sleep timers and confirmation/pager waits do not poll unnecessarily, and recursive deletion yields after each file. The final font-size build was installed successfully on the watch and approved for release.

The local 2.6.0 build reports a 129,029-byte RAM footprint and 2,043-byte linker heap capacity; the PBW is 164,771 bytes. Use one machine-outlining pass only: repeated outlining in Clang 17 generated an invalid nested call, found and corrected during native Appearance testing. Frame-pointer omission recovers about 3 KB without changing the interpreter heap or document limits.

## Tab completion and monospaced text

Implemented command and Finder-path completion at the input end. Tab extends common prefixes and lists ambiguous matches; unique commands/files add a space and folders add `/`. Supports quoted/escaped names, current/absolute/parent paths, chaining, pipes and redirection. Completion reads the catalog without disturbing the shared content cache. In REPL mode Tab retains four-space indentation.

Terminal uses bundled Fira Mono 12 at a verified 7 px advance for all printable ASCII. Output wrapping, prompt scrolling and pager widths use the same metrics. The OFL license is included in both source and watch resources. Host completion/UI tests and native keyboard checks pass in both themes.

## Font choice in each theme dialog

Code Editor and Terminal independently remember Gothic 14 or Fira Mono, with font buttons above the palettes in both systems. Six color rows keep controls inside the 228 px screen. Existing defaults are retained on migration; the 32-byte preference wire format uses version 13 with font/size packed into its two reserved bytes. Both apps share lazily loaded Fira resources. Text wrapping, caret placement, prompt scrolling and pager measurements follow the selected font without changing text or Undo. Host tests cover preference migration/failure fallback and touch/button selection in both styles.

## Font sizes

Both theme dialogs now include a Size row. Gothic uses 14/18/24 px and Fira Mono uses 12/14/18 px, preserving the existing smallest-size defaults. Each app remembers its own size. Source rows, caret hit testing, selections, scrollbars, Terminal prompt height and paging follow the chosen font and size. Very small Terminal windows hide output rows when the larger prompt needs the space. Host tests cover all sizes in both systems, packed preference roundtrips/migration, text/Undo preservation and keyboard/minimum-window layouts; native screenshots confirm large fonts and independent persistence across restart.
