# 1P: the active Remix items of a stage survived into the next one (2026-11-30)

Found while checking that issues #10 to #13 of `lucasliet/BattleShip-remix` were complete; no report names it. Third case of
the class of `remix_1p_kirby_team_hat_cache_2026-11-27.md` and `remix_1p_sprite_file_cache_2026-11-28.md`.

Code: `decomp/src/sys/taskman.c` (`syTaskmanStartTask`), `decomp/src/sc/scmanager.c`,
`decomp/src/it/itremix/itremixspawn.c` (`itRemixClearActiveItems`).

## Symptom

In any 1P run with items, a player who took a Super Mushroom or a Poison Mushroom on one stage, finished the stage with
the effect running and took another one on a later stage made the game read a freed object: AddressSanitizer reports a
heap-use-after-free in `gcEjectGObj`. A normal build reads whatever the new stage put there.

## Root cause

The item effects are static state that holds objects of the scene arena: the mushroom routines and the Lightning routines
keep a `GObj` and a `FTStruct`, the P-Wing a `GObj` and its process, the Franklin Badge and the Stopwatch a `GObj`.
`itRemixClearActiveItems` resets them, but it ran in `scManagerRunLoop`, which a 1P run does not go back to between stages.

The asm clears them there too: `Render.asm` `setup_` calls `Item.clear_active_custom_items_` for screen 0x01, which its
comment says is shared with the 1P battle, and `Item.asm` `clear_items_in_1p_` calls it in Race to the Finish, Break the
Targets and Board the Platforms. The earlier claim that it does not run between 1P stages was wrong.

## Fix

`syTaskmanStartTask` calls `itRemixClearActiveItems` where it wipes the arena, with the other two resets. The call in
`scManagerRunLoop` is gone.

## Verification

An AddressSanitizer build (`-fsanitize=address`, `detect_container_overflow=0`) with `SSB64_SCENE_HEAP_FREE=1`, which frees
the arena at every task, through the 1P CSS with an A press every 90 frames.

| Run | v2.0.1-port.14 | Before this fix | After |
|---|---|---|---|
| Classic 1P, `SSB64_SPGAME_AUTOWIN=200` | heap-use-after-free at the second stage | 14 stages, clean | 14 stages, clean |
| Remix 1P, same | not run | 14 stages, clean | 14 stages, clean |
| All-Star, same | not run | 15 fights to the credits, clean | not run |
| Remix 1P Kirby Team (`SSB64_SPGAME_STAGE=8`, no autowin) | not run | not run | 8000 frames, clean |
| Super Mushroom, Poison Mushroom (`SSB64_REMIX_FORCE_ITEM=46`, `47`, `_AT_P1=1`, `SSB64_SPGAME_STAGE=5`, autowin 700) | not run | heap-use-after-free in `gcEjectGObj` | clean, 16 and 14 pickups over four fights and a bonus stage |
| The other Remix effect items (49 to 55) | not run | 49 and 55 clean, the rest not run | 49 to 55 clean |

`SSB64_REMIX_FORCE_ITEM` also replaces the items a stage makes for itself, so Peach's Castle crashes in
`grCastleBumperProcUpdate` with any forced item (VS too, vanilla kinds too). That is the test hook, not the game: use
another stage.

## Audit hook

Every static of the Remix code that holds an arena pointer was read again: the rest are set at the start of their scene or
checked against the live object lists before use. To find the next one, run the changed mode on an AddressSanitizer build
with `SSB64_SCENE_HEAP_FREE=1`: a normal build hides these reads because the arena is recycled at the same address.
