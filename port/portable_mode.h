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

/** Process state the portable folder is resolved from. An unset variable is an empty string. */
struct PortableEnvironment {
    std::string shipHome;         /* SHIP_HOME */
    std::string inheritedHome;    /* SSB64_PORTABLE_HOME, left by a portable run that restarted itself */
    std::string appImage;         /* APPIMAGE, the .AppImage file */
    std::string launchDirectory;  /* OWD, the directory the AppImage was called from */
    std::filesystem::path currentDirectory;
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
 * wins over the folder of a restarted run, which wins over the folder next to the game.
 * @param args Command line without the program name.
 * @param env Process state.
 * @return Absolute path of the folder, or nothing when the usual data folder applies.
 * @throws std::invalid_argument when --data-dir has no value.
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
 * Resolves and applies the portable folder of this process. Must run before any data file is opened.
 * @param args Command line without the program name.
 * @param folderName Folder that turns the mode on when it sits next to the game.
 * @return The folder in use, or nothing when the usual data folder applies.
 * @throws std::exception when --data-dir has no value or the folder cannot be used.
 */
std::optional<std::filesystem::path> enablePortableMode(const std::vector<std::string>& args,
                                                        const std::string& folderName);

} // namespace ssb64
