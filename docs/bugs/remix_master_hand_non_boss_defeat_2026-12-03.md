# A Master Hand outside the 1P final stage crashed the game on its defeat (2026-12-03)

Report: issue #15, Windows, v2.0.1-port.15: Classic co-op with a CPU Master Hand as the partner; the game crashed on the
Yoshi Team stage when the partner reached 300 damage. The player expected it to lose a stock and come back.

Code: `decomp/src/ft/ftchar/ftboss/ftbosscommon.c`, `ftcommon/ftcommonrebirth.c`, `sc/sc1pmode/sc1premixmoderules.c`.

## Root cause

`ftBossCommonUpdateDamageStats` treats every Master Hand that reaches its hit points as the boss of the 1P final stage and
starts the stage defeat sequence (`sc1PGameBossDefeatInitInterface`). That sequence resumes the final stage wallpaper;
anywhere else `sSC1PGameBossWallpaperGObj` is NULL and `gcResumeGObjProcessAll` reads through it.

The N64 code is the same, but the vanilla game has no way to put a Master Hand anywhere else. Smash Remix makes it
selectable (tag 20 variant) and does not patch this path.

## Fix

- Only the enemy Master Hand of the 1P final stage ends the stage (`sc1PRemixMasterHandEndsStage`). Giga Bowser keeps its
  own Remix 1P path.
- Any other one loses a stock through the normal death (`ftCommonDeadDownSetStatus`), so score, stocks and the end of the
  match follow the rules of the mode.
- It has no rebirth platform animations: `ftBossCommonRespawn` puts it back at its wait position with full hit points and
  the rebirth invincibility. A human Master Hand only moves with the stick, so it cannot be left at the rebirth height.
- In Training damage takes no stock, as for every other fighter. The Training dummy never ran the appear status, so it has
  no target; sending it through the respawn crashed the boss AI.

## Verification

Linux, gdb forcing 305 damage on the Master Hand:

- co-op, Yoshi Team (stage 1), Master Hand partner: SIGSEGV in `gcResumeGObjProcessAll(NULL)` before; stock lost, back in
  play with 300 H.P. after;
- VS, two stocks, CPU Master Hand: respawn on the first defeat, results screen on the second; calling the old defeat
  sequence there stops with the same SIGSEGV;
- 1P final stage (stage 13): the defeat sequence still runs;
- Training, Master Hand dummy: stays standing, no crash.

Unit test: `testOnlyTheFinalStageEnemyMasterHandEndsTheStage` (`tests/remix/test_1p_mode_rules.c`).
