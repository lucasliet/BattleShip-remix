#pragma once

#include <filesystem>
#include <string>
#include <unordered_set>
#include <vector>

#include "../launcher_support.h"

/** ModDiscovery.h: finds the mods on disk, without mounting them. */

namespace ssb64::mods {

/**
 * Tells whether mods/ and .tcc/ are also searched in the data folder. On Linux always: the AppImage has no writable
 * folder next to the executable. Elsewhere only when a launcher chose the data folder.
 * @return true when the data folder is searched before the folder of the executable.
 */
inline bool searchesDataDir() {
#if defined(__linux__)
    return true;
#else
    return ssb64::launcherDataDirectory().has_value();
#endif
}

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

/** A mounted code mod and its manifest identity. */
struct MountedCodeMod {
    std::string archivePath;
    std::string name;
    bool fromDataDir;
};

/**
 * Finds bundled code mods whose manifest name is already provided by a data-directory mod.
 * @param mountedMods Code mods mounted from the data and bundle roots.
 * @return Paths of bundled duplicates, regardless of the order in which they were mounted.
 */
std::unordered_set<std::string> findShadowedCodeMods(const std::vector<MountedCodeMod>& mountedMods);

} // namespace ssb64::mods
