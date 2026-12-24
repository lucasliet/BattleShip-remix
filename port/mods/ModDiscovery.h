#pragma once

#include <filesystem>
#include <vector>

/** ModDiscovery.h: finds the mods on disk, without mounting them. */

namespace ssb64::mods {

/** The data folder is searched on Linux only: the AppImage has no writable folder next to the executable. */
#if defined(__linux__)
inline constexpr bool kSearchesDataDir = true;
#else
inline constexpr bool kSearchesDataDir = false;
#endif

/**
 * Lists the mods/ folders to search, the first one winning when a mod is in both.
 * @param dataDir Data folder of the app.
 * @param bundleDir Folder of the executable.
 * @return The mods/ folder of each one, or only the one of bundleDir when both are the same folder.
 */
std::vector<std::filesystem::path> modRoots(const std::filesystem::path& dataDir,
                                            const std::filesystem::path& bundleDir);

/**
 * Finds every mod under the given folders: any folder holding a manifest.json and any .o2r, .otr or .zip file.
 * Other folders are categories and are searched too.
 * @param roots Folders from modRoots. A missing one is skipped.
 * @return Mod paths. A mod at the same relative path as one of an earlier root is left out.
 */
std::vector<std::filesystem::path> findModArchives(const std::vector<std::filesystem::path>& roots);

/**
 * Finds the mods that findModArchives leaves out because an earlier root has one at the same relative path.
 * @param roots Folders from modRoots. A missing one is skipped.
 * @return Mod paths, always empty for a single root.
 */
std::vector<std::filesystem::path> findShadowedModArchives(const std::vector<std::filesystem::path>& roots);

} // namespace ssb64::mods
