#include <filesystem>
#include <fstream>
#include <iostream>
#include <random>
#include <string>
#include <unordered_set>
#include <vector>

#include "mods/ModDiscovery.h"
#include "mods/ModRegistry.h"

namespace fs = std::filesystem;
using namespace ssb64;

namespace {

int s_failures = 0;

#define CHECK(condition)                                                                     \
    do {                                                                                     \
        if (!(condition)) {                                                                  \
            std::cerr << __FILE__ << ":" << __LINE__ << " CHECK failed: " #condition "\n"; \
            ++s_failures;                                                                    \
        }                                                                                    \
    } while (0)

/** Temporary folder removed at the end of the test. */
struct ScratchDirectory {
    fs::path path;
    ScratchDirectory() {
        path = fs::temp_directory_path() / ("mod_discovery_" + std::to_string(std::random_device{}()));
        fs::create_directories(path);
    }
    ~ScratchDirectory() { fs::remove_all(path); }
};

void addFolderMod(const fs::path& folder) {
    fs::create_directories(folder);
    std::ofstream(folder / "manifest.json") << "{}";
}

void testModsOfEitherRoot() {
    ScratchDirectory scratch;
    addFolderMod(scratch.path / "data/mods/OnlyData");
    addFolderMod(scratch.path / "bundle/mods/items/OnlyBundle");
    const auto roots = mods::modRoots(scratch.path / "data", scratch.path / "bundle");
    const std::vector<fs::path> expected = { scratch.path / "data/mods/OnlyData",
                                             scratch.path / "bundle/mods/items/OnlyBundle" };
    CHECK(mods::findModArchives(roots) == expected);
}

void testDataModWinsOverBundle() {
    ScratchDirectory scratch;
    addFolderMod(scratch.path / "data/mods/Same");
    addFolderMod(scratch.path / "bundle/mods/Same");
    const auto roots = mods::modRoots(scratch.path / "data", scratch.path / "bundle");
    const std::vector<fs::path> expected = { scratch.path / "data/mods/Same" };
    CHECK(mods::findModArchives(roots) == expected);
    const std::vector<fs::path> shadowed = { scratch.path / "bundle/mods/Same" };
    CHECK(mods::findShadowedModArchives(roots) == shadowed);
}

void testModAddedLaterShadowsTheBundle() {
    ScratchDirectory scratch;
    addFolderMod(scratch.path / "bundle/mods/Same");
    addFolderMod(scratch.path / "bundle/mods/Other");
    const auto roots = mods::modRoots(scratch.path / "data", scratch.path / "bundle");
    CHECK(mods::findShadowedModArchives(roots).empty());
    addFolderMod(scratch.path / "data/mods/Same");
    const std::vector<fs::path> shadowed = { scratch.path / "bundle/mods/Same" };
    CHECK(mods::findShadowedModArchives(roots) == shadowed);
    fs::remove_all(scratch.path / "data/mods/Same");
    CHECK(mods::findShadowedModArchives(roots).empty());
}

void testSameRootIsSearchedOnce() {
    ScratchDirectory scratch;
    addFolderMod(scratch.path / "game/mods/Mod");
    fs::create_directory_symlink(scratch.path / "game", scratch.path / "link");
    const auto roots = mods::modRoots(scratch.path / "link", scratch.path / "game");
    const std::vector<fs::path> expected = { scratch.path / "game/mods/Mod" };
    CHECK(mods::findModArchives(roots) == expected);
    CHECK(mods::findShadowedModArchives(roots).empty());
}

void testOnlyModFilesAreFound() {
    ScratchDirectory scratch;
    fs::create_directories(scratch.path / "mods/textures");
    std::ofstream(scratch.path / "mods/textures/a.png") << "x";
    std::ofstream(scratch.path / "mods/pack.o2r") << "x";
    const std::vector<fs::path> expected = { scratch.path / "mods/pack.o2r" };
    CHECK(mods::findModArchives({ scratch.path / "mods", scratch.path / "missing" }) == expected);
}

void testDataCodeModShadowsBundleByManifestName() {
    const std::vector<mods::MountedCodeMod> mounted = {
        { "bundle/mods/OldCopy.zip", "Demo Mod", false },
        { "bundle/mods/Unrelated", "Other Mod", false },
        { "bundle/mods/Unnamed", "", false },
        { "data/mods/TestMod", "Demo Mod", true },
        { "data/mods/AnotherCopy", "Demo Mod", true },
        { "data/mods/Unnamed", "", true },
    };

    const auto shadowed = mods::findShadowedCodeMods(mounted);

    const std::unordered_set<std::string> expected = { "bundle/mods/OldCopy.zip" };
    CHECK(shadowed == expected);
    CHECK(mods::findShadowedCodeMods({ mounted.front() }).empty());
}

void testReplacedCopyNeedsHotReload() {
    using mods::ModState;
    const int bundleCopy = 0;
    const int dataCopy = 0;

    CHECK(mods::codeModState(&dataCopy, nullptr, nullptr) == ModState::NotLoaded);
    CHECK(mods::codeModState(&dataCopy, &dataCopy, &dataCopy) == ModState::Loaded);
    CHECK(mods::codeModState(&dataCopy, &bundleCopy, &dataCopy) == ModState::PendingReload);
    CHECK(mods::codeModState(&dataCopy, &bundleCopy, &bundleCopy) == ModState::NotLoaded);
}

} // namespace

int main() {
    testModsOfEitherRoot();
    testDataModWinsOverBundle();
    testModAddedLaterShadowsTheBundle();
    testSameRootIsSearchedOnce();
    testOnlyModFilesAreFound();
    testDataCodeModShadowsBundleByManifestName();
    testReplacedCopyNeedsHotReload();
    if (s_failures != 0) {
        std::cerr << s_failures << " check(s) failed\n";
        return 1;
    }
    std::cout << "mod discovery tests passed\n";
    return 0;
}
