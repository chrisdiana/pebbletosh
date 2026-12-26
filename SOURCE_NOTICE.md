# Pebbletosh 2.6.0 — corresponding source

Pebbletosh 2.6.0 is released under the GNU Affero General Public License, version 3. The complete license is supplied in [LICENSE](LICENSE); third-party attribution and modifications are described in [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).

The release supplies its corresponding source as a source archive alongside the watch-app binary. The archive is identified as **Pebbletosh 2.6.0 source** and should be retained with this notice when redistributing the binary. The public source repository is <https://github.com/chrisdiana/pebbletosh>. The source is the preferred editable form, including the modified Elk engine, application code, resources, build definitions, phone configuration page, tests, and release notices. It contains no private signing credentials or device profiles. The release packager must include those source files, rather than substituting an upstream-only Elk archive or only a compiled `.pbw`.

## Build

Extract the source archive and work in its project directory. Use an installed Pebble SDK with Emery support and Pebble Tool. Clang 17 (or a compatible Clang) is required alongside SDK 4.44's ARM libraries and linker. The installed Emery SDK interface is used; select an SDK providing the required Emery APIs.

```sh
pebble build
```

The build definition is [wscript](wscript), and application metadata is [package.json](package.json). The resulting watch-app bundle is written under `build/`; the SDK may use the project-directory basename. The release bundle is named `pebbletosh-2.6.0.pbw`. The bundled offline phone page requires no hosted page or network service. The SDK is an external build prerequisite and is not included or relicensed by this source archive.

## Verify

With a C99 compiler, Python 3, and Node.js installed:

```sh
python3 tests/run_tests.py
```

The default run enables AddressSanitizer and UndefinedBehaviorSanitizer for the C tests and runs the phone JavaScript tests. `--no-sanitize` is available where the compiler does not support those sanitizers. The tests use local storage and device mocks; they do not require a watch or phone account. Actual device/emulator validation remains separate from host tests.

## Source and redistribution

Recipients may inspect, modify, build, and redistribute the covered source under the accompanying AGPL version 3 terms. Keep copyright notices, license text, notices identifying modifications, and the corresponding source with distributions as required by that license. If a modified version supports remote network interaction, the AGPL's corresponding-source provisions apply as described in section 13. This notice does not replace the license text or assert that SDK components are covered by the application's license.

The program is supplied without warranty; see [LICENSE](LICENSE), especially sections 15 and 16.
