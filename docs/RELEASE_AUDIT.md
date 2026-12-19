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
