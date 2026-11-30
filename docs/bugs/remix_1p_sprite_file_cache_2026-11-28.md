# Remix 1P: the Remix sprite file table and text layers survived from one stage to the next (2026-11-28)

Issue: `lucasliet/BattleShip-remix#11` (Windows, v2.0.1-port.14): on stage 5 of a Remix 1P run, Mario against Banjo on Mad
Monster Mansion, the game crashed as Mario's fireball reached Banjo. Same class as
`remix_1p_kirby_team_hat_cache_2026-11-27.md`.

Code: `decomp/src/sys/taskman.c` (`syTaskmanStartTask`), `decomp/src/gm/gmremixmode.c` (`gmRemixModeSceneClear`),
`decomp/src/if/ifremixsprite.c` (`ifRemixSpriteGetFile`), `decomp/src/if/ifremixtextlayer.c` (`ifRemixTextLayerLoadFont`).

## Symptoms

- macOS: a Remix 1P run crashed when its second stage started, every time:

```
SIGSEGV
fixup_rotate16
portFixupBitmap
portFixupBitmapArray
ifRemixTextLayerLoadFont
ifRemixTextLayerMake
ifRemixPauseLegendMakeLayer
sc1PGameFuncStart
```

- Windows: the same call did not fault. The run went on, each stage logged
  `remix_hud_layer: the scene already has 8 layers; the text is not drawn`, and the game crashed later in
  `ftMainUpdateColAnim` with a script pointer of 4.

## Root cause

`gmRemixModeSceneClear` resets three things that point into the scene arena: the sprite file table of
`ifRemixSpriteGetFile`, the text layer routes (`remix_hud_text_clear`) and the Input Display blocks. It was called from
`scManagerRunLoop`, once per top-level scene. A 1P run starts every title card and stage as a new task from inside
`sc1PManagerUpdateScene`, so none of them was reset between stages: the layers piled up until the limit of 8, and the
font file of the text layer was taken from the table of the previous task, whose arena had been wiped.

`ifRemixTextLayerLoadFont` then ran `portFixupSprite` and `portFixupBitmapArray` over whatever the new task had put at
that address. On Windows one of those words decoded as a live pointer token, the one of
`dGMColScriptsFighterDamageFireSub2`, and the bitmap fixup rotated the halves of three words out of four across that
script and the fire damage scripts after it. In `dGMColScriptsFighterDamageFireWeak` the effect command `0x37F81800`
became `0x180037F8`, which the colour animation interpreter reads as a Return inside a loop: it pops the loop count (4)
as the script pointer. The minidump shows exactly that state (`p_script` 4, `script_id` 1, the loop pointer and the
count 4 on the stack, the rotated words in the static data), which is why the crash waited for a fire hit.

The Training reset had met the same gap and called `gmRemixModeSceneClear` itself.

## Fix

`syTaskmanStartTask` calls `gmRemixModeSceneClear` where it wipes the scene arena, next to the Kirby hat cache reset. The
calls in `scManagerRunLoop` and in `sc1PTrainingRemixStartScene` are gone. `itRemixClearActiveItems` was left in
`scManagerRunLoop` here, which was wrong (`remix_1p_item_state_2026-11-30.md`).

## Verification

Run: `SSB64_REMIX_1P_MODE=remix1p SSB64_SPGAME_AUTOWIN=240 scene.sh 17 <input> <name> 14500`, the input being
`inputs/css1p_pick_start.txt` followed by an A press every 90 frames from frame 600.

| Build | Result |
|---|---|
| Before | `rc=139` in `ifRemixTextLayerLoadFont` when the second stage starts |
| After | `rc=0`: seven stages and a bonus stage in a row, no `remix_hud_layer` error |

The screens that use the text layers still draw them: the pause legend in VS, the Training rows and legend (also after a
Quick Reset, Reset Count 1), the CSS panel menu of four ports, the 12CB character select before and after a match, the
Training HUD.

## Other reports of the same bug

- Issue #12 (Windows, classic 1P, crash before the second round, every time; its log is of a run that never entered the
  1P): the port.14 code run through the 1P CSS in `standard` mode crashes as its second stage loads, with a
  heap-use-after-free under AddressSanitizer and `SSB64_SCENE_HEAP_FREE=1`. The bug is in every 1P mode, not only Remix 1P.
- Issue #13 (Windows, classic and Remix 1P): the log has the stale token from `ifremixtextlayer.c:63`, then the layers of
  every earlier stage, and the 20 game frames of its traceback are at the same offsets from the executable base as those
  of issue #11. The script pointer is 16 instead of 4: another loop count popped by the same damaged fire scripts.
- Issue #14, first part (Windows, classic 1P, Mario, crash on the VS screen after Link, with or without a Luigi partner):
  the same second stage crash, no log attached. The fixed build runs the classic co-op with Luigi clean through seven fights or
  bonus stages and into the eighth.

## Audit hook

Every reset of something that points into the scene arena belongs in `syTaskmanStartTask`. The remaining lazy file
caches of the Remix code (`gmremixkothmodel.c`, the pause legend, the font file) all load through
`ifRemixSpriteGetFile`, so they follow this reset. A crash in static data on one platform only, with words whose halves
are swapped, points at a struct fixup that ran over a stale pointer: look for the fixup pattern in the damaged words
(bitmap: words 0, 1 and 3 of every 16 bytes).
