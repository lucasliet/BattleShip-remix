#pragma once

#include <filesystem>
#include <optional>
#include <string>
#include <vector>

/**
 * portable_mode.h: keeps the save, config, log, textures and mods in a folder chosen by the player (Linux desktop).
 *
 * The chosen folder becomes SHIP_HOME, which libultraship already reads for every data path. See "Portable mode" in
 * docs/remix/build_and_roms.md.
 */

namespace ssb64 {

/** Set to the folder only while the portable mode is on, so SHIP_HOME can be told from one set by the player. */
inline constexpr const char* kPortableHomeVariable = "SSB64_PORTABLE_HOME";

/** Process state the portable folder is resolved from. An unset variable is an empty string. */
struct PortableEnvironment {
    std::string shipHome;         /* SHIP_HOME */
    std::string inheritedHome;    /* SSB64_PORTABLE_HOME, left by the portable game that started this process */
    std::string appImage;         /* APPIMAGE, the .AppImage file */
    std::string userHome;         /* HOME, for a leading ~/ the shell did not expand */
    std::filesystem::path launchDirectory; /* where the player called the game from. Empty when unknown */
    std::filesystem::path executable;
    std::string folderName; /* folder that turns the mode on when it sits next to the game */
};

/**
 * Reads the value of --data-dir <path> or --data-dir=<path>.
 * @param args Command line without the program name.
 * @return The value as typed, or nothing when the flag is absent.
 * @throws std::invalid_argument when the flag has no value.
 */
std::optional<std::string> dataDirArgument(const std::vector<std::string>& args);

/**
 * Chooses the portable folder, without changing anything. A SHIP_HOME set by the player wins over --data-dir, which
 * wins over the folder next to the game. A SHIP_HOME left by another portable game is not the player's and is ignored.
 * @param args Command line without the program name.
 * @param env Process state.
 * @return Absolute path of the folder, or nothing when the usual data folder applies.
 * @throws std::invalid_argument when --data-dir has no value.
 * @throws std::runtime_error when the folder --data-dir names cannot be determined.
 */
std::optional<std::filesystem::path> resolvePortableHome(const std::vector<std::string>& args,
                                                         const PortableEnvironment& env);

/**
 * Creates the folder when it is missing and points SHIP_HOME at it.
 * @param home Absolute path from resolvePortableHome.
 * @throws std::runtime_error when the folder cannot be created or written.
 */
void applyPortableHome(const std::filesystem::path& home);

/**
 * Resolves and applies the portable folder of this process, and clears what another portable game left in the
 * environment. Must run before any data file is opened.
 * @param args Command line without the program name.
 * @param folderName Folder that turns the mode on when it sits next to the game.
 * @return The folder in use, or nothing when the usual data folder applies.
 * @throws std::exception when --data-dir has no value or the folder cannot be used.
 */
std::optional<std::filesystem::path> enablePortableMode(const std::vector<std::string>& args,
                                                        const std::string& folderName);

} // namespace ssb64
