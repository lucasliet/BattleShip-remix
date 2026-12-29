# C mods never loaded in the Linux AppImage

**Symptom.** A C mod in the folder that **Open Mods Folder** opens was ignored by the AppImage. Texture packs in the same
folder worked. Found while adding the portable mode (#27).

**Root cause.** Two independent gaps:

- `MountModsDir` (`port/port.cpp`) searched only `mods/` next to the executable. In an AppImage that is the read-only
  mount, where the player cannot put anything.
- A mounted mod still could not compile. The TinyCC runtime (`.tcc/include`, `.tcc/lib/libtcc1.a`) was looked up only in
  the data folder, and `scripts/package-linux.sh` did not package it.

**Fix.**

- On Linux, `port/mods/ModDiscovery.{h,cpp}` searches the data folder first and then the folder of the executable. A mod at the same
  relative path in both is taken from the data folder. When both are the same folder, as in a development build, it is
  searched once.
- The same priority holds at runtime. **Rescan** and **Hot Reload** unmount a mod of the executable's folder when a copy at
  the same relative path was added to the data folder (`findShadowedModArchives`), and mount it again when the copy is
  deleted. The first version of the fix left both mounted until a restart. After a **Rescan** the code already loaded keeps
  running until a **Hot Reload**, as before.
- Issue #36: C mods with the same manifest `name` also follow this priority, even if their archive paths differ. The script
  loader keys modules by that name, so previously the later bundled copy replaced the one from the data folder. New
  archives are read before joining the live filesystem. Rescan removes an already mounted bundled duplicate, and removing
  the data copy makes the bundled one available again. The replaced archive is closed when it is unmounted, so its `.zip`
  can be deleted or overwritten while the game runs. Until the **Hot Reload**, the Script Mods page shows the new copy as
  "reload needed" instead of "LOADED": the script loader now records the archive each running mod came from
  (`ScriptLoader::GetLoadedArchive`), and the page compares it with the mounted one (`codeModState`). The
  same label marks a second copy in the same folder that a Hot Reload would switch to. A failed Hot Reload also updates
  the page.
- On Linux, `.tcc` is resolved in the data folder and then next to the executable. The AppImage ships it in `usr/bin/.tcc` with the
  TinyCC license, and packaging fails when it is missing.

**Side effect.** A `.zip` texture pack in the data folder's `mods/` is now also mounted as an archive, as already happened
to one next to the executable. The texture pack reader still indexes it.

**Source parity.** Host file handling only. No game rule changes.

**Validation.** Linux, offscreen, 420 frames of a VS match with the mod of `workspace/template`. The AppImage of
`scripts/package-linux.sh` mounted, compiled and ran it from the data folder (`[DemoMod] init OK` and its heartbeats), alone
and next to a `.zip` pack of 3000 textures, which was still indexed. A development build with the mod next to the
executable mounted it once. With the menu open in a match, adding a copy to the data folder and pressing **Hot Reload**
left only the copy mounted and running, and deleting it brought the first one back; **Rescan** gave the same mounts, also
for a `.zip` without a manifest. Unit tests: `cmake --build <build> --target run_mod_discovery_tests`. Windows and macOS were
not run.

**Issue #36 validation.** A Linux development build ran 120 VS frames offscreen at 640 × 480 with a data folder mod and a
bundled ZIP under different names. The data copy initialized with an explicit `SHIP_HOME` and with `--data-dir`. With
the data copy absent, the ZIP initialized. All three runs exited cleanly and wrote identical save bytes. In a separate
offscreen run, the Rescan and Hot Reload callbacks were invoked under GDB after adding the data copy, then Hot Reload was
invoked again after removing it. The initialized copy changed from bundle to data and back to bundle. The same sequence with
a Rescan before each Hot Reload, before and after the last change: the replaced ZIP stayed open and the new copy showed
"LOADED" while the old one ran; now the ZIP is closed right after the Rescan and the page shows "reload needed" until the
Hot Reload. Two copies in one folder and a copy that fails to compile were also checked. The save bytes match a run
without mods. The Android arm64 native target compiled. Windows and macOS launcher runtime behavior remains unverified.

**RecompLauncher.** When it starts the game, the same search and `.tcc` lookup apply on Windows and macOS too, with the
launcher's folder as the data folder (`searchesDataDir`).

**Open.** Without the launcher, Windows and macOS keep searching C mods only next to the executable. The macOS `.app` does
not ship `.tcc`, so C mods do not compile there.
