# Pebbletosh 2.5.2 — third-party notices

Pebbletosh is distributed under the GNU Affero General Public License, version 3 (AGPL-3.0-only). The complete license is in [LICENSE](LICENSE). Original project contributions and the combined application are distributed under that license; separately supplied SDK components retain their own terms.

## Elk JavaScript engine

Elk 3.0.0, Copyright (c) 2013–2022 Cesanta Software Limited. All rights reserved. This copyright appears in the vendored `elk.c` and `elk.h`. The upstream `LICENSE` file separately states Copyright (c) 2013–2025 Cesanta Software Limited; that file is retained unchanged.

Upstream: <https://github.com/cesanta/elk>
Pinned commit: `71a86fa2fef146696be9ae66715bf3f91d0a5f2c`.

Upstream offers AGPL version 3 or a separate commercial license. This release uses the AGPL version 3 option. The retained notices and complete license are in `src/c/vendor/LICENSE` and `src/c/vendor/LICENSE-AGPL-3.0.txt`.

The bundled Elk source is modified. Local changes include engine-parsed statement stepping; shared parser fuel and C stack limits across recursive evaluation; bounded aborts and recursive garbage collection; host userdata; portable bounded decimal parsing and number formatting; bounded error formatting; embedded assertion handling; ARM jump intrinsics; and compiler signedness fixes. The host runtime also supplies bounded printing and graphics/animation bindings. Details, limits, and provenance are recorded in [src/c/vendor/UPSTREAM.md](src/c/vendor/UPSTREAM.md). The release source includes the modified engine, rather than requiring recipients to reconstruct patches from an upstream checkout.

## IANA Time Zone Database

Offline world-clock transitions derive from IANA tzdata **2026f**:
<https://data.iana.org/time-zones/releases/tzdata2026f.tar.gz>.
SHA-256: `01b4a91cec5167ed48c11e8ab78f2048cead78ce94b0cafcad0ae8c5a3044d3d`.

The upstream release's `LICENSE` says:

> Unless specified below, all files in the tz code and data (including
> this LICENSE file) are in the public domain.
>
> If the files date.c, newstrftime.3, and strftime.c are present, they
> contain material derived from BSD and use the BSD 3-clause license.

The application includes derived transition tables for named zones, not those three BSD-derived files or the timezone compiler. Generation inputs, supported dates, and limitations are described in [ALARM_WORLD_TIME.md](ALARM_WORLD_TIME.md).

## Palette references

Named editor palettes refer to their original theme projects, including [Dracula](https://draculatheme.com/spec), [Solarized](https://ethanschoonover.com/solarized/), [Monokai in VS Code](https://github.com/microsoft/vscode/blob/main/extensions/theme-monokai/themes/monokai-color-theme.json), [Gruvbox](https://github.com/morhetz/gruvbox/blob/master/colors/gruvbox.vim), [Nord](https://www.nordtheme.com/docs/colors-and-palettes), and [One Dark](https://github.com/atom/one-dark-syntax/blob/master/styles/colors.less). Pebbletosh adapts color values to the watch's color cube and contrast constraints. Theme names identify those palette references; they do not imply endorsement.

## Pebble SDK and system fonts

Building and running the app uses the separately supplied Pebble SDK and watch firmware. System fonts are requested through SDK font APIs; font binaries are not vendored in this source tree. The application license does not relicense the SDK, firmware, SDK libraries, or system fonts. Their applicable notices and terms remain with their respective distributions.

## Fira Mono

Fira Mono Regular is bundled from the Pebble SDK's Moddable assets, with digitized data copyright 2012–2015 The Mozilla Foundation and Telefonica S.A. It is licensed under the SIL Open Font License 1.1. See [the full font license](resources/fonts/OFL.txt) and [font source notes](resources/fonts/README.md). The watch bundle also includes the full license as a raw resource. Upstream: https://github.com/mozilla/Fira.

## Vintage interface and trademarks

The vintage desktop interface is an original recreation. No Apple ROM images, Macintosh operating-system code, or Mac OS binaries are bundled. Apple, Macintosh, Mac, Mac OS, and System names are used to identify historical interface references and remain the property of their respective owners. Pebbletosh is an independent project and is not affiliated with or endorsed by Apple or the referenced theme projects.

## No warranty

This program is distributed without any warranty, including the implied warranties of merchantability or fitness for a particular purpose, to the extent permitted by applicable law. See sections 15 and 16 of [LICENSE](LICENSE) for the complete warranty and liability terms.
