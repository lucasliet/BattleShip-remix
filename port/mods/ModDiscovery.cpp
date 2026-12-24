#include "ModDiscovery.h"

#include <string>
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

} // namespace

std::vector<fs::path> modRoots(const fs::path& dataDir, const fs::path& bundleDir) {
    std::error_code ec;
    if (fs::equivalent(dataDir, bundleDir, ec)) {
        return { bundleDir / "mods" };
    }
    return { dataDir / "mods", bundleDir / "mods" };
}

std::vector<fs::path> findModArchives(const std::vector<fs::path>& roots) {
    std::vector<fs::path> archives;
    std::unordered_set<std::string> seen;
    for (const fs::path& root : roots) {
        std::vector<fs::path> found;
        collectModArchives(root, found);
        for (const fs::path& path : found) {
            if (seen.insert(path.lexically_relative(root).generic_string()).second) {
                archives.push_back(path);
            }
        }
    }
    return archives;
}

} // namespace ssb64::mods
