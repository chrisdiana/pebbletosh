# Pebbletosh

![Pebbletosh: a classic desktop on your wrist](screenshots/banner.png)

[Get Pebbletosh on the Pebble Store](https://apps.repebble.com/2741e985674d4c54a4f19550) · Release **2.6.1** for Pebble Time 2. The app download includes the complete source archive under `source/`.
Version **2.6.1**. A standalone System 3 / Mac OS 9 inspired desktop for Pebble Time 2 (`emery`, 200 × 228), written in native C. Documents and JavaScript work offline without a ROM or original Macintosh software. The app was previously named Macintosh; the existing UUID, saved documents and backup-format identifier remain compatible.
Version 2.6.1 restores the Apple menu/About icon and keeps the circle as a saved Control Panel option. Existing files, fonts and sizes remain compatible; built-in sample text is resource-backed to preserve working memory.

## Controls

- Swipe to move the pointer as a relative trackpad; lift and reposition your finger without moving it. Tap clicks; double-tap opens Finder items.
- Hold still for **400 ms**, then move, to drag a title bar, resize using the bottom-right grip. In Paint, tap once, then quickly touch again and keep that second contact down while drawing. Lifting returns to MOVE.
- Tap a title bar once, then press again and drag immediately; lifting drops the window. A second press released without dragging zooms/restores it. Double-tap the bottom-right grip to start resizing across finger lifts; double-tap anywhere or press Back to stop. The second touch may stay down and drag immediately, or be lifted before the next swipe. An active grip is highlighted. Hold-drag resizing also remains available. Title-bar buttons close or toggle zoom. Click an exposed window to raise it. Scrollbars follow actual wrapped text lines and visible rows; resizing and showing the keyboard update their range.
- Up/Down cycle controls; Select activates the target. Back dismisses an overlay or closes the front window; on the desktop it opens the app menu. Long Back exits through the watch system.
- Wake the watch with a button before touch if its interaction session is inactive. System touch settings are respected.

## Documents and Finder

Documents supports **8 text files × 2,048 ASCII characters**, **8 nested folders**, and **4 named paintings**. Paintings are **96 × 64 pixels**, packed into 3,072 palette bytes. Paintings in Trash still count toward the four-painting limit. Names support 23 printable ASCII characters; full paths support 127. Text extensions are lowercase `.txt` or `.js`; paintings use `.paint`. Sibling names must be unique; different folders may contain the same basename.

System Disk contains Applications and Documents. Double-click a folder to enter it; use the parent arrow to leave. Applications and document types have distinct native icons. `.txt` opens Note Pad, `.js` Code Editor, and `.paint` Paint. **Open as code** also opens any selected text file in Code Editor.

**File** shows commands for the front app, with at most ten rows. **New…** offers Text, JavaScript, Folder, Painting, and Graphics example. Rename, Duplicate, Move to folder, Delete, Restore from Trash, and Save painting as operate on stable identities. Move rejects folder cycles and sibling collisions. Duplicate copies text or painting pixels into a new document; it does not copy folder trees. Save As creates another painting without replacing its source. Delete permanently removes text and empty folders; paintings first move to Trash, where they can be restored or permanently deleted. Nothing silently replaces another document.

## Note Pad and Code Editor

Both editors share the active document and editing buffer. Opening another document first saves pending edits. Save/revision failures keep the current buffer and block switching or window close; retry Save before leaving.

The compact keyboard supports accurate insertion, wrapping, scrolling and a real Tab displayed as four spaces. **123 → More → ABC** cycles symbol pages, including JavaScript punctuation. Filenames disable Tab. In **Edit**, choose **Select range**, then click its other end; **Select all**, **Cut**, **Copy**, **Paste**, and **Undo** are also available. Both editors share a 2,048-character clipboard and one level of Undo. Clipboard and Undo do not survive app restarts.

Code Editor adds highlighting, Run/Stop and scrollable output/errors. System 3 offers Light/Dark; Mac OS 9 offers eleven palettes: Paper, Midnight, Solarized Dark, Monokai, Forest, Amber, Dracula, Solarized Light, Gruvbox, Nord and One Dark. The palette icon opens the chooser; touch or Up/Down + Select chooses, Back cancels. Desktop modes preserve separate editor preferences.

The keyboard icon edits source, the terminal icon switches source/results, and the triangle runs code, becoming Stop while running. Run saves source and borrows the shared editor buffer. Editing, cut/paste/undo, clearing, loading and importing stop execution before changing that buffer. Every Run creates a fresh engine context. `print(...)` and `console.log(...)` write output. The old note migrates to `Note Pad.txt`; new stores include `Hello.js` and `Bounce.js`.

### JavaScript and graphics

The embedded [Cesanta Elk 3.0 engine](https://github.com/cesanta/elk) supports a small ES6 subset: `let`, function expressions, objects, `if/else`, `for`, strict equality, arithmetic and strings. End statements with semicolons. Arrays, `while`, `var`, `const`, classes, exceptions, browser/Node APIs and Python are unsupported. Declare object properties before assigning them.

```js
let total = 0;
for (let i = 1; i <= 5; i++) { total += i; }
console.log('Total:', total);
```

Each run has an **8 KB engine heap**, **5,000 parser operations per top-level statement**, a **2,800-byte embedded evaluator stack allowance**, and **1,023 output bytes** with a truncation notice. One bounded statement runs per timer tick; over-budget statements fail rather than hang. Stop prevents later statements. Every Run starts a fresh context; scripts have no host file or network access.

**New… → Graphics example** opens existing `Bounce.js` unchanged, or creates the editable example if a text slot is free. Run it to animate an offline bouncing ball. `gfx.clear(color=0)`, `gfx.rect(x,y,w,h,color=1)`, `gfx.circle(x,y,r,color=1)`, `gfx.line(x1,y1,x2,y2,color=1)` and `gfx.text(x,y,text,color=1)` draw into a clipped **128 × 96** canvas. Coordinates are bounded to −256…256; sizes/radii to 0…256. Up to **32 commands** are retained, including Clear; clear each frame to replace the scene. `let frame = function() { ... }; gfx.start();` animates around ten frames per second; `gfx.stop()` ends it. Stop keeps the final scene. Editing, changing apps/files or leaving the watchapp cancels animation. Errors replace the scene with their message.

Graphics use Paint's indices: 0 white, 1 black, 2–4 grays, 5 red, 6 orange, 7 yellow, 8 green, 9 blue, 10 purple. The small graphics font supports uppercase-displayed letters, digits, spaces, period, colon and hyphen, up to 23 characters per command; other characters display `?`.

Control Panel includes a persistent **Time: 12 hour / 24 hour** switch. Clock, world cities and alarms use the selected display format; alarm scheduling stays unchanged.

## Paint and other apps

**Paint** opens each named painting independently. Its toolbar provides pencil/eraser, brush sizes 1/2/3/5, Undo, Clear and Save. Paint starts in MOVE. Tap the canvas once, then quickly touch again and keep the second contact down: DRAW begins on that second touchdown and follows relative movement without a hold delay. Lifting always stops drawing and returns to MOVE. A quick double-tap makes one dot; an ordinary single tap or first-contact drag makes no mark. Select while pointing inside the canvas makes a single dot. Each stroke has one Undo snapshot. Start a contact with the pointer outside the canvas to reposition it without painting, even when crossing the canvas. Eraser writes white. Clear asks for confirmation and can be undone. Mac OS 9 exposes eleven inks; neutral grays use ordered dithering. System 3 displays monochrome and paints black while preserving underlying color pixels. Changing themes or saving never flattens colors.

**Calculator** provides immediate-execution arithmetic, decimals, sign and clear. Fixed-point millionths support nine integer digits and six decimal places; divide-by-zero and overflow report errors.

**Calendar** shows a Sunday-first local month and Today highlight. Previous/next change month, Today returns to the watch date, and reopening refreshes it. It has no events or reminders.

**Clock** has Time, World and Alarms tabs. Time shows an analog face, the selected 12/24-hour time format and local date. World provides UTC, New York, London, Paris, Tokyo and Sydney using bundled **IANA tzdata 2026f** transitions for **2026–2037**; outside that interval, world times show Unavailable. No network connection is needed.

Alarms supports three local-time alarms with weekday toggles, enable/disable, five-minute Snooze and Dismiss. All seven days is the daily mask (`127`; Sunday is bit 0). Delivery uses the watch's native Wakeup service to launch the app when closed. Closed-app Wakeup delivery and a real five-minute Snooze recurrence were verified in the isolated Emery emulator; physical-watch alarm acceptance remains untested. Scheduling/storage errors are shown. Startup reconciles stored alarms against the watch clock/timezone. A timezone or clock change while the app is closed cannot instantly adjust an already scheduled future UTC timestamp; reopen Pebbletosh after such a change to reconcile it.

**System 3 Control Panel** is a compact monochrome accessory with radios, a speed indicator, checkbox and pattern preview. **Mac OS 9 Control Panels** opens Appearance, Mouse and Date & Time categories with Back navigation. Appearance selects the desktop style and one of Teal Fine, Teal Coarse or Classic Blue wallpapers; Mouse selects pointer speed (1×/2×/3×), haptics and double-click timing (250/400/600 ms). System 3 keeps its two monochrome patterns independently. Mac OS 9 adds small app icons to the desktop menu. Preferences persist; windows start at default geometry on relaunch.

## Offline phone import, export and backups

Keep Pebbletosh open on the watch and open Settings in the modern rePebble phone app. The local Bluetooth bridge has no hosted page. It supports full folder paths, explicit folder creation, individual `.txt`/`.js` import/export, and this app's custom `.paint` format. It does **not** read classic MacPaint files. Modern live settings APIs are required; legacy phone configuration is unsupported. Physical-phone webview acceptance remains untested.

A `.paint` file is eight header bytes (`PMPT`, version `1`, width `96`, height `64`, packed format `4`) followed by 3,072 raw packed palette bytes. Invalid headers, sizes and palette indices are rejected. Binary downloads provide an importable JSON copy fallback when a phone view cannot save directly.

JSON backup **version 2** preserves typed full paths, folders, text, base64 painting pixels and painting Trash flags. Old text-only **version 1** backups remain importable. Preferences, alarms, clipboard and Undo are excluded. Restore creates listed folders before children. Existing files require enabling replacement and confirming each item; revisions and CRC checks reject stale or damaged transfers. Restore saves one document at a time: it is **not an atomic batch**, and earlier imports remain if a later one fails.

## Persistence and migration

Documents use two checksummed catalog snapshots and four payload slots per node, preserving durable snapshots while edits/uploads are staged. The reserved document budget is approximately **200 KB**, below the firmware's **1 MB** allowance. Save failures retain current text/painting and leave a valid durable snapshot available; unreadable stores are protected from automatic recreation.

Legacy application saves **v1–v8** and the old flat text store migrate without erasing source banks. The old painting imports once as `Painting.paint`, including its Trash state. Preferences now use format **v14**, retaining older font choices and original text sizes on migration. Documents/preferences save after idle, on close and at exit; retry failed saves before exiting.

Release captures use a separate fresh emulator persistence profile. Keep development profiles and device files outside source archives.

## Build and verification

Use an installed Pebble SDK with Emery support and Pebble Tool:

```sh
pebble build
pebble install --emulator emery
pebble screenshot --no-open --emulator emery
```

Build artifact: `build/*.pbw` (the SDK may use the project-directory basename). Release artifact: `releases/pebbletosh-2.3.0.pbw`. Run current host checks with:

```sh
python3 tests/run_tests.py
```

The canonical runner defaults to AddressSanitizer/UndefinedBehaviorSanitizer and Node tests; `--no-sanitize` is available. It replaces the obsolete monolithic `tests/test_app.c` command. Coverage includes actual document/editor/window controllers, transactions and legacy migration, interrupted writes, revision conflicts, actual Elk execution, world times/alarms and typed phone transfers. Screenshots are in `screenshots/`.

Physical-watch touch feel, battery use and performance still need hands-on validation. Immediate Paint dragging previously produced no stroke because it required a 400 ms hold. Version 2.2.0 draws only during the second contact of a double-tap-and-hold gesture; timed touch-event tests cover both desktop themes. White ink and eraser still write white.

Window close and zoom boxes follow the desktop theme: light gray with bevels in Mac OS 9, white with black outlines in System 3.

Visual references: [System 3 Control Panel](https://applemuseum.bott.org/sections/images/screenshots/system3/controlpanel.gif) and [Mac OS 9 desktop](https://guidebookgallery.org/screenshots/macos90/) ([reference screenshot](https://guidebookgallery.org/pics/gui/desktop/empty/macos90-1-1.png)). Classic Blue is a solid muted blue-purple background sampled at RGB (99, 99, 156), displayed as the nearest Pebble palette color, RGB (85, 85, 170). The wallpaper has no logos or waves; desktop file icons and Mac OS 9 desktop-menu icons remain. No wallpaper bitmap is stored. Double-tap recognition uses AppTimer windows so watch wall-clock changes cannot break tap timing.

## Version 2.2 optimization measurements

The Emery build checkpoint uses the same SDK optimization settings as v2.1.2; LTO remains disabled. Text, painting, filesystem, JavaScript heap and graphics limits are preserved.

| Measurement | v2.1.2 | v2.2.0 | Change |
| --- | ---: | ---: | ---: |
| App RAM footprint | 126,381 B | 123,977 B | −2,404 B |
| Zero-initialized globals (BSS) | 31,720 B | 28,664 B | −3,056 B |
| SDK-reported free RAM | 4,691 B | 7,095 B | +2,404 B |
| Installable PBW | 143,777 B | 144,429 B | +652 B |

The source-buffer copy was removed with stop-before-mutation coverage. Syntax roles use a 1,036-byte packed cache on ARM, with explicit source generations for invalidation. Pointer movement, scrolling and editor theme changes reuse highlighting when source is unchanged.

Measured rendering work:

- Paint image fills drop from 6,144 to **1** for blank images and **11** for the sparse test image. Random-image fixtures use 3,444 color fills or 1,446 monochrome fills; the worst case remains 6,144. Raster tests preserve every pixel across all inks, grayscale dithering, monochrome mapping and four canvas scales.
- Twenty-one unchanged source draws require **one** lex pass. A source mutation requires one new pass.
- The six-window test stack draws **two** visible windows. A maximized top window draws once and skips wallpaper/desktop icons. Exposed window edges and shadows remain drawn.

These are deterministic operation counts, not measured watch frame rates. All 22 C sanitizer suites and two JavaScript suites pass, including borrowed-source edits/imports, long-running JavaScript functions, cache invalidation and 1,000 randomized window-occlusion raster comparisons. The PBW grows by 652 bytes for the rendering/cache helpers while the RAM footprint falls by 2,404 bytes.

## License and source

Pebbletosh is released under [GNU AGPL version 3](LICENSE). Corresponding editable source accompanies the release; see [SOURCE_NOTICE.md](SOURCE_NOTICE.md) for build and redistribution details and [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md) for Elk, time-zone data and SDK/font attribution. The original backup identifier `pebble-macintosh-backup` is retained for compatibility.

## GitHub releases

[GitHub releases](https://github.com/chrisdiana/pebbletosh/releases) include an installable PBW, complete corresponding source, checksums, a store banner and a square social image. The store and GitHub PBWs use portable debug source-map metadata and match byte for byte. See [release audit](docs/RELEASE_AUDIT.md) and [GitHub artifact record](releases/github-2.6.1.json). Build output, emulator profiles, phone/watch data and local diagnostics stay outside Git history.

The [square social image](screenshots/banner-social-square.png) is 1254 × 1254. The [store banner](screenshots/banner.png) is 720 × 320.

The [native store tour](screenshots/emery_overview.gif) starts on the desktop, then shows Paint, the editor and Clock.

## Screensaver

In either desktop style, choose **Screensaver** from the desktop menu, directly above **Exit**. Original pixel-art winged toasters with rounded chrome bodies, feathered wings and dithering drift alongside toast across a black screen. Any touch or button dismisses it; the dismissing contact is consumed. Animation runs only while visible and stops for focus loss, alarms or exit. It has no idle trigger or audio. This is an After Dark inspired homage, not a built-in System 3 feature; no original sprites are bundled.

## Menu marks and branding

The optional Pebbletosh circle uses continuous horizontal stripes that become denser toward the bottom in System 3, or six horizontal green, yellow, coral, red, purple and blue bands in Mac OS 9. The menu and About dialog default to the restored Apple pixel icon; Circle is selectable in Control Panel. Store branding retains the circle option. The watch app list uses the original monochrome classic-computer launcher icon. The menu uses a 12-pixel circle centered in the 18-pixel bar; About retains its 16-pixel circle. Coral uses the nearest supported watch color, RGB (255, 170, 170). The application UUID and saved data remain unchanged.


## Terminal

The native Terminal window shares Finder's documents and folders and uses the watch keyboard. It is directly below Code Editor in the desktop menu; System Disk is accessed from its desktop icon instead of that menu. Existing app IDs, saved documents and preferences are preserved.

Commands: `help [command]`, `pwd`, `ls`, `cd`, `cat`, `head`, `tail`, `more`, `wc`, `date`, `sleep`, `true`, `false`, `open`, `run`, `mkdir`, `cp`, `mv`, `rm`, `save`, `clear`, `echo` and `js`. Quotes, `>`, `>>`, `<`, `|`, `&&` and `;` are supported. Text writes are staged; existing replacement/deletion requires confirmation. Paintings go to Trash. Recursive removal yields between files and reports partial completion on failure. `/` is the Documents root, not a host OS filesystem.

The theme dialogs for **Code Editor** and **Terminal** each offer **Gothic** and **Fira Mono** font buttons plus a **Size** row above the color palettes. Gothic supports 14, 18 and 24 px; Fira Mono supports 12, 14 and 18 px. Each app remembers its own font and size across restarts. Code Editor defaults to Gothic 14; Terminal defaults to Fira Mono 12. Both fonts work in System 3 and Mac OS 9. Source wrapping, caret placement, Terminal pagination and prompt scrolling follow the selected font's metrics; changing fonts preserves source text, selections and Undo. Note Pad and interface labels keep their existing font.

Fira Mono uses fixed advances of 7, 8 and 11 px at its three sizes. The font and its SIL Open Font License are included in the source and watch resources. The 32-byte preference record upgrades older versions with the original defaults and packs each app’s font and size into the existing 32-byte version 13 record. Earlier preferences retain their fonts and original text sizes.

Press **Tab** on the watch keyboard to complete a command or a Finder path at the end of the input. A unique command/file adds a space; folders add `/`. Ambiguous matches extend the common prefix and list the choices. Completion is case-sensitive and supports absolute/relative paths, quoted or escaped names, pipes, chaining and redirection. `cd` completes folders. No command runs until Return. In the JS REPL, Tab keeps its four-space indentation behavior.

`js` starts a stateful REPL with `:help`, `:save file.js`, `:clear`, `:reset` and `:exit`. `js "1 + 2;"` evaluates once. REPL inputs can continue across lines; functions and variables remain available in the active session. Switching apps ends the execution session while preserving its source for `save`. Existing Elk language, operation, stack, heap and output limits still apply. Save source with `save name.js`, or visible terminal output with `save --output log.txt`.

Limits: 191 input characters, 40 tokens, 8 command arguments, one previous-command recall, 511 bytes of displayed scrollback and 2,048 bytes of REPL source/file/pipeline data. The bounded pipeline workspace reuses the filesystem's invalidated read cache, not editor or painting buffers. Error output stays visible during redirection; a failed/cancelled/oversize write retains the old file. `more` pages long wrapped text; Up/Down toolbar controls scroll, Return advances a page, and Back/Stop cancels the active job. Each sleep is limited to 3,600 seconds and uses a timer rather than blocking the UI.

REPL source uses private scratch persistence keys 3500–3507, beyond document catalog/payload ranges. Only append-touched pages are written per input. Source is not included in backups or automatically restored after app relaunch. Default/example emulator documents are separate from user watch data.

Native build now requires Clang (tested with 17) alongside the Pebble SDK's ARM libraries/linker. `pebble build` selects Clang with `-Oz`, frame-pointer omission, ARM EABI short enums, and the SDK's normal position-independent ABI. `tools/no_unwind.ld` discards unused EHABI records; explicit bounded `setjmp`/`longjmp` remains intact. `PEBBLETOSH_CC=gcc pebble build` is available for comparison but currently exceeds the 128 KiB target. Run `python3 tools/build_terminal_messages.py` after editing the indexed resource strings. Repeated machine outlining is disabled: Clang 17 generated a nested helper call without preserving its return address, exposed by native Appearance-panel testing. Full host tests remain compiler-independent.

The 2.6.1 build occupies 129,053 bytes of the 128 KiB application RAM budget, leaving 2,019 bytes of linker heap capacity. Its native build bundle is 165,719 bytes before source packaging. Both icon choices, persistence and resource-loaded examples were verified in a fresh native emulator; the preceding 2.6.0 font-size build was also installed on the watch. The separate phone import/export and alarm acceptance checks above remain outstanding.

The original Terminal scope and acceptance criteria are in [the plan](docs/TERMINAL_PLAN.md). The release includes corresponding source and uses matching store/GitHub bundles.

## Menu icon choice

The app restores the original Apple pixel icon in the menu and About window. The circle stays available: in System 3 use **Control Panel → Icon**; in Mac OS 9 use **Control Panels → Appearance → Menu icon**. The choice applies to both desktop styles and survives relaunch. Earlier preferences default to the restored icon while retaining documents, fonts and sizes. The choice uses preference format v14; earlier preferences retain their fonts and sizes.

To retain working memory, unchanged built-in welcome text and the Hello/Bounce examples are loaded from raw app resources when needed. Existing user files are preserved.
