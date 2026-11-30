# Fighter animation regions outlived the scene arena (2026-11-30)

Issue: `lucasliet/BattleShip-remix#13`, follow-up (Windows, test build of v2.0.1-port.15): one crash in a classic 1P run with
Super Sonic, between the card of "Board the Platforms!" and the stage. The next run, under the same conditions, was clean.

Code: `port/port_aobj_fixup.cpp` (`port_aobj_evict_range`), `port/bridge/lbreloc_bridge.cpp`
(`port_taskman_evict_arena_caches`, `portRelocLoadFileFromBytes`). Unit test: `tests/remix/test_aobj_halfswap_ranges.cpp`.

## What the report shows

The log ends with `invalid/stale token 0xF8960100` from `syInterpGetQuartics`. The release has no PDB; the functions of the
traceback were named from the constants and strings of the executable: the bumper loop of `sc1pbonusstage.c`, `gcPlayAnimAll`,
the translation spline of a DObj animation, `syInterpGetFracFrame` with a NULL quartics table. The crash is in the load of
the bonus stage, not in the card. The token is `0x0100F896`, a valid one, with its halves swapped.

## Root cause

Fighter animation files are halfswapped when they load, and the animation and spline readers undo that on first use for data
inside the regions listed in `sHalfswappedRanges`. Nothing removed a region: `port_taskman_evict_arena_caches` did not know
the list, and `port_aobj_event32_unhalfswap_reset` had no caller. When a later task put a stage file at the address of an old
animation, its splines were taken for halfswapped data and corrupted. Whether something landed there, and whether the damage
reached a token, depends on the files loaded before, hence a crash in one run and not in the next. It is not a regression of
v2.0.1-port.14.

Measured with the regions that survived a task marked (temporary instrumentation, recycled arena), Pikachu and Giant DK
stages and then Board the Platforms:

| Fighter | Regions left behind | Uses of one, before | After |
|---|---|---|---|
| Super Sonic | up to 12 | 400 or more (the log limit) | 0 |
| Mario, Samus, Link, Kirby | up to 12 | 0 | 0 |

## Fix

`port_aobj_evict_range` drops the regions that overlap a block of memory and every verdict cached for an address inside it. It
runs when the arena is recycled and when a file that is not a figatree loads over the memory; registering a region drops the
ones it overlaps. The recycle also forgets the recorded heap loads (`sPortForceHeapLoads`), another list keyed by address.

## Verification

Unit tests (three checks fail with the eviction disabled). On an AddressSanitizer build with the recycled
arena, clean and without an invalid token: classic and Remix 1P (14 stages each), All-Star (15 fights), Super Sonic from
Pikachu through Board the Platforms to Metal Mario, the Kirby Team, VS with the stage select, a team battle with its results,
Training and the attract demo. Classic 1P is also clean with `SSB64_SCENE_HEAP_FREE=1`. The crash itself was not reproduced on
macOS; the stale use that leads to it was.

## Audit hook

`SSB64_SCENE_HEAP_FREE=1` finds stale pointers but hides this class: each arena is a new block, so addresses do not repeat.
A cache keyed by address needs the recycled arena, and must be evicted in `port_taskman_evict_arena_caches`. The other
containers keyed by address in `port/` and the renderer are evicted there already; the framebuffer mirrors are cleared by
`lbRelocInitSetup`.
