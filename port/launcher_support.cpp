#include "launcher_support.h"

#include <array>
#include <cstdlib>
#include <fstream>
#include <stdexcept>
#include <system_error>
#include <utility>

#ifdef _WIN32
#include "win_utf8.h"
#endif

namespace fs = std::filesystem;

namespace ssb64 {

namespace {

constexpr size_t kHeaderSize = 0x40;
constexpr size_t kNameOffset = 0x20;
constexpr size_t kNameSize = 20;

using RomHeader = std::array<unsigned char, kHeaderSize>;

/**
 * Puts a header in big-endian (.z64) order.
 * @param header Header as read from the file.
 * @return true when the first bytes are the ones of an N64 ROM.
 */
bool normalizeHeader(RomHeader& header) {
    const auto startsWith = [&header](unsigned char a, unsigned char b, unsigned char c, unsigned char d) {
        return header[0] == a && header[1] == b && header[2] == c && header[3] == d;
    };
    if (startsWith(0x80, 0x37, 0x12, 0x40)) {
        return true;
    }
    if (startsWith(0x37, 0x80, 0x40, 0x12)) {
        for (size_t i = 0; i < kHeaderSize; i += 2) {
            std::swap(header[i], header[i + 1]);
        }
        return true;
    }
    if (startsWith(0x40, 0x12, 0x37, 0x80)) {
        for (size_t i = 0; i < kHeaderSize; i += 4) {
            std::swap(header[i], header[i + 3]);
            std::swap(header[i + 1], header[i + 2]);
        }
        return true;
    }
    return false;
}

/**
 * Reads the internal name of a ROM.
 * @param header Header in big-endian order.
 * @return The name without its padding, with "?" in place of bytes that are not printable ASCII.
 */
std::string internalName(const RomHeader& header) {
    std::string name;
    for (size_t i = kNameOffset; i < kNameOffset + kNameSize && header[i] != 0; i++) {
        name += header[i] >= 0x20 && header[i] < 0x7F ? static_cast<char>(header[i]) : '?';
    }
    const size_t last = name.find_last_not_of(' ');
    return last == std::string::npos ? "" : name.substr(0, last + 1);
}

} // namespace

bool isRunByRecompLauncher() {
    const char* value = std::getenv("RECOMPLAUNCHER");
    return value != nullptr && std::string(value) == "1";
}

std::optional<std::string> launcherDataDirectory() {
#ifdef _WIN32
    /* The narrow environment is in the system code page; the port keeps paths as UTF-8. */
    const wchar_t* wide = _wgetenv(L"RECOMPLAUNCHER_DATA");
    const std::string value = wide != nullptr ? WideToUtf8(wide) : "";
#else
    const char* narrow = std::getenv("RECOMPLAUNCHER_DATA");
    const std::string value = narrow != nullptr ? narrow : "";
#endif
    return value.empty() ? std::nullopt : std::optional<std::string>(value);
}

void exportShipHome(const std::string& home) {
#ifdef _WIN32
    const bool isSet = _putenv_s("SHIP_HOME", home.c_str()) == 0;
#else
    const bool isSet = setenv("SHIP_HOME", home.c_str(), 1) == 0;
#endif
    if (!isSet) {
        throw std::runtime_error("Cannot set SHIP_HOME to " + home);
    }
}

std::optional<fs::path> enableLauncherHome() {
    const std::optional<std::string> home = launcherDataDirectory();
    if (!home) {
        return std::nullopt;
    }
    const fs::path logs = fs::path(*home) / "logs";
    std::error_code ec;
    fs::create_directories(logs, ec);
    if (!fs::is_directory(logs, ec)) {
        throw std::runtime_error("Cannot write to the data folder " + *home + " given by RECOMPLAUNCHER_DATA.");
    }
    exportShipHome(*home);
    return logs;
}

LauncherOptions parseLauncherOptions(const std::vector<std::string>& args) {
    const std::string gameFlag = "--game";
    LauncherOptions options;
    for (size_t i = 0; i < args.size(); i++) {
        if (args[i] == "--prepare") {
            options.prepare = true;
            continue;
        }
        const bool hasInlineValue = args[i].rfind(gameFlag + "=", 0) == 0;
        if (!hasInlineValue && args[i] != gameFlag) {
            continue;
        }
        if (hasInlineValue) {
            options.romPath = args[i].substr(gameFlag.size() + 1);
        } else if (i + 1 < args.size()) {
            options.romPath = args[++i];
        }
        if (options.romPath.empty() || options.romPath.rfind("--", 0) == 0) {
            throw std::invalid_argument("--game needs the path of your ROM, for example: --game=/path/to/baserom.remix.z64");
        }
    }
    return options;
}

std::optional<std::string> describeWrongRom(const std::string& romPath, const std::string& expectedName) {
    RomHeader header{};
    std::ifstream rom{ fs::path(romPath), std::ios::binary };
    if (!rom.read(reinterpret_cast<char*>(header.data()), header.size())) {
        return "The file could not be read. Check that it still exists and is your ROM.";
    }
    if (!normalizeHeader(header)) {
        return "This is not a Nintendo 64 ROM (.z64, .n64 or .v64). If it is zipped, unzip it first.";
    }
    const std::string name = internalName(header);
    if (expectedName.empty() || name == expectedName) {
        return std::nullopt;
    }
    if (expectedName == "SMASH REMIX" && name == "SMASH BROTHERS") {
        return "This is the original Super Smash Bros. Make the Smash Remix 2.0.1 ROM from it at "
               "https://smashremix.net/patcher/ and pick that file.";
    }
    return "This ROM is \"" + name + "\". The game needs \"" + expectedName + "\".";
}

} // namespace ssb64
