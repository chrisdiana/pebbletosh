# Releasing Pebbletosh

Published **2.6.1**: [Pebbletosh on the Pebble Store](https://apps.repebble.com/2741e985674d4c54a4f19550). The public PBW, embedded source and all store artwork are verified in `store/published.json`.

Pebbletosh is a native Pebble Time 2 (`emery`) watchapp in Tools & Utilities. Keep UUID `ba2f3da7-72bd-4918-88c5-c400f9df8658` for upgrades. The rename preserves files, preferences and the legacy `pebble-macintosh-backup` wire identifier.

## Local checks and artifacts

Run `python3 tests/run_tests.py`, then `pebble build`. Capture five selected actual, unframed 200×228 store views: `screenshots/emery_overview.gif`, `emery_system3.png`, `emery_paint.png`, `emery_notepad.png`, and `emery_finder.png`. Also retain the Mac OS 9 desktop and source-editor captures for GitHub and the tour. The tour starts with the desktop, then Paint, the editor and Clock, using actual native captures. Capture only in the isolated release emulator, never by resetting a user's emulator or watch.

Review the screens and artwork, then run `python3 tools/prepare_store.py`. It validates metadata/dimensions, sanitizes SDK home-directory paths in debug source-map metadata, copies the PBW, packages complete source and licensing, verifies that all runtime binary/resource entries remain unchanged, and creates `artifacts/Pebbletosh-2.6.1-store-kit.zip`. The final PBW includes corresponding source under `source/`; recipients can open the PBW as a ZIP to obtain it. See LICENSE and THIRD_PARTY_NOTICES.md.

The generated marketing artwork uses classic Macintosh-inspired pixel lettering, warm ivory, black, platinum gray and a rainbow accent. `screenshots/banner.png` is the 720×320 store banner. `screenshots/banner-social-square.png` is the 1254×1254 social image, separate from native store captures. The wide master is retained as `screenshots/banner-master.png`. Generation prompts and mechanical export settings are in `tools/marketing-prompts.json`; generated with built-in image_gen. `tools/create_store_icons.py` produces the full-circle store icons. The separate monochrome classic-computer launcher icon is retained; rebuild after changing it.

## Publishing

`tools/publish_store.py` publishes the prepared artifact using the authenticated Pebble CLI, uploads the banner through the official dashboard API, and downloads the public PBW and artwork to verify the release. This is live publication with no review queue. Run only when publication is authorized. The command does not create or change GitHub repository visibility. Publication records are saved in `store/published.json` and the release manifest.

The app source, metadata, exact PBW and full source archive are local even when no GitHub repository is configured. A public source repository is optional because corresponding source ships inside the downloadable PBW.

## Known release limits

The app is a native recreation, not a Macintosh emulator. JavaScript is a bounded embedded subset; Python and original Macintosh applications are unsupported. Native phone Settings import/export and physical-watch alarm/snooze acceptance still require physical-device checks. These are documented without claiming they passed. Calendar has no event storage. Filesystem and runtime limits are described in [the user guide](docs/USER_GUIDE.md), [JavaScript guide](docs/JAVASCRIPT.md), and [Terminal reference](docs/TERMINAL.md).

References: [Preparing a Submission](https://developer.repebble.com/guides/appstore-publishing/preparing-a-submission/) and [Publishing an App](https://developer.repebble.com/guides/appstore-publishing/publishing-an-app/).

## GitHub

Public repository: <https://github.com/chrisdiana/pebbletosh>. Use a GitHub no-reply commit email. Run `python3 tools/prepare_github.py` to generate download assets from the already-sanitized store PBW; both published PBWs must have identical checksums. Audit the curated Git index and all release assets with Gitleaks before pushing. Build output, emulator profiles and diagnostic logs are ignored. The public audit record is in `docs/RELEASE_AUDIT.md`.
