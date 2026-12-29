#include "ModDiscovery.h"

#include <string>
#include <string_view>
#include <system_error>
#include <unordered_set>

namespace fs = std::filesystem;

namespace ssb64::mods {

namespace {

/**
 * Tells whether a directory entry is a mod.
 * @param entry Entry of a mods/ folder.
 * @return true for a folder with a manifest.json or a packaged archive.
 */
bool isModArchive(const fs::directory_entry& entry) {
    std::error_code ec;
    if (entry.is_directory(ec)) {
        return fs::exists(entry.path() / "manifest.json", ec);
    }
    const std::string ext = entry.path().extension().string();
    return entry.is_regular_file(ec) && (ext == ".o2r" || ext == ".otr" || ext == ".zip");
}

/**
 * Appends the mods under a folder, searching category folders.
 * @param dir Folder to search.
 * @param found List to append to.
 */
void collectModArchives(const fs::path& dir, std::vector<fs::path>& found) {
    std::error_code ec;
    for (const auto& entry : fs::directory_iterator(dir, ec)) {
        if (isModArchive(entry)) {
            found.push_back(entry.path());
        } else if (entry.is_directory(ec)) {
            collectModArchives(entry.path(), found);
        }
    }
}

/** Mods of every root, split by whether they are the first one at their relative path. */
struct ModsByPriority {
    std::vector<fs::path> winners;
    std::vector<fs::path> shadowed;
};

/**
 * Searches the roots in order.
 * @param roots Folders from modRoots.
 * @return Every mod found.
 */
ModsByPriority searchRoots(const std::vector<fs::path>& roots) {
    ModsByPriority mods;
    std::unordered_set<std::string> seen;
    for (const fs::path& root : roots) {
        std::vector<fs::path> found;
        collectModArchives(root, found);
        for (const fs::path& path : found) {
            const bool isFirst = seen.insert(path.lexically_relative(root).generic_string()).second;
            (isFirst ? mods.winners : mods.shadowed).push_back(path);
        }
    }
    return mods;
}

} // namespace

std::vector<fs::path> modRoots(const fs::path& dataDir, const fs::path& bundleDir) {
    std::error_code ec;
    if (fs::equivalent(dataDir, bundleDir, ec)) {
        return { bundleDir / "mods" };
    }
    return { dataDir / "mods", bundleDir / "mods" };
}

std::vector<fs::path> findModArchives(const std::vector<fs::path>& roots) {
    return searchRoots(roots).winners;
}

std::vector<fs::path> findShadowedModArchives(const std::vector<fs::path>& roots) {
    return searchRoots(roots).shadowed;
}

std::unordered_set<std::string> findShadowedCodeMods(const std::vector<MountedCodeMod>& mountedMods) {
    std::unordered_set<std::string_view> dataModNames;
    for (const auto& mod : mountedMods) {
        if (mod.fromDataDir && !mod.name.empty()) {
            dataModNames.insert(mod.name);
        }
    }

    std::unordered_set<std::string> shadowed;
    for (const auto& mod : mountedMods) {
        if (!mod.fromDataDir && dataModNames.contains(mod.name)) {
            shadowed.insert(mod.archivePath);
        }
    }
    return shadowed;
}

} // namespace ssb64::mods
