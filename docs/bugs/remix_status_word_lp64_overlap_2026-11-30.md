# Remix status words that land on a pointer in the 64-bit layout (2026-11-30)

Report: recompstore, Steam Deck, v2.0.1-port.14: "if slippy shines, the game crashes". SIGSEGV in
`ftFoxSpecialLwUpdateEffect`.

Code: `decomp/src/ft/ftremix/slippy/ftremixslippy.c`, `ssonic/ftremixssonicdsp.c`, `ftremixaiweight.c`.

Issue #16 (Dark Samus neutral special against a Slippy reflector) is the same crash: both dumps come from a v2.0.1-port.15
test build made before this fix and stop in `ftFoxSpecialLwUpdateEffect`. The published v2.0.1-port.15 has the fix.

## Root cause

`ftRemixFighterWord` maps an N64 offset into `status_vars` byte for byte. That holds while only Remix routines use the words.
When vanilla routines use the same words through a struct with a pointer, the 8-byte pointer moves every later field, and the
N64 offset names another one:

| N64 word | Vanilla field | What that offset is on LP64 |
|---|---|---|
| 0x0B28 | `fox.speciallw.gravity_delay` | the low half of `fox.speciallw.effect_gobj` |
| 0x0B34 | `common.guard.setoff_frames` | `common.guard.shield_rotate_range` |

- **Slippy, aerial down special (the report).** `SlippyDSP.air_physics_` counted the gravity delay down at 0x0B28: every
  frame in the air took 1 from the effect pointer, and the next `ftFoxSpecialLwUpdateEffect` read through it. The delay never
  reached 0 either, so Slippy did not fall. Every aerial shine crashes, on macOS too.
- **Super Sonic, aerial down special.** The asm sets a gravity delay of 10 for Fox's vanilla physics, which its action keeps.
  The port wrote it where that physics does not read it.
- **Level 10 CPUs.** The combo check of `weight_attack_options` read the shield tilt range as the shieldstun of the target.

## Fix

The three use the named fields, as `wolf/ftremixwolf.c` already did for the same Fox word. The other uses of the mapper were
read one by one: their actions run only Remix routines on those words, or the vanilla struct has no pointer before them.

## Verification

`vs.sh 67,8` with a jump and a held down special every 130 frames: `rc=139` in `ftFoxSpecialLwUpdateEffect` at the first one
before, 3400 frames clean after, with Slippy falling under its own gravity and landing. Also clean: the shine tapped in the
air, held and turned on the ground against a Fox, Fox and Super Sonic with the same input, and four level 9 CPUs (two
Slippys, Fox, Super Sonic). The same Slippy and Super Sonic inputs, and four level 10 CPUs, are
clean on an AddressSanitizer build.

There is no unit test: the defect is the layout of `FTStruct`, which the headless tests do not compile.

## Audit hook

Never reach a word through `ftRemixFighterWord` if a vanilla routine of the same action uses it: use the field. The vanilla
structs that shift on LP64 are `fox.speciallw`, `ness.specialhi`, `samus.specialn`, Kirby's Samus copy, `yoshi.specialhi`,
`common.guard` and the Link and Kirby passive vars.
