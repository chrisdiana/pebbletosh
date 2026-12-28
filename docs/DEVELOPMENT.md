# Development

Build requirements, verification, persistence, rendering, and historical performance measurements.

[Documentation index](README.md) · [Project overview](../README.md)

## Build and verification

Use an installed Pebble SDK with Emery support and Pebble Tool:

```sh
pebble build
pebble install --emulator emery
pebble screenshot --no-open --emulator emery
```

Build artifact: `build/*.pbw` (the SDK may use the project-directory basename). Release artifact: `releases/pebbletosh-2.6.1.pbw`. Run current host checks with:

```sh
python3 tests/run_tests.py
```

The canonical runner defaults to AddressSanitizer/UndefinedBehaviorSanitizer and Node tests; `--no-sanitize` is available. It replaces the obsolete monolithic `tests/test_app.c` command. Coverage includes actual document/editor/window controllers, transactions and legacy migration, interrupted writes, revision conflicts, actual Elk execution, world times/alarms and typed phone transfers. Screenshots are in `screenshots/`.

Physical-watch touch feel, battery use and performance still need hands-on validation. Immediate Paint dragging previously produced no stroke because it required a 400 ms hold. Version 2.2.0 draws only during the second contact of a double-tap-and-hold gesture; timed touch-event tests cover both desktop themes. White ink and eraser still write white.

Window close and zoom boxes follow the desktop theme: light gray with bevels in Mac OS 9, white with black outlines in System 3.

Visual references: [System 3 Control Panel](https://applemuseum.bott.org/sections/images/screenshots/system3/controlpanel.gif) and [Mac OS 9 desktop](https://guidebookgallery.org/screenshots/macos90/) ([reference screenshot](https://guidebookgallery.org/pics/gui/desktop/empty/macos90-1-1.png)). Classic Blue is a solid muted blue-purple background sampled at RGB (99, 99, 156), displayed as the nearest Pebble palette color, RGB (85, 85, 170). The wallpaper has no logos or waves; desktop file icons and Mac OS 9 desktop-menu icons remain. No wallpaper bitmap is stored. Double-tap recognition uses AppTimer windows so watch wall-clock changes cannot break tap timing.

## Native compiler and current footprint

Native build now requires Clang (tested with 17) alongside the Pebble SDK's ARM libraries/linker. `pebble build` selects Clang with `-Oz`, frame-pointer omission, ARM EABI short enums, and the SDK's normal position-independent ABI. `tools/no_unwind.ld` discards unused EHABI records; explicit bounded `setjmp`/`longjmp` remains intact. `PEBBLETOSH_CC=gcc pebble build` is available for comparison but currently exceeds the 128 KiB target. Run `python3 tools/build_terminal_messages.py` after editing the indexed resource strings. Repeated machine outlining is disabled: Clang 17 generated a nested helper call without preserving its return address, exposed by native Appearance-panel testing. Full host tests remain compiler-independent.

The 2.6.1 build occupies 129,053 bytes of the 128 KiB application RAM budget, leaving 2,019 bytes of linker heap capacity. Its native build bundle is 165,719 bytes before source packaging. Both icon choices, persistence and resource-loaded examples were verified in a fresh native emulator; the preceding 2.6.0 font-size build was also installed on the watch. The physical-phone import/export and alarm acceptance checks described in the [user guide](USER_GUIDE.md) remain outstanding.

## Persistence and migration

Documents use two checksummed catalog snapshots and four payload slots per node, preserving durable snapshots while edits/uploads are staged. The reserved document budget is approximately **200 KB**, below the firmware's **1 MB** allowance. Save failures retain current text/painting and leave a valid durable snapshot available; unreadable stores are protected from automatic recreation.

Legacy application saves **v1–v8** and the old flat text store migrate without erasing source banks. The old painting imports once as `Painting.paint`, including its Trash state. Preferences now use format **v14**, retaining older font choices and original text sizes on migration. Documents/preferences save after idle, on close and at exit; retry failed saves before exiting.

Release captures use a separate fresh emulator persistence profile. Keep development profiles and device files outside source archives.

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

## Menu marks and branding

The optional Pebbletosh circle uses continuous horizontal stripes that become denser toward the bottom in System 3, or six horizontal green, yellow, coral, red, purple and blue bands in Mac OS 9. The menu and About dialog default to the restored Apple pixel icon; Circle is selectable in Control Panel. Store branding retains the circle option. The watch app list uses the original monochrome classic-computer launcher icon. The menu uses a 12-pixel circle centered in the 18-pixel bar; About retains its 16-pixel circle. Coral uses the nearest supported watch color, RGB (255, 170, 170). The application UUID and saved data remain unchanged.

To retain working memory, unchanged built-in welcome text and the Hello/Bounce examples are loaded from raw app resources when needed. Existing user files are preserved.
