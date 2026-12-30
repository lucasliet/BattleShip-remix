# Remix settings forgotten on the next launch (#40, second crash)

## Symptom

Remix toggles changed in the port menu (Special Zoom, Charge Smash, ...) are back to Off after the game is closed and
opened again, as soon as "Skip Results Screen" has ever been saved, or a profile was loaded with "Load ... profile".

## Reproduction

Linux, headless, gdb, settings file without `gRemix` entries:

1. `call (void)remix_toggle_set(0x80462944, 2)` (`entry_special_zoom`, index 57) and let the game save: the file has
   `"gRemix": {"Toggle": {"57": 2}}`; a new process reads `special_zoom = 2`.
2. Also `call (void)remix_toggle_set(0x80461C6C, 1)` (`entry_skip_results_screen`, index 0): the file now has
   `"Toggle": [1, null, null, ...]`. A new process read `special_zoom = 0, skip_results = 0`: every toggle lost.

## Root cause

- Each toggle is the CVar `gRemix.Toggle.<index>` (`port/remix/remix_toggles.cpp`). `Config::Save` writes the flattened
  CVars with nlohmann's `unflatten()`, which turns a block whose keys are all numbers into a JSON array as soon as the
  key `"0"` exists (`"gRemix.Toggle.0"` is "Skip Results Screen").
- `ConsoleVariable::LoadFromPath` skipped every array (`case array: break`), so no toggle of that block was loaded.
- The reporter of issue #40 restarted "with the same settings" after the first crash; with the toggles lost at launch,
  the settings were switched on again during the match, which led to the second crash
  (`special_zoom_mid_match_toggle_2026-12-30.md`).

## Fix

`libultraship/src/ship/config/ConsoleVariable.cpp`: the array case of `LoadFromPath` recurses into the items, whose keys
are their indices, so `gRemix.Toggle.<index>` is restored. `null` items (a toggle never saved) fall through and keep the
default. A block saved as an object loads as before.

## Checks

Linux, headless, same runs as the reproduction after the fix: the object form reads `special_zoom = 2`; the array form
reads `special_zoom = 2, skip_results = 1` on two launches in a row. Not run: Windows; a settings file written by an
older version of the port on a player's machine (the array form is the same).
