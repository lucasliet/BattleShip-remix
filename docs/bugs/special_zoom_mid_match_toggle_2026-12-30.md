# Special Zoom crash when the setting is switched on during a match (#40)

## Symptom

Windows, `v2.0.1-port.18`, 1P game with Dr. Mario and the Spot Dodge, Charge Smash and Screen Zoom KO settings on: the game
crashed twice, once while charging a smash attack and once when picking up the Hammer.

## Evidence from the log

`BattleShip-Remix.log` ends with `Exception: 0xc0000005` and a traceback without symbols. The released
`BattleShip-Remix.exe` of that version disassembled at the traceback addresses (RVA = address - `R9`, the image base):

- RVA `0x25CD53` is `movl (%rdx), %eax` inside `gcSetupCommonDObjs` (`objanim.c`), the first read of the DObjDesc table,
  with `RDX = 0x35F8`.
- The caller computes `rdx = [0x140ce0aa0] + 0x35F8` and the same function reads the same global with `+ 0x2AA8` and
  `+ 0x3700`: it is `ftRemixSpecialZoomWallpaperShow` (`gmremixspecialzoomwallpaper.c`, the three offsets of the
  background file), so `sFTRemixSpecialZoomBackgroundFile` was NULL.
- Above it: `ftRemixSpecialZoomApply` (reads the `flash_guard` setting at `0x80462354`), `ftRemixSpecialZoomFinalKnockback`,
  `ftCommonDamageInitDamageVars`. `R10 = 0x100000001B3` in the register dump is the FNV prime of the setting lookup.
- Scenes before the crash: 7 main menu, 8 1P mode, 17 1P character select, then 14 intro, 52 1P battle, 51 stage clear,
  14, 52, 51, 14, 52 (crash): a 1P run, the third battle of it.

## Reproduction

Linux, headless, gdb, Smash Remix build, before the fix: VS battle `SSB64_VS_FKINDS=0,7,2,9 SSB64_VS_ALL_CPU=1`, the setting
off at boot; after 400 frames of the battle `call (void)remix_toggle_set_runtime(0x80462944, 2)` (`entry_special_zoom`,
`port/remix/remix_symbols.h`). The first hit that qualifies crashes with the signature of the Windows log:

```
#0 gcSetupCommonDObjs (dobjdesc=0x35f8) at sys/objanim.c:2660
#1 ftRemixSpecialZoomWallpaperShow at gm/gmremixspecialzoomwallpaper.c:119
#2 ftRemixSpecialZoomApply at gm/gmremixspecialzoom.c:175
#3 ftRemixSpecialZoomFinalKnockback at gm/gmremixspecialzoom.c:301
#4 ftCommonDamageInitDamageVars at ft/ftcommon/ftcommondamage.c:698
sFTRemixSpecialZoomBackgroundFile = (nil), special_zoom = 2, type = 1, timer = 40
```

`SSB64_REMIX_TOGGLES` does not reproduce it: it switches the setting on from boot.

## Root cause

- The background file (0x04B, `MVOpeningRunCrash`) is loaded only by `ftRemixSpecialZoomMakeWallpaper` when the stage
  camera is made, and only when the setting is on at that moment (`SpecialZoom.asm` `create_zoom_camera` does the same).
  `sFTRemixSpecialZoomBackgroundFile` has no other writer.
- The port menu changes any Remix setting during a match (`PortMenu.cpp`, `AddMenuRemixToggle`, no scene restriction) and
  `remix_toggle_get` reads the CVar on every call. With the setting switched on mid-match, `ftRemixSpecialZoomFinalKnockback`
  passes the setting test, `ftRemixSpecialZoomApply` calls `Show`, and `Show` adds `0x35F8` to the pointer that was never
  set. NULL proves that the file was never loaded in that process: a later failed load would have left the previous address.
- In Smash Remix the setting only changes in the toggles menu, reached from the main menu, so the asm never meets this.
  The smash charge and the Hammer were the first KO or special-move hit after the setting was switched on (the zoom also
  follows a special move of any fighter, `gmremixspecialzoomattack.c`); the two battles that ended with a stage clear in the
  log started with the setting off. The settings also came back off at every launch on that machine:
  `remix_toggles_lost_on_restart_2026-12-30.md`.
- Ruled out: a failed load (`syTaskmanMalloc` never returns NULL in the port; a reloc resource that fails to load logs an
  error or exits, and the log has no `[error]`), a stale status-buffer entry (an old address, not NULL), a Windows-only
  cause (reproduced on Linux), and Charge Smash or Spot Dodge (not on the stack).

## Fix

`gmremixspecialzoom.c` and `gmremixspecialzoomwallpaper.c`:

- `ftRemixSpecialZoomMakeWallpaper` clears the zoom state and calls the new `ftRemixSpecialZoomWallpaperReset` before
  reading the setting, so a file of the previous scene is never reported as loaded.
- `ftRemixSpecialZoomFinalKnockback` returns while `ftRemixSpecialZoomWallpaperIsLoaded` is false: a setting switched on
  during a match zooms from the next match on, which is also the next time the background camera exists.
- A setting switched off during a zoom lets the zoom end by its timer: `ftRemixSpecialZoomSkipsObjectsUpdate` only skips
  on the setting when the timer is zero, and `ftRemixSpecialZoomCameraOffset` follows the timer, so the camera focus does
  not jump. Ending the zoom from there when the setting goes off would be wrong: `gcRunAll` also updates the menus and
  the results, where a match that ended during a zoom leaves the type and the object pointer stale, and `end_zoom` would
  eject an object of the recycled arena and touch the stage groups of the menu.
- `ftRemixSpecialZoomWallpaperShow` returns before making its GObj when there is no file.

Deviation from the asm: the zoom state is cleared before the setting test of `create_zoom_camera` instead of after
(`docs/remix/deviations.md` 5.10). With the setting on from the start of the scene nothing changes.

## Checks

Linux, headless, Smash Remix build, same four-CPU VS battle unless noted:

- Before the fix: crash as in the reproduction.
- Setting switched on mid-match (the reproduction): `loaded=0`, 65 hits of `ftRemixSpecialZoomFinalKnockback`,
  `ftRemixSpecialZoomApply` never called, no zoom sound (152, 187), process exits normally.
- Control, setting on from boot (`SSB64_REMIX_TOGGLES="Special Zoom (BETA)=2"`): three zooms with the file loaded, six
  hide-stage sounds, every `end_zoom` in scene 22, process exits normally, as before the fix.
- Setting switched off at the first zoom: 43 camera offsets applied with the setting off (timer 40 to 1), `end_zoom` once
  by the timer in scene 22, no later zoom, process exits normally.
- Menu scene (9) with a planted zoom state (timer 40, type 1, object pointer set to an invalid address) and the setting
  off: the timer is zeroed on the first frame and `end_zoom` never runs (0 calls), process exits normally.
- Not run: Windows, a 1P game from the character select, a Training reset during a zoom.
