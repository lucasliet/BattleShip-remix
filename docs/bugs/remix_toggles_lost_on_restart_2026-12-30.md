# Remix settings forgotten on the next launch (found while investigating #40)

## Symptom

Remix toggles changed in the port menu (Special Zoom, Charge Smash, ...) are back to their default after the game is
closed and opened again, as soon as "Skip Results Screen" has ever been saved, or a profile was loaded with "Load ...
profile".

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
- Found while investigating issue #40. The reporter restarted "with the same settings" after a first crash and crashed
  again in the Special Zoom path; settings that come back off at every launch are one way that happens, not confirmed.

## Fix

`libultraship/src/ship/config/ConsoleVariable.cpp`: the array case of `LoadFromPath` recurses into the items, whose keys
are their indices, so `gRemix.Toggle.<index>` is restored. `null` items (a toggle never saved) fall through and keep the
default. A block saved as an object loads as before. `ConsoleVariable` no longer loads in its constructor;
`Context::InitConsoleVariables` loads right after creating it, so the class can be built in a test.

Players who had saved toggles will see them again after the update, including old ones from earlier sessions that the
file kept without loading.

## Checks

- `libultraship/tests/console_variable_tests.cpp` (gtest, `lus_tests` with `-DLUS_BUILD_TESTS=ON`): an object block, an
  array block with a `null` item, and an array inside a block with a string, a float and a colour.
- Linux, headless, same runs as the reproduction after the fix: the object form reads `special_zoom = 2`; the array form
  reads `special_zoom = 2, skip_results = 1` on two launches in a row.
- Not run: Windows; the "Load ... profile" buttons and a settings file written by an older version on a player's machine
  (the array form is the same).
