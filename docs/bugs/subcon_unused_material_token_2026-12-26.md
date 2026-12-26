# "invalid/stale token 0x6DFD6DFD" on Subcon (#26 log)

**Symptom.** A log attached to #26 has `RelocPointerTable: invalid/stale token 0x6DFD6DFD` from `objdisplay.c`, once per
frame during one 1P match. Nothing wrong was reported on screen.

**Reproduction.** Any match on Subcon (`SSB64_VS_STAGE=157`) logs the same value. Subcon is a stage option of Remix 1P for
Peach and for Luigi (`SinglePlayerModes.asm`), so a 1P run can land on it.

**Cause.** One material of the stage file (3615, `SUBCON_STAGE`) has its texture list pointing at the start of the file,
which holds pixels: `6DFD 6DFD` is a light blue in RGBA5551. The original data is like that. `gcDrawMObjForDObj` reads the
first entry, finds that it is not a pointer and leaves the texture command out.

**Effect.** None. The model that owns the material (display list at 0x13CD0) only sets the palette and texture state: it
never branches to segment 0x0E, where the material commands are, so neither the console nor the port runs them.

**Decision.** No code change. The error stays in the log (one line every 1024 misses) because the same message is the
sign of a real problem elsewhere.
