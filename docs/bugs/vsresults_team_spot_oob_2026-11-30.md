# VS results: out-of-bounds read for the losers of a team battle (2026-11-30)

Issue: `lucasliet/BattleShip-remix#14` (Windows): the results screen of a team battle (Mario and Luigi against Wario and
Bowser) crashes before the victory poses. The issue has no log or dump.

Code: `decomp/src/mn/mnvsmode/mnvsresults.c` (`mnVSResultsGetSpot`), `decomp/src/mn/mnvsmode/mnvsresultsspotrules.c`.
Unit test: `tests/remix/test_vsresults_spot_rules.c`.

## Root cause

`mnVSResultsGetSpot` (0x80133810) picks the row of the position tables with `aheads[place - ahead_count]`. In a free-for-all
the index is 0 or more. In a team battle the losers share place 1 with two or more players ahead, so it is -1 or less. The
N64 code keeps `aheads` at sp+0x40 and the five words of `places` at sp+0x2C, right below, so it reads `places[4]` or
`places[3]`, both 1. A host compiler does not keep the two arrays together: the row is whatever sits there, and it then
indexes the position tables of the fighters and their tags. A macOS Release build survives it; AddressSanitizer reports a
global-buffer-overflow every time. It is in the decomp code, not in a Remix change, so every earlier build has it.

## Fix

Under `PORT` the row comes from `mnVSResultsSpotRulesGet`, with both tables in one array in the N64 stack order, so the same
values are read inside its bounds. The table values were checked against the ROM.

## Verification

On an AddressSanitizer build the reported team battle by time, with either team winning, aborted at the results screen
before the fix and runs clean after it, also out to the CSS. Clean as well: a timed stock team battle, one against three
(yellow team), free-for-alls of three and four players. The Windows crash itself was not reproduced, there being no Windows
build here: the defect is at the reported place and time, but the link to that crash is inferred.
