#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

#include <unistd.h>

#include "portable_mode.h"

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

const std::string kFolder = "Game-data";

/** Temporary folder removed at the end of the test. */
struct ScratchDirectory {
    fs::path path;
    ScratchDirectory() {
        std::string pattern = (fs::temp_directory_path() / "portable_mode_XXXXXX").string();
        path = mkdtemp(pattern.data());
    }
    ~ScratchDirectory() { fs::remove_all(path); }
};

/** State of an AppImage at <root>/usb called from <root>/home, with the game mounted at <root>/mount. */
PortableEnvironment appImageEnvironment(const fs::path& root) {
    fs::create_directories(root / "usb");
    fs::create_directories(root / "mount/usr/bin");
    PortableEnvironment env;
    env.appImage = (root / "usb/Game.AppImage").string();
    env.launchDirectory = (root / "home").string();
    env.currentDirectory = root / "mount";
    env.executable = root / "mount/usr/bin/Game";
    env.folderName = kFolder;
    return env;
}

template <typename Exception, typename Function> bool throws(Function function) {
    try {
        function();
    } catch (const Exception&) {
        return true;
    }
    return false;
}

void testNoFolderKeepsDefault() {
    ScratchDirectory scratch;
    CHECK(!resolvePortableHome({}, appImageEnvironment(scratch.path)));
    CHECK(!resolvePortableHome({ "--other" }, appImageEnvironment(scratch.path)));
}

void testModsFolderAloneKeepsDefault() {
    ScratchDirectory scratch;
    const PortableEnvironment env = appImageEnvironment(scratch.path);
    fs::create_directories(scratch.path / "usb/mods");
    CHECK(!resolvePortableHome({}, env));
}

void testFolderNextToAppImage() {
    ScratchDirectory scratch;
    const PortableEnvironment env = appImageEnvironment(scratch.path);
    fs::create_directories(scratch.path / "usb" / kFolder);
    CHECK(resolvePortableHome({}, env) == scratch.path / "usb" / kFolder);
}

void testFolderNextToBinary() {
    ScratchDirectory scratch;
    PortableEnvironment env = appImageEnvironment(scratch.path);
    env.appImage.clear();
    env.launchDirectory.clear();
    fs::create_directories(scratch.path / "mount/usr/bin" / kFolder);
    CHECK(resolvePortableHome({}, env) == scratch.path / "mount/usr/bin" / kFolder);
}

void testPlayerShipHomeWins() {
    ScratchDirectory scratch;
    PortableEnvironment env = appImageEnvironment(scratch.path);
    fs::create_directories(scratch.path / "usb" / kFolder);
    env.shipHome = "/custom";
    CHECK(!resolvePortableHome({}, env));
    CHECK(!resolvePortableHome({ "--data-dir", "/other" }, env));
}

void testFlagWinsOverFolder() {
    ScratchDirectory scratch;
    const PortableEnvironment env = appImageEnvironment(scratch.path);
    fs::create_directories(scratch.path / "usb" / kFolder);
    CHECK(resolvePortableHome({ "--data-dir", "/other" }, env) == fs::path("/other"));
    CHECK(resolvePortableHome({ "--data-dir=/other/" }, env) == fs::path("/other"));
}

void testRelativeFlagIsAbsolute() {
    ScratchDirectory scratch;
    PortableEnvironment env = appImageEnvironment(scratch.path);
    CHECK(resolvePortableHome({ "--data-dir", "." }, env) == scratch.path / "home");
    CHECK(resolvePortableHome({ "--data-dir", "../save" }, env) == scratch.path / "save");
    env.appImage.clear();
    CHECK(resolvePortableHome({ "--data-dir", "save" }, env) == scratch.path / "mount/save");
}

void testFlagWithoutValueIsRejected() {
    CHECK(throws<std::invalid_argument>([] { resolvePortableHome({ "--data-dir" }, {}); }));
    CHECK(throws<std::invalid_argument>([] { resolvePortableHome({ "--data-dir=" }, {}); }));
    CHECK(throws<std::invalid_argument>([] { resolvePortableHome({ "--data-dir", "--other" }, {}); }));
}

void testRestartKeepsPortableHome() {
    ScratchDirectory scratch;
    PortableEnvironment env = appImageEnvironment(scratch.path);
    env.shipHome = "/portable";
    env.inheritedHome = "/portable";
    CHECK(resolvePortableHome({}, env) == fs::path("/portable"));
    CHECK(resolvePortableHome({ "--data-dir", "/other" }, env) == fs::path("/other"));
    env.shipHome = "/custom";
    CHECK(!resolvePortableHome({}, env));
}

void testApplyCreatesFolderAndSetsShipHome() {
    ScratchDirectory scratch;
    const fs::path home = scratch.path / "a/b";
    applyPortableHome(home);
    CHECK(fs::is_directory(home));
    CHECK(std::getenv("SHIP_HOME") == home.string());
    CHECK(std::getenv("SSB64_PORTABLE_HOME") == home.string());
}

void testApplyRejectsUnusableFolder() {
    ScratchDirectory scratch;
    std::ofstream(scratch.path / "file") << "x";
    CHECK(throws<std::runtime_error>([&] { applyPortableHome(scratch.path / "file"); }));
    CHECK(throws<std::runtime_error>([&] { applyPortableHome(scratch.path / "file/below"); }));
    CHECK(throws<std::runtime_error>([] { applyPortableHome("/proc/portable"); }));
}

} // namespace

int main() {
    testNoFolderKeepsDefault();
    testModsFolderAloneKeepsDefault();
    testFolderNextToAppImage();
    testFolderNextToBinary();
    testPlayerShipHomeWins();
    testFlagWinsOverFolder();
    testRelativeFlagIsAbsolute();
    testFlagWithoutValueIsRejected();
    testRestartKeepsPortableHome();
    testApplyCreatesFolderAndSetsShipHome();
    testApplyRejectsUnusableFolder();
    if (s_failures != 0) {
        std::cerr << s_failures << " check(s) failed\n";
        return 1;
    }
    std::cout << "portable mode tests passed\n";
    return 0;
}
