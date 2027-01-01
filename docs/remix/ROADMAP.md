# Smash Remix 2.0.1 in the PC port: roadmap

This is the **only plan** of the Remix work. Whoever works on the Remix (agent or human) follows this file, without
opening work outside it: new work first gets a milestone here. The Remix screens stay 4:3: widescreen is **out of scope**
for the Remix work (the port's own optional Widescreen setting only widens battle scenes). The reference documentation
is indexed in [`README.md`](README.md).

## How to use (work protocol)

1. At the start of each session, read **Current position** and any open milestone.
2. Work only on the first open item of the current milestone. A blocked item gets `BLOCKED: <reason>` and the next one is
   done. New work (a bug batch, an audit) opens a new milestone after the last one, with its tasks, before any code
   changes.
3. An item is ticked `[x]` only after it passes its acceptance test: the build, the unit tests, and an in-game smoke test
   (skill `remix-smoke-tests`) that the lead runs on the build that will be committed. A fix with pure rules also gets a
   unit test in `tests/remix/`, on top of the smoke test, never instead of it. A fix that touches several screens, modes
   or call sites is smoke-tested on each of them. Note the short evidence next to the item (run name, counts, what the
   screenshot shows), and set its state in `patch_audit.md` when it is a ledger item.
4. End of a milestone or phase = **checkpoint**: bug write-up in `docs/bugs/` when one applies (with its index row),
   commits in the decomp and in the main repository **without attribution trailers**, update of **Current position**.
   It is also a checkpoint when the user writes "checkpoint".
   A closed milestone becomes one row of **Closed milestones** and a closed M17 task one row of its table, once the topic
   documents or the bug write-up hold what is worth keeping. This file must always match the state of the work.
5. Workers (Agent) run in parallel, one package or batch each (disjoint files), with a brief written for it (not kept in
   the repository). They write code, research and their own before/after runs; the lead reruns the smoke tests, signs
   off and commits. A batch closes with its own commit.
6. A significant bug fixed becomes `docs/bugs/<topic>_<YYYY-MM-DD>.md` with a row in `docs/bugs/README.md`.
7. Reply to the user in Portuguese; everything written in the repository is in English.

## Fixed rules

- Toolchain and dependencies only in `.toolchain/` (no brew, system pip, sudo, `/opt`, `/usr/local`, `~/.cache`,
  `~/.cmake`). Python: `.toolchain/host/venv/bin/python -I`. `builtin cd`.
- Build with the `.toolchain/` cmake and ninja and absolute paths: `cmake --build <build dir> --target ssb64 -j <n>`; the
  configure line of each platform and the build directories are in `build_and_roms.md`. A new file in `decomp/src` needs
  the configure step again.
- ROM-derived bytes never go into versioned files. Authorised source: `.toolchain/pkgs/smashremix-src`.
- The asm is the reference, except where it is itself wrong: an asm bug, a missing piece or something the port already
  does better is kept or fixed in the port, never copied, and recorded in `deviations.md` (owner policy, 2026-11-15).
  No fallback to the parent fighter and no containment hacks; a necessary deviation is recorded in `deviations.md` (or
  a `docs/bugs/` write-up when it comes from a bug).
- Code in English, no `//` comments that repeat the code. `#ifdef REGION_REMIX` inside vanilla files.
- References in comments: `torch/` and `libultraship/` are independent repositories, so their comments do not cite docs
  of this repository. `decomp/` may cite `docs/remix/*.md` and `docs/bugs/`. Durable findings go into the topic doc
  (`docs/remix/<topic>.md`), never into per-task notes or `build/`.
- Tests: skill `remix-smoke-tests` (`.claude/skills/remix-smoke-tests/`: `vs.sh`, `scene.sh`, `css.sh`,
  `parallel.sh`, `special_matrix.sh`, `stage_sweep.sh`, `item_cpu_sweep.sh`, `sheet.py`, `lldb_count.sh` on macOS and
  `gdb_count.sh` on Linux, the inputs and how to read results), runs in `build/agent-shots/vs/`; reference emulator
  `scripts/ref-emu/capture.sh` (`notes/i8_reference_emulator.md`). A `CAMetalLayer nextDrawable` crash is a macOS
  flake: rerun before investigating.

## Current position

**M17 (reported regressions) is open, with two launcher and mod items of M12; the other milestones are closed.** The Remix is
playable on every platform the releases ship. Every asm patch is ported, adapted or `n/a` with a checked reason
(`patch_audit.md`, `parity.md`), and the logic was compared with the asm in M13, M14 and M16. Releases are not tracked here:
they follow `AGENTS.md` ("Releases") and `build_and_roms.md`.

- **Next step:** the two open M12 items; T17.13 when the log of #28 arrives; owner passes on the screens migrated in M15.
- **Last checkpoint:** 2026-12-26, T17.7 (#22, sound on SteamOS) and T17.11 (#26, freezes on Windows) closed after the reporters
  confirmed the fixes.

## Open work

### M12. Platforms and releases

- [ ] RecompLauncher support: `recomplauncher.json`, `--prepare`, `--game` and the launcher's data folder. See
  "RecompLauncher" in `build_and_roms.md`. Open until a setup and a match run through the launcher on Windows, Linux and macOS.
- [x] Menu-only [save import](build_and_roms.md#save-import): Linux offscreen first launch, menu request, cancel,
  failed copy, replacement, backups and standalone control passed. The launcher itself remains open above.
- [x] One Android APK for both ARM ABIs: local build, alignment and native library checks passed.
  See [Android build](build_and_roms.md#android-build-battleship-and-battleship-remix) for the test limits.
- [ ] Android updates left to Quiver Launcher or RecompLauncher when one of them installed the game, or when RecompLauncher
  opened it ([In-game updater](build_and_roms.md#in-game-updater)). On an Android 14 emulator, a catalogue install through
  each launcher recorded it as the installer, and the boot flow passed for each installer and for Play in RecompLauncher.
  Open until it is checked on a phone.
- [ ] C mods in the macOS `.app`: ship `.tcc` in the bundle and search `mods/` in the data folder.
- [x] Data folder priority (#36): checked `--prepare` precedence and duplicate C mods at startup, Rescan and Hot Reload
  on Linux. See [Portable mode](build_and_roms.md#portable-mode-linux-desktop) and the
  [C mod fix](../bugs/appimage_code_mods_2026-12-24.md).

### M17. Reported regressions

- [ ] T17.2 (#21) Check Start, B and Go Back in Bonus Practice 1, 2 and 3 and fix the transition crash.
  BLOCKED: needs a crash dump. The nine paths worked on macOS, the crash stopped on the reporter's side before its cause was
  found, and the issue was closed without a fix for it.
  Lead: the bad token in the report (0x2DC) equals the high half of that process's heap pointers (0x2DC_xxxxxxxx), so
  `lbCommonMakeSObjForGObj` got a `Sprite *` that pointed at host pointers. Not reproduced on Linux: on the Bonus 1 and 2
  CSS every sprite lies inside a loaded file, with a new and a used save.
- [ ] T17.13 (#28) Crash on pause on one Windows machine. BLOCKED: not reproduced, cause unknown. The published port.17 Windows
  binary and the current source were checked; waiting for the reporter's log and dump. See
  [windows_pause_crash](../bugs/windows_pause_crash_2026-12-24.md).

Done in M17:

| Task | What | Where |
|---|---|---|
| T17.1 (#20) | Disable Tap Jump applies only to human players: a level 10 CPU jumps and recovers again | [cpu_tap_jump](../bugs/cpu_tap_jump_2026-12-20.md) |
| T17.3, T17.4 (#21) | Polygon selection voices; panel settings on the 1P Game Co-op ally | [polygon_selection_coop_panel](../bugs/polygon_selection_coop_panel_2026-12-20.md) |
| T17.5 (#23) | Polygons drawn when the heap sits below 4 GB | [low_heap_vertices](../bugs/low_heap_vertices_2026-12-22.md) |
| T17.6 (#24) | Co-op Friendly Fire on the battle stages | [coop_friendly_fire](../bugs/coop_friendly_fire_2026-12-22.md) |
| T17.7 (#22) | Sound on SteamOS, confirmed by the reporter | [audio_null_backend_saved](../bugs/audio_null_backend_saved_2026-12-22.md) |
| T17.8, T17.9 | Closed slots 3 and 4 on the co-op and 12CB character selects; hold B on controllers 3 and 4 | [coop_css_closed_slots](../bugs/coop_css_closed_slots_2026-12-22.md) |
| T17.10 (#25) | Items destroyed when the heap sits below 4 GB | [low_heap_items_never_destroyed](../bugs/low_heap_items_never_destroyed_2026-12-22.md) |
| T17.11 (#26) | Short freezes on Windows, confirmed by the reporter | [log_write_stutter](../bugs/log_write_stutter_2026-12-22.md), [hires_pack_decode_stutter](../bugs/hires_pack_decode_stutter_2026-12-23.md) |
| T17.12 (#29) | Size option for the Android touch controls (port-only) | [android_port_status](../android_port_status_2026-05-01.md) |
| T17.14 | Pause legends: texts from the second pause on, reset and unpause | [pause_reset_legend_icons](../bugs/pause_reset_legend_icons_2026-12-24.md) |
| T17.15 (#35) | Training starts with the fighter of the character select, not with the last one set in the Z menu | [training_menu_character_persists](../bugs/training_menu_character_persists_2026-12-29.md) |
| T17.16 (#40) | Special Zoom crash when the setting is switched on during a match; Remix settings lost on the next launch (checked on Linux; not run on Windows) | [special_zoom_mid_match_toggle](../bugs/special_zoom_mid_match_toggle_2026-12-30.md), [remix_toggles_lost_on_restart](../bugs/remix_toggles_lost_on_restart_2026-12-30.md) |
| T17.17 (PR #39) | Touch layout editor with optional L, D-pad and C-pad on Android (port-only; checked on an emulator, not on a phone) | [android_port_status](../android_port_status_2026-05-01.md) |

## Standing decisions

- No fallback to the parent fighter and no containment hacks: behaviour equals the Remix.
- Widescreen is out of scope (4:3). Remix data is read at runtime from the Remix RAM image (`remix_ram_image`, symbols from
  `tools/gen_remix_actions.py`).
- The Remix menu framework (`Menu.asm`), its Settings button and the L shortcut are not replicated: the port menu (Remix
  section) has the same entries and values (T4.1, T5.3).
- Fighter ids equal the Remix fkind; registries, tables and the save are sized for 97 fighters.
- An adaptation is accepted when the feature exists for the player and `deviations.md` has it. The only features approved as
  `n/a` (owner, 2026-11-03) are the Spawned Fear Practice overlay (no observable effect) and Advanced Hurtbox with the
  `Hitbox.asm` debug patches. In `parity.md` a file is never `partial`.
- Test packages may embed the `.o2r` (personal use, marked in the file name); published packages never do.

## Closed milestones

One row per milestone; the details live in the documents of the last column. The full text of every closed task, with its
findings, lots and run names, is in the last version before it was condensed:
`git show 7385e7f:docs/remix/ROADMAP.md`. Bug write-ups that cite a task or lot ("ROADMAP T14.3, lot h2") refer to it.

| Milestone | Closed | Result | Details |
|---|---|---|---|
| M0 Governance | by 2026-11-06 | one roadmap, one parity table | `parity.md` |
| M1 Roster, items, stages (T1.x) | by 2026-11-06 | every stage loads, hazards and standard items work in a match, 85 stages on the select | `hazards.md`, `stages_and_moveset.md` |
| M2 Gameplay subsystems (T2.x) | by 2026-11-06 | GFX, env colour, reflect, Size, announcer, Kirby copies, hit systems | `deviations.md`, `size.md`, `vanilla_patches.md`, `announcer.md` |
| M3 Audio (T3.x) | by 2026-11-06 | 375 songs, SFX and voices, Sound Test | `audio.md` |
| M4 Settings (T4.x) | by 2026-11-06 | 531 toggles with their profiles in the port menu | `toggles.md` |
| M5 CSS, menus, screens (T5.x) | by 2026-11-06 | character and stage selects, player panel, results, Character Data, Gallery, credits, save for 97 fighters | `css_reference.md`, `menus.md`, `panel.md` |
| M6 Modes (T6.x) | by 2026-11-06 | Stamina, Tug of War, KOTH, Tag Team, Smashketball, 12CB, the 1P modes, Training | `modes_base.md`, `modes/` |
| M7 AI (T7.x) | by 2026-11-06 | attack tables, custom scripts, recovery, level 10 | `ai.md` |
| M8 Remaining parity (T8.x) | by 2026-11-06 | leftovers of M5 to M7, done with M11 | `patch_audit.md` |
| M9 Desktop verification (T9.x) | 2026-11-15 | sweeps, vanilla build, listening pass by the owner (T9.1b) | `t9_1b_checklist.md` |
| M10 Switch (T10.x) | 2026-11-15 | build, six hardware rounds, validated by the owner (T10.2) | `../switch_port_2026-10-12.md` |
| M11 Finalization (Phases 1 to 8) | 2026-11-06 | "Remix playable": 266 ledger items `done`, 4 `n/a`; `parity.md` 277 `ported`, 2 `adapted`, 10 `n/a` | `patch_audit.md`, `patch_audit_scopes.md`, `parity.md` |
| M12 Platforms and releases | open items above | releases for Windows, Linux, macOS, Switch, Android and PS5; in-game updaters validated on real installs; portable mode on Linux (#27); C mods in the AppImage | `build_and_roms.md`, `AGENTS.md`, [appimage_code_mods](../bugs/appimage_code_mods_2026-12-24.md) |
| M13 Toggle parity audit (T13.x) | 2026-11-15 | 35 findings in 11 batches, fixed or kept as a deviation | `toggles.md`, `deviations.md` |
| M14 Equivalence audit of the other logic (T14.x) | 2026-11-17 | 23 pilot findings, 116 from 22 batches, 36 from a second pass; fixed, kept as a deviation or not reproduced | `deviations.md`, `patch_audit_scopes.md`, `../bugs/README.md` (2026-11-15 and 2026-11-16) |
| M15 Text in the game's display layers (T15.x) | 2026-11-17 | the port overlay is gone; every Remix text is drawn in the asm's layer | `text_layers.md` |
| M16 Ledger re-audit (T16.1) | 2026-11-18 | 326 scopes checked again, one verdict corrected | [results_bgm_replay_on_exit](../bugs/results_bgm_replay_on_exit_2026-11-18.md) |

### What the audits did not compare

By their nature: data tables read from the Remix image (stage, title-card, All-Star and announcer tables, GFX routine
streams), routines the asm builds with `OS.copy_segment` from vanilla code (checked against the decomp C, not the ROM bytes),
display-list and render-order details, and the Banzai Bill and the Scuttle Minion, which Remix 2.0.1 never reaches.

### Checked and not a bug, or not reproduced

- Peach's Castle: the blue wedges with the roof texture that show in the sky when the camera pans left are roof objects of the
  Castle ground data; the real Remix shows them too.
- Giga Bowser overflows his panel on the character select (zoom 1.70) in the real Remix too.
- `PEACH_TURNIP_GFX` has two image slots outside its file (927 and 928). The turnip uses images 3 to 6 only, so the bridge may
  zero them.
- Not reproduced: Poly Young Link missing on the VS character select, Metal Mario tiny on the Training character select, a
  crash on Tal Tal (stages 0x2E and 0xA7).
