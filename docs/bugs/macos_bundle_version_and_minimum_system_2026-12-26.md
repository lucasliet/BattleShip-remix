# macOS app reported version 0.0.0 and accepted systems it cannot run on (2026-12-26)

**Symptoms:** Get Info in Finder showed version `0.0.0` for every fork release. `Info.plist` declared macOS 11 as the minimum, but the
executable needs macOS 15, so an older system would try to start the app instead of telling the user that it needs a newer macOS.

**Root cause:** `scripts/package-macos.sh` accepted only numeric tags such as `v1.4`; the fork's tags have a suffix (`v2.0.1-port.18`)
and fell back to `0.0.0`. The minimum system was the fixed text `11.0`, while the compiler takes the real one from the SDK or the
deployment target.

**Fix:**

- `CFBundleShortVersionString`, the version Finder shows, keeps the suffix (`2.0.1-port.18`). `CFBundleVersion` has only the numbers
  (`2.0.1`). Numeric tags give the same values as before.
- `scripts/macos/min-system-version.sh` reads the minimum version of every Mach-O file in the app and prints the highest, because a bundled
  dylib can need a newer macOS than the executable. Both packaging scripts write it to `LSMinimumSystemVersion`; `package-macos.sh` now
  makes `Info.plist` after the dylibs are bundled.

The in-game updater is not affected: it compares the version compiled into the executable.

**Checks:** `uv run --no-project python tests/test_macos_min_system_version.py`. On a Mac, the helper gives 15.0 for the published port.17 and
port.18 apps. `package-macos.sh` ran with the published port.18 executables in place of the compile step: the tags `v2.0.1-port.18`,
`v2.0.1-port.19-rc.1`, `v1.4` and `dev` gave the expected versions, the signature was valid, and a VS match ran from the new app. A bundle with
a Homebrew SDL3 built for macOS 27.2 correctly declared 27.2.

**Not checked:** the message on a macOS older than 15, and `package-remix-contained.sh` from start to end (only its syntax).
