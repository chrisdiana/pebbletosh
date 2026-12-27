# Public release audit

This initial public repository contains curated source, tests, documentation, release metadata, and original/store artwork for Pebbletosh 2.3.1. Local build output, emulator flash/profiles, device data, logs and diagnostic artifacts are excluded by `.gitignore`. The repository starts with a fresh history; local working directories and prior diagnostic history are not imported.

Before public upload, the exact staged content and GitHub release assets are checked with Gitleaks and a separate privacy-pattern scan. Source and PBW archives are also inspected recursively. Reports remain local and contain no published credential values. Native screenshots selected for publication use the default/example documents and synthetic artwork from the isolated release emulator.

The initial privacy scan found a local SDK home-directory path in a JavaScript debug source-map footer inside the store PBW. `tools/prepare_github.py` replaces that metadata with a portable SDK label in the GitHub download. It verifies that every other PBW entry is byte-identical to the published store bundle. This changes the whole-PBW checksum but leaves native binaries, resources, phone runtime, app identity, saved-data compatibility and embedded corresponding source unchanged. The store bundle is retained locally without alteration. Exact checksums are recorded in `releases/github-2.3.1.json` and the release assets' `SHA256SUMS.txt`.

Commits use the account's public GitHub no-reply email address. Required upstream copyright and license notices are retained. The scan results describe the reviewed snapshot; they are not a guarantee that every future change is free from sensitive data.

## Results

- Gitleaks directory scan with archive traversal: 0 secret findings.
- Separate privacy-pattern scan of candidate content and recursively expanded sanitized PBW/source archives: 0 findings after sanitization.
- Gitleaks scan of the exact staged Git content: 0 secret findings.
- Curated PNG/GIF metadata check: no local home paths or personal email metadata.
- GIF tour verified as actual native desktop → Paint → editor → Clock captures; frame 0 is the desktop.
- Local build, emulator, device and diagnostic paths are excluded from the Git index.

The initial commit and complete history are scanned again before pushing.

The initial commit and complete history scan completed with 0 Gitleaks findings before the first push. A separate check of every file in the exact Git index found 0 local-home paths, personal-mailbox addresses, credential URLs or private-key headers.

## Version 2.5.0

The current release includes full-circle branding, original winged-toaster artwork and refreshed native captures from the isolated emulator. The user-edited store description is retained. No original screensaver sprites are bundled.

Release preparation removes local SDK home-directory paths from debug source-map metadata before producing the store PBW. Native binaries, resources and phone runtime are verified unchanged. The GitHub download uses that same prepared PBW, so both services distribute identical bytes. Complete corresponding source is embedded and supplied separately.

The release snapshot, Git history and recursively expanded download archives are checked before upload; reports stay in ignored local artifacts. Public commits continue to use the GitHub no-reply address.

2.5.0 checks: Gitleaks found 0 findings in the staged changes, public download assets (including nested archives), and existing Git history. The separate privacy scan checked 344 staged files and archive entries with 0 findings. The four native tour frames match their PNG captures exactly. Store image optimization can merge nearby colors in PNG screenshots; verification permits the observed small palette error while requiring the exact new circle silhouette. The animated tour and downloaded PBW must match byte for byte.

## Version 2.5.1

The menu circle is reduced from 16 to 12 pixels and centered vertically in both themes. Native screenshots and tour frames are recaptured from the isolated emulator; marketing images show the smaller mark. About and launcher/store icon dimensions are preserved. The store description remains unchanged. Publication uses the same source-inclusive PBW for the store and GitHub, with portable SDK debug metadata. The release snapshot and downloads are scanned again before upload.

2.5.1 verification: the 25 C and 2 JavaScript suites pass; both themes were checked in the isolated native emulator. Gitleaks and the separate privacy scan found 0 findings in the release snapshot and downloads (347 files and archive entries checked). The store download, embedded corresponding source, native tour, five screenshots, banner and transparent icons were downloaded and verified after publication.

## Version 2.5.2

The restored watch launcher PNG and compiled resource pack match the original classic-computer icon release exactly. System 3 uses a monochrome line-screen gradient at menu and About sizes; both were visually checked in the isolated native emulator and the build was installed successfully on the watch. The 25 C and 2 JavaScript suites pass, including both circle sizes, palette preservation, monochrome-only pixels and light-to-dark shading. The user-edited store description is preserved and its change is explicitly authorized for publication. The updated System 3 screenshot is a native capture; the color-theme tour and marketing artwork retain their matching 12-pixel circle.

2.5.2 release scans found 0 secret or privacy-pattern findings across the staged snapshot and public downloads (350 files and archive entries). The published store PBW and embedded source match the prepared release, and the live description matches the approved local edit. Store screenshots, tour, banner and transparent icons were downloaded and verified.

## Version 2.6.0

Includes the offline Terminal, file/path completion, persistent per-app font/size controls and the closed-outline monochrome mark. The 27 C sanitizer suites and two JavaScript suites pass. Native checks cover both desktop styles, all font sizes, keyboard input, REPL/error recovery, durable files, graphics/Stop and preference persistence. The final native build was installed successfully on the watch and approved by the user. The store description is preserved exactly. Fresh selected screenshots and the desktop → Paint → editor → Clock tour use only synthetic/default material from the isolated emulator.

Clang 17 builds native ARM code with the SDK linker/libraries. Repeated machine outlining is disabled after a native return-address fault was diagnosed and fixed; final outlined helpers are checked for saved return addresses. Fira Mono source/license and all build inputs accompany the release. Publication uses one sanitized, source-inclusive PBW for both services; runtime payloads are checked against the watch-tested build.

2.6.0 release checks found zero Gitleaks findings in the exact staged snapshot, nested download archives and existing Git history. The separate recursive privacy scan found zero local-home paths, personal mailbox addresses, credential URLs, private-key headers or private network addresses. The desktop-first four-frame tour matches the native PNG captures pixel for pixel, and the System 3 menu mark matches the approved closed outline. Both distribution services use the same prepared PBW with verified embedded source.

## Version 2.6.1

Restores the historical pixel mark in the menu and About, retaining the circle as an independently saved Control Panel choice in both systems. The v14 preference record uses a reserved byte; old preferences keep fonts/sizes and default to the restored mark. Unchanged welcome and example text are now raw resources to retain working RAM. Host tests and fresh native-profile checks cover both marks/styles, persisted fallback, migrated preferences, default file creation and graphics execution. Native capture and source/privacy checks are repeated before publication; the user-edited store description remains unchanged.

The selected store screenshots now use native Note Pad and Finder captures in place of Terminal and the editor theme dialog. Note Pad contains synthetic sample prose; Finder shows the built-in Applications list. This is an artwork-only listing update, retaining the 2.6.1 download, user-edited description, desktop-first tour, System 3 view, Paint house scene, banner and icons. Uploaded replacements are downloaded and compared with their 200×228 source captures before completion.
