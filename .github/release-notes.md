## Highlights

- **Remix settings come back after restarting the game.** Once "Skip Results Screen" had been saved, or a profile
  loaded, the gameplay, music, stage and Pokemon settings were forgotten on the next launch (Player Panel, Modes and
  Training were not affected). Settings you saved in earlier sessions may come back on now: check them once.
- **Special Zoom (BETA) no longer crashes when it is switched on during a match.** Turning it on now takes effect in the
  next match; turning it off lets the current zoom finish (issue #40).
- **One-click setup in RecompLauncher.** The launcher asks for your ROM, extracts the game data, backs up your save and
  installs the updates. The save, settings and mods now live in the launcher's folder for the game (`recompdata`). If you
  already played through the launcher, copy your old `ssb64_save.bin`, `BattleShip.cfg.json` and `mods/` there: see
  "RecompLauncher" in the README.
- **The macOS app shows its real version in Finder** instead of 0.0.0, and says that it needs macOS 15 or later. Before, an
  older system tried to open it and failed.
- **Portable mode on Linux.** Create a `BattleShip-Remix-data` folder next to the AppImage, or start it with
  `--data-dir <folder>`, and the save, settings, logs, texture packs and mods stay there. Without them nothing changes. See
  "Portable mode" in the README (issue #27).
- **C mods load in the Linux AppImage.** Mods in the folder that **Open Mods Folder** opens were ignored.
- **Training uses the fighter you pick.** A character, costume, type or percent set in the Training menu (Z on the pause)
  replaced your choice in every later Training, even after closing the game. They now last until you leave Training, as in
  Smash Remix (issue #35).
- **Linux data folder precedence.** RecompLauncher and `SHIP_HOME` take priority even when `--data-dir` has no value.
- **C mod priority.** The copy in the data folder wins when two C mods share a manifest name, even with different archive paths.

Nothing changed in the asset pipeline: on the Switch, keep the `BattleShip-Remix.o2r` and `.recipe` you already have.
The bare `BattleShip-Remix.nro` is no longer published. Switch builds up to `v2.0.1-port.9` cannot update from inside the
game anymore: unzip `BattleShip-Remix-switch.zip` to the SD card once, and later updates install in the game again.

## Install

No game data is included: you need your own ROM.

- `baserom.remix.z64`: Smash Remix 2.0.1, made from your Super Smash Bros. NTSC-U v1.0 ROM with the
  [Smash Remix web patcher](https://smashremix.net/patcher/) (in the browser, nothing to install) or the Remix 2.0.1
  patch from the [Smash Remix releases](https://github.com/JSsixtyfour/smashremix/releases) (ROM SHA-1 `13716381ed5e29be2606e0f4724b18fd00789d04`; `.z64`, `.n64` or `.v64`).

**macOS, Linux, Windows:** run the app. On the first launch it asks for the ROM and extracts `BattleShip-Remix.o2r`
into its app data folder. The macOS app is not notarized: the first time, right-click it and choose Open (or run
`xattr -dr com.apple.quarantine /Applications/BattleShip-Remix.app`). On macOS and Linux later updates install from
inside the game; on Windows the game tells you about them and you extract the new zip into the game folder.

**Nintendo Switch:** the console does not read the ROM. Run a desktop build once to extract `BattleShip-Remix.o2r`
and `BattleShip-Remix.o2r.recipe`, unzip `BattleShip-Remix-switch.zip` to the root of the SD card, copy the two files
next to `BattleShip-Remix.nro` in `sdmc:/switch/BattleShip-Remix/`, and launch it in full-memory mode (hold R while
opening an installed game). Both files must come from a desktop build of the same release as the `.nro`: the game
refuses to start if the `.recipe` is missing or does not match, and the error screen shows both recipes. When a release
changes the asset pipeline, copy the newly extracted `.o2r` and `.recipe` again.

**Android (arm64):** install `BattleShip-Remix-android.apk` (allow installs from unknown sources), open it and pick the
Smash Remix 2.0.1 ROM; it extracts `BattleShip-Remix.o2r` on the phone. It installs next to the vanilla BattleShip app.
32-bit Android (armeabi-v7a) is not shipped yet.

**PlayStation 5 (homebrew):** needs a jailbroken PS5 with ShadowMountPlus. Unzip
`BattleShip-Remix-ps5-PPSA99264.zip` to `/data/homebrew/` (or the same folder on an external drive), so the game sits
in `PPSA99264/`, copy your ROM into that folder as `baserom.remix.z64` (by FTP), and open BattleShip Remix from the
Games row. The first launch extracts `BattleShip-Remix.o2r` into the same folder (a system notification tells when it
starts and ends); saves, settings and logs stay there too. L3+R3 opens the port menu (the Create button belongs to the
system).

## Files

| File | Platform |
|---|---|
| `BattleShip-Remix.dmg` | macOS 15 or later (Apple Silicon) |
| `BattleShip-Remix-macos.zip` | macOS 15 or later (Apple Silicon), the `.app` zipped; the in-game updater downloads it |
| `BattleShip-Remix-x86_64.AppImage` | Linux x86_64 |
| `BattleShip-Remix-windows-x64.zip` | Windows x64 |
| `BattleShip-Remix-switch.zip` | Nintendo Switch homebrew (`.nro`, `f3d.o2r`, `config.yml`, the fonts in `assets/custom/fonts/`) |
| `BattleShip-Remix-android.apk` | Android arm64-v8a, Android 7+ |
| `BattleShip-Remix-ps5-PPSA99264.zip` | PlayStation 5 homebrew title folder (`PPSA99264/`) |
| `SHA256SUMS.txt` | Checksums |

Report bugs on [this repository's issue tracker](https://github.com/lucasliet/BattleShip-remix/issues), not on
BattleShip, Smash Remix or Harbour Masters.
