# Crash on pause on one Windows machine (#28)

**Status: open, not reproduced, cause unknown.** No fix for this report yet.

**Report.** Windows, `v2.0.1-port.17`, Smash Remix ROM. The game crashes every time it is paused, in any mode, with any
fighter (Peach, Mario and Fox were tried), right after GO or later. No log or dump was attached.

**Source comparison.** The pause of the port was read against the vanilla decomp (`ifCommonBattleGoUpdateInterface`,
`ifCommonBattlePauseInitInterface`, `ifCommonBattlePauseUpdateInterface`, `ifCommonBattlePauseRestoreInterfaceAll` in
`decomp/src/if/ifcommon.c`) and against the Remix scopes `hold_`, `disable_hud_`, `extra_controls_`,
`show_legend_helper_`, `check_toggle_hud_press_`, `check_legend_toggle_press_`, `extra_camera_controls_` and
`set_alternate_music_` of `Pause.asm`. The hooks of other files on the same routines were read too:
`prevent_fixed_camera_pause_bonus_`, `vs_pause_pan_`, `pause_initial_`, `unpause_camera_` and
`pause_disable_control_flag_` (`Camera.asm`), `_reset_button` and `_reset` (`SinglePlayerModes.asm`) and
`gentlemens_reset_` (`TwelveCharBattle.asm`). Three display defects were found and fixed, unrelated to a crash:
[pause_reset_legend_icons](pause_reset_legend_icons_2026-12-24.md). Nothing that could explain the crash was found.

**Tried on the published port.17 Windows binary**, under Wine 10 with software rendering and no real sound output:

| Run | Result |
|---|---|
| VS Mario and Kirby, Direct3D 11 and OpenGL: pause, legend, song change, unpause, pause again | no crash |
| VS with four fighters (Mario, Fox, Peach, Kirby), Direct3D 11, START every 30 frames from the countdown on | no crash |
| 1P Game, Break the Targets and Training, Direct3D 11 | no crash |
| VS and Training with every allocation below 2 GB (large address flag cleared in a copy of the binary) | no crash |
| VS from the character select; VS with the port menu open | no crash |

**Tried on the current source, on Linux.** VS with four fighters, Break the Targets and Training were paused under
AddressSanitizer and the compiler's array bounds checks: nothing was reported in the pause. The only reports were reads of
the original code outside a color table when a fighter (`ftmanager.c`, shade 0) or its damage emblem (`ifcommon.c`) is
created, before any pause. A run with every large allocation between 2 GB and 4 GB was pixel-identical to a normal run.

**Not covered.** Real Windows, a real GPU driver, a physical controller (the pause stops the rumble motor of the four
ports, as the title screen and the end of a match also do), a real sound device, texture packs and mods.

**What is needed.** `ssb64.log` and `BattleShip-Remix.log` copied right after the crash, the `crash_*.dmp` file, the
controller in use, and whether it also happens with only the keyboard connected.

**Seen on the way, unrelated.** With no sound device, `WasapiAudioPlayer::ThrowIfFailed` throws an `HRESULT` for every
buffer. The first-chance handler in `port/port.cpp` reads it as a `std::exception`, faults inside its own guard and writes
a `crash_*.dmp` although the game goes on. A dump alone therefore does not prove a crash; the log must end there too.
Only one dump is written per run, so on such a machine the dump of a real crash can be missing: go by the
`UNHANDLED EXCEPTION` block of the log.
