#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>

#include <unistd.h>

#include "launcher_support.h"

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
        std::string pattern = (fs::temp_directory_path() / "launcher_support_XXXXXX").string();
        path = mkdtemp(pattern.data());
    }
    ~ScratchDirectory() { fs::remove_all(path); }
};

/** Writes a ROM header whose bytes are swapped in groups of the given size (1 = .z64, 2 = .v64, 4 = .n64). */
std::string writeRom(const fs::path& path, const std::string& name, size_t groupSize) {
    std::string header(0x40, '\0');
    header.replace(0, 4, "\x80\x37\x12\x40", 4);
    header.replace(0x20, 20, std::string(20, ' '));
    header.replace(0x20, name.size(), name);
    std::string stored = header;
    for (size_t i = 0; i < header.size(); i++) {
        stored[i] = header[i - i % groupSize + groupSize - 1 - i % groupSize];
    }
    std::ofstream(path, std::ios::binary) << stored;
    return path.string();
}

void testLauncherIsDetectedOnlyByItsVariable() {
    unsetenv("RECOMPLAUNCHER");
    CHECK(!isRunByRecompLauncher());
    setenv("RECOMPLAUNCHER", "0", 1);
    CHECK(!isRunByRecompLauncher());
    setenv("RECOMPLAUNCHER", "1", 1);
    CHECK(isRunByRecompLauncher());
    unsetenv("RECOMPLAUNCHER");
}

void testNothingChangesWithoutTheLauncherFolder() {
    unsetenv("RECOMPLAUNCHER_DATA");
    unsetenv("SHIP_HOME");
    CHECK(!enableLauncherHome());
    CHECK(std::getenv("SHIP_HOME") == nullptr);
    setenv("RECOMPLAUNCHER_DATA", "", 1);
    CHECK(!enableLauncherHome());
    unsetenv("RECOMPLAUNCHER_DATA");
}

void testLauncherFolderWinsOverShipHome() {
    const ScratchDirectory scratch;
    const std::string data = (scratch.path / "recomp data").string();
    setenv("SHIP_HOME", "/another/place", 1);
    setenv("RECOMPLAUNCHER_DATA", data.c_str(), 1);
    CHECK(enableLauncherHome() == fs::path(data) / "logs");
    CHECK(std::getenv("SHIP_HOME") == data);
    CHECK(fs::is_directory(fs::path(data) / "logs"));
    unsetenv("RECOMPLAUNCHER_DATA");
    unsetenv("SHIP_HOME");
}

void testUnusableLauncherFolderStops() {
    const ScratchDirectory scratch;
    const fs::path file = scratch.path / "file";
    std::ofstream(file) << "x";
    setenv("RECOMPLAUNCHER_DATA", file.c_str(), 1);
    bool threw = false;
    try {
        enableLauncherHome();
    } catch (const std::runtime_error&) {
        threw = true;
    }
    CHECK(threw);
    CHECK(std::getenv("SHIP_HOME") == nullptr);
    unsetenv("RECOMPLAUNCHER_DATA");
}

void testOptionsAreRead() {
    CHECK(!parseLauncherOptions({}).prepare);
    CHECK(parseLauncherOptions({ "--data-dir", "x" }).romPath.empty());
    const LauncherOptions inlineValue = parseLauncherOptions({ "--prepare", "--game=/a b/rom.z64" });
    CHECK(inlineValue.prepare);
    CHECK(inlineValue.romPath == "/a b/rom.z64");
    CHECK(parseLauncherOptions({ "--game", "rom.z64" }).romPath == "rom.z64");
}

void testGameWithoutValueIsRefused() {
    for (const std::vector<std::string>& args :
         { std::vector<std::string>{ "--game" }, { "--game=" }, { "--game", "--prepare" } }) {
        bool threw = false;
        try {
            parseLauncherOptions(args);
        } catch (const std::invalid_argument&) {
            threw = true;
        }
        CHECK(threw);
    }
}

void testRomIsAcceptedInEveryByteOrder() {
    const ScratchDirectory scratch;
    for (const size_t groupSize : { 1, 2, 4 }) {
        CHECK(!describeWrongRom(writeRom(scratch.path / "rom", "SMASH REMIX", groupSize), "SMASH REMIX"));
    }
}

void testWrongRomIsExplained() {
    const ScratchDirectory scratch;
    const auto vanilla = describeWrongRom(writeRom(scratch.path / "us", "SMASH BROTHERS", 2), "SMASH REMIX");
    CHECK(vanilla && vanilla->find("smashremix.net/patcher") != std::string::npos);
    const auto other = describeWrongRom(writeRom(scratch.path / "other", "OTHER GAME", 1), "SMASH REMIX");
    CHECK(other && other->find("OTHER GAME") != std::string::npos);
    CHECK(!describeWrongRom((scratch.path / "other").string(), ""));
    std::ofstream(scratch.path / "text") << std::string(100, 'a');
    CHECK(describeWrongRom((scratch.path / "text").string(), "SMASH REMIX"));
    CHECK(describeWrongRom((scratch.path / "missing").string(), "SMASH REMIX"));
}

} // namespace

int main() {
    testLauncherIsDetectedOnlyByItsVariable();
    testNothingChangesWithoutTheLauncherFolder();
    testLauncherFolderWinsOverShipHome();
    testUnusableLauncherFolderStops();
    testOptionsAreRead();
    testGameWithoutValueIsRefused();
    testRomIsAcceptedInEveryByteOrder();
    testWrongRomIsExplained();
    if (s_failures != 0) {
        std::cerr << s_failures << " check(s) failed\n";
        return 1;
    }
    std::cout << "launcher support tests passed\n";
    return 0;
}
