#pragma once

#include <filesystem>
#include <optional>
#include <string>
#include <vector>

/**
 * launcher_support.h: what the game does differently when an external launcher starts it (desktop).
 *
 * RecompLauncher sets RECOMPLAUNCHER=1 and RECOMPLAUNCHER_DATA=<folder>. Without them nothing here changes the game.
 * See "RecompLauncher" in docs/remix/build_and_roms.md.
 */

namespace ssb64 {

/** Command line options for launchers and scripts. */
struct LauncherOptions {
    bool prepare = false; /* --prepare: extract the assets without a window and exit */
    std::string romPath;  /* --game <path> or --game=<path>, empty when absent */
};

/**
 * Tells whether RecompLauncher started the game. It installs the releases itself, so the game must not update.
 * @return true when RECOMPLAUNCHER is 1.
 */
bool isRunByRecompLauncher();

/**
 * Reads the folder RecompLauncher keeps this game's files in.
 * @return RECOMPLAUNCHER_DATA as UTF-8, or nothing when it is unset or empty.
 */
std::optional<std::string> launcherDataDirectory();

/**
 * Points SHIP_HOME, which libultraship reads for every data path, at the launcher's folder. It wins over the portable
 * mode and over a SHIP_HOME that was already set. Must run before any data file is opened.
 * @return Path of the folder for ssb64.log, or nothing when the launcher gave no folder.
 * @throws std::runtime_error when the folder cannot be created or SHIP_HOME cannot be set.
 */
std::optional<std::filesystem::path> enableLauncherHome();

/**
 * Sets SHIP_HOME for this process.
 * @param home UTF-8 path.
 * @throws std::runtime_error when the variable cannot be set.
 */
void exportShipHome(const std::string& home);

/**
 * Reads --prepare and --game. Other arguments are left alone.
 * @param args Command line without the program name.
 * @return The options found.
 * @throws std::invalid_argument when --game has no value.
 */
LauncherOptions parseLauncherOptions(const std::vector<std::string>& args);

/**
 * Checks the header of a ROM in any byte order (.z64, .n64, .v64).
 * @param romPath UTF-8 path of the ROM.
 * @param expectedName Internal name the build needs, or empty to accept any N64 ROM.
 * @return Why the ROM cannot be used, in words for the player, or nothing when the header is right.
 */
std::optional<std::string> describeWrongRom(const std::string& romPath, const std::string& expectedName);

} // namespace ssb64
