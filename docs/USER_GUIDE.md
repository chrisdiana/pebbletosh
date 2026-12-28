# User guide

Controls, built-in apps, documents, and phone transfers.

[Documentation index](README.md) · [Project overview](../README.md)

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

Code Editor adds highlighting, Run/Stop and scrollable output/errors. System 3 offers Light/Dark; Mac OS 9 offers eleven palettes: Paper, Midnight, Solarized Dark, Monokai, Forest, Amber, Dracula, Solarized Light, Gruvbox, Nord and One Dark. The palette icon opens the chooser; touch or Up/Down + Select chooses, Back cancels. Desktop modes preserve separate editor preferences. See [font and size options](TERMINAL.md#themes-and-fonts) for both Code Editor and Terminal.

The keyboard icon edits source, the terminal icon switches source/results, and the triangle runs code, becoming Stop while running. Run saves source and borrows the shared editor buffer. Editing, cut/paste/undo, clearing, loading and importing stop execution before changing that buffer. Every Run creates a fresh engine context. `print(...)` and `console.log(...)` write output. See the [JavaScript and graphics guide](JAVASCRIPT.md) for supported syntax and runtime limits. The old note migrates to `Note Pad.txt`; new stores include `Hello.js` and `Bounce.js`.

## Paint and other apps

**Paint** opens each named painting independently. Its toolbar provides pencil/eraser, brush sizes 1/2/3/5, Undo, Clear and Save. Paint starts in MOVE. Tap the canvas once, then quickly touch again and keep the second contact down: DRAW begins on that second touchdown and follows relative movement without a hold delay. Lifting always stops drawing and returns to MOVE. A quick double-tap makes one dot; an ordinary single tap or first-contact drag makes no mark. Select while pointing inside the canvas makes a single dot. Each stroke has one Undo snapshot. Start a contact with the pointer outside the canvas to reposition it without painting, even when crossing the canvas. Eraser writes white. Clear asks for confirmation and can be undone. Mac OS 9 exposes eleven inks; neutral grays use ordered dithering. System 3 displays monochrome and paints black while preserving underlying color pixels. Changing themes or saving never flattens colors.

**Calculator** provides immediate-execution arithmetic, decimals, sign and clear. Fixed-point millionths support nine integer digits and six decimal places; divide-by-zero and overflow report errors.

**Calendar** shows a Sunday-first local month and Today highlight. Previous/next change month, Today returns to the watch date, and reopening refreshes it. It has no events or reminders.

**Clock** has Time, World and Alarms tabs. Time shows an analog face, the selected 12/24-hour time format and local date. World provides UTC, New York, London, Paris, Tokyo and Sydney using bundled **IANA tzdata 2026f** transitions for **2026–2037**; outside that interval, world times show Unavailable. No network connection is needed.

Alarms supports three local-time alarms with weekday toggles, enable/disable, five-minute Snooze and Dismiss. All seven days is the daily mask (`127`; Sunday is bit 0). Delivery uses the watch's native Wakeup service to launch the app when closed. Closed-app Wakeup delivery and a real five-minute Snooze recurrence were verified in the isolated Emery emulator; physical-watch alarm acceptance remains untested. Scheduling/storage errors are shown. Startup reconciles stored alarms against the watch clock/timezone. A timezone or clock change while the app is closed cannot instantly adjust an already scheduled future UTC timestamp; reopen Pebbletosh after such a change to reconcile it.

**System 3 Control Panel** is a compact monochrome accessory with radios, a speed indicator, checkbox and pattern preview. **Mac OS 9 Control Panels** opens Appearance, Mouse and Date & Time categories with Back navigation. Appearance selects the desktop style and one of Teal Fine, Teal Coarse or Classic Blue wallpapers; Mouse selects pointer speed (1×/2×/3×), haptics and double-click timing (250/400/600 ms). System 3 keeps its two monochrome patterns independently. Mac OS 9 adds small app icons to the desktop menu. Preferences persist; windows start at default geometry on relaunch.

Control Panel includes a persistent **Time: 12 hour / 24 hour** switch. Clock, world cities and alarms use the selected display format; alarm scheduling stays unchanged.

## Offline phone import, export and backups

Keep Pebbletosh open on the watch and open Settings in the modern rePebble phone app. The local Bluetooth bridge has no hosted page. It supports full folder paths, explicit folder creation, individual `.txt`/`.js` import/export, and this app's custom `.paint` format. It does **not** read classic MacPaint files. Modern live settings APIs are required; legacy phone configuration is unsupported. Physical-phone webview acceptance remains untested.

A `.paint` file is eight header bytes (`PMPT`, version `1`, width `96`, height `64`, packed format `4`) followed by 3,072 raw packed palette bytes. Invalid headers, sizes and palette indices are rejected. Binary downloads provide an importable JSON copy fallback when a phone view cannot save directly.

JSON backup **version 2** preserves typed full paths, folders, text, base64 painting pixels and painting Trash flags. Old text-only **version 1** backups remain importable. Preferences, alarms, clipboard and Undo are excluded. Restore creates listed folders before children. Existing files require enabling replacement and confirming each item; revisions and CRC checks reject stale or damaged transfers. Restore saves one document at a time: it is **not an atomic batch**, and earlier imports remain if a later one fails.

## Screensaver

In either desktop style, choose **Screensaver** from the desktop menu, directly above **Exit**. Original pixel-art winged toasters with rounded chrome bodies, feathered wings and dithering drift alongside toast across a black screen. Any touch or button dismisses it; the dismissing contact is consumed. Animation runs only while visible and stops for focus loss, alarms or exit. It has no idle trigger or audio. This is an After Dark inspired homage, not a built-in System 3 feature; no original sprites are bundled.

## Menu icon choice

The app restores the original Apple pixel icon in the menu and About window. The circle stays available: in System 3 use **Control Panel → Icon**; in Mac OS 9 use **Control Panels → Appearance → Menu icon**. The choice applies to both desktop styles and survives relaunch. Earlier preferences default to the restored icon while retaining documents, fonts and sizes. The choice uses preference format v14; earlier preferences retain their fonts and sizes.
