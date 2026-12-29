# Training started with a character the player did not pick (#35)

## Symptom

The player picks a fighter on the Training character select and the match starts with another one. The only way out is the
Training menu (Z on the pause), and the fighter chosen there comes back in every later Training, also after the game is closed.

## Reproduction

Smash Remix build, scene 18 (Training character select), new settings file:

1. Pick Mario, start on Peach's Castle, pause, press Z and set `Character` of port 1 to Fox.
2. Reset: the match has Fox, as expected.
3. Leave Training with Exit, or close the game and open it again.
4. The character select shows Mario. Start the match: the log has `training port: 0 type 1 fkind 1`, and Fox is played.

## Root cause

`Character`, `Costume`, `Type` and `Percent` of the Z menu are CVars (`gRemix.Training.<Key>`), saved to the settings file when the
menu changes them. `sc1PTrainingRemixSetupPorts` uses the character select only when the value is Auto, and nothing put it back to Auto.

In Smash Remix these values live only for one Training. `Training.asm` `load_character_` (141-396) reads `reset_counter`: when it is
0, on entry from the stage select, `_initialize_p1` to `_initialize_p4` fill the ID, type and costume of each port from the character
select and set its percent to 0; after a reset, `_load_p1` to `_load_p4` use the values of the menu. The port already did this for
Spawn (`load_from_sss_`, `sc1PTrainingRemixSpawnResetAll`), not for the other four.

## Fix

`sc1PTrainingRemixStartScene` puts the four entries of every port back to their defaults on entry from the stage select
(`sc1PTrainingRemixRestartPortEntries`, entries listed by `sc1PTrainingMenuEntriesRestartsOnEntry`). A reset keeps them. A value left
in the settings file by an older version is cleared on the first entry, so players do not have to do anything.

- `Reset Sets Percent` and the entries shared by all ports stay as they are, as in the asm.
- `SSB64_REMIX_TRAINING` overrides of a run are kept (`remix_training_restore_default`).
- The port menu (**Remix > Training**) edits the same entries, so these four, like Spawn, only take effect when set during a
  Training and followed by a reset.

## Validation

In game on Linux (offscreen, software GL), before and after the change, reading the `training port` lines and the screenshots:

| Case | Before | After |
|---|---|---|
| Mario picked, Fox set in the Z menu, quick reset | Fox | Fox (unchanged control) |
| Game opened again with that settings file, Mario picked | Fox | Mario |
| Exit from the pause, character select shows Mario, start again | Fox | Mario |
| Settings file with Marina and Ebisumaru, costume 3, port 3 as CPU, 50% on port 1 and Shield Break Infinite | all applied | character select fighters and costumes, two ports, 0%; Shield Break kept |
| `SSB64_REMIX_TRAINING="Percent1=88;Percent2=123;Character2=9;Type3=2"` | not run | all applied (Kirby on port 2, three ports, 88% and 123%) |

Unit test: `testOnlyTheCharacterSelectEntriesRestartOnEntry` (`tests/remix/test_training_menu_entries.c`). Not tested on Windows, the
reporter's platform; the code is shared by every platform.

## Limits

The reporter says it happens with the port on Auto. `Type` stays on Auto when only `Character` was changed, which fits this bug, but
the report has no log or settings file to confirm it. With `Character` on Auto the character select choice was always used.
