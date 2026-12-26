#pragma once

#include <string>

namespace ssb64 {

struct ExtractionResult {
    bool success = false;
    std::string outputPath;
    std::string error;
    std::string logPath;
};

/* Ensure BattleShip.o2r exists at `target_o2r_path`. If it doesn't, locate a
 * ROM (.z64 / .n64 / .v64), config.yml + yamls/us, and invoke the standalone
 * Torch executable to build the archive. */
// silent=true suppresses native SDL_ShowSimpleMessageBox popups. The
// ImGui wizard sets this so failures land in the wizard's own status
// line instead of an alien-looking second dialog.
ExtractionResult ExtractAssetsIfNeeded(const std::string& target_o2r_path, bool silent = false,
                                       const std::string& romOverridePath = {});

/**
 * Tells whether the archive exists and was extracted by the asset pipeline this binary needs.
 * @param target_o2r_path Path of the archive.
 * @return true when no extraction is needed.
 */
bool IsGameArchiveCurrent(const std::string& target_o2r_path);

/**
 * Extracts the archive without a window, for launchers (--prepare). Prints "progress <0..1> <text>" lines, and
 * "wrong-input game <reason>" when the ROM is not the one the build needs. Needs SHIP_HOME set.
 * @param romPath ROM to extract, or empty to look for it in the usual folders.
 * @return Process exit code: 0 when the archive is ready.
 */
int RunPrepareCommand(const std::string& romPath);

/* Drive an ImGui first-run wizard until either:
 *   - the user provides a ROM and extraction succeeds (returns true,
 *     target_o2r_path now exists), or
 *   - the user closes the window / picks Quit (returns false, caller
 *     should exit).
 *
 * Requires Window/Gui already initialized. Spins its own pre-gameloop
 * render loop using gui->StartDraw() / window->RunGuiOnly() / gui->EndDraw().
 */
bool RunFirstRunWizard(const std::string& target_o2r_path);

} // namespace ssb64
