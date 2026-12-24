# Pause legends: icons left after a reset, texts missing from the second pause on and after the unpause

All were found while comparing the pause with Remix for #28. None of them crashes.

## Icons left on screen after a reset

**Symptom.** With the music and camera legends open (R on the pause screen), A+B+Z+R hid the pause and the legend texts,
but the D-pad, button and C icons stayed over the match until the scene changed, about eight frames later.

**Original behavior.** `gentlemens_reset_` (`TwelveCharBattle.asm`, hook 0x801144D0) hides the display groups 0xF and 0x10
of the legends when the reset is entered outside the 12-Character Battle. In that mode the first press is a request, which
destroys the legends.

**Cause.** `ifRemixGentlemensResetHandleCombo` returned at once outside the 12-Character Battle, without the hide. The vanilla
code after it only hides the pause group.

**Fix.** That branch of `decomp/src/if/ifremixgentlemensreset.c` calls `ifRemixPauseLegendHideMusicAndCamera` before it
returns. The 12-Character Battle paths are unchanged.

**Checked.** VS on Dream Land, reset with the legends open: the icons were drawn for at least seven frames before the fix and
for none after it. A reset with the legends closed is unchanged.

## Texts missing from the second pause on

**Symptom.** After the first unpause of a match, R showed only the icons of the legends, without the texts and the yellow
squares. In the 12-Character Battle the reset request showed its buttons without "Game reset requested by" and the lines
below it.

**Original behavior.** `Pause.asm` `check_legend_toggle_press_` and `gentlemens_reset_` make their strings again in every pause.

**Cause.** The text layer of the pause was made once per battle scene, in the pause link (14).
`ifCommonBattlePauseEjectGObjs` ejects that whole link at the end of a pause, so the layer was gone from the first unpause on.

**Fix.** `ifRemixPauseLegendReset` makes the layer GObj again with `ifRemixTextLayerMakeGObj`. The layer id and its slots
stay those of the scene.

**Checked.** Three pauses in a row in VS and in Break the Targets, and a request in the second pause of a 12-Character
Battle: every text is drawn. The same 12-Character Battle input on the previous build showed the icons alone. The Remix rule
tests pass; no unit test covers these fixes, because they only create and hide game objects.

## Texts gone before the icons after the unpause

**Symptom.** After START ended a pause with the legends open, the texts vanished at once and the icons stayed for the 20
frames the camera takes to return.

**Original behavior.** `unpause_camera_` (`Camera.asm`, hook 0x80114638) destroys the texts and the icons together after that
wait.

**Cause and fix.** The texts must be put every frame and nothing put them during the wait.
`ifCommonBattlePauseRestoreInterfaceAll` now puts the legends and the 12-Character Battle request while it waits.

**Checked.** Unpause with the legends open in VS and with the request open in the 12-Character Battle, before and after the
fix: the texts now stay with the icons until both go when the match resumes.
