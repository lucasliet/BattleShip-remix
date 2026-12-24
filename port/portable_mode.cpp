#include "portable_mode.h"

#include <cstdlib>
#include <stdexcept>
#include <system_error>

#include <unistd.h>

namespace fs = std::filesystem;

namespace ssb64 {

namespace {

constexpr const char* kDataDirFlag = "--data-dir";
constexpr const char* kShipHomeVariable = "SHIP_HOME";
constexpr const char* kLaunchDirectoryVariable = "SSB64_LAUNCH_DIR";

/**
 * Reads an environment variable.
 * @param name Variable name.
 * @return Its value, or an empty string when unset.
 */
std::string readVariable(const char* name) {
    const char* value = std::getenv(name);
    return value != nullptr ? value : "";
}

/**
 * Makes a path typed by the player absolute. AppRun changes the working directory to the AppImage contents, so there
 * the base is the directory it was called from. OWD is not used: the AppImage runtime leaves it unset without FUSE.
 * @param typed Path as typed.
 * @param env Process state.
 * @return Absolute path without "." parts or a trailing separator.
 */
fs::path absoluteFromLaunch(const std::string& typed, const PortableEnvironment& env) {
    const bool startsAtUserHome = !env.userHome.empty() && (typed == "~" || typed.rfind("~/", 0) == 0);
    const fs::path expanded = startsAtUserHome ? env.userHome + typed.substr(1) : typed;
    const fs::path base = env.launchDirectory.empty() ? env.currentDirectory : fs::path(env.launchDirectory);
    const fs::path absolute = (base / expanded).lexically_normal();
    return absolute.has_filename() ? absolute : absolute.parent_path();
}

} // namespace

std::optional<std::string> dataDirArgument(const std::vector<std::string>& args) {
    const std::string prefix = std::string(kDataDirFlag) + "=";
    for (size_t i = 0; i < args.size(); i++) {
        std::string value;
        if (args[i].rfind(prefix, 0) == 0) {
            value = args[i].substr(prefix.size());
        } else if (args[i] == kDataDirFlag) {
            value = i + 1 < args.size() ? args[i + 1] : "";
        } else {
            continue;
        }
        if (value.empty() || value.rfind("--", 0) == 0) {
            throw std::invalid_argument("--data-dir needs a folder, for example: --data-dir ./my-data");
        }
        return value;
    }
    return std::nullopt;
}

std::optional<fs::path> resolvePortableHome(const std::vector<std::string>& args, const PortableEnvironment& env) {
    const std::optional<std::string> requested = dataDirArgument(args);
    if (!env.shipHome.empty() && env.shipHome != env.inheritedHome) {
        return std::nullopt;
    }
    if (requested) {
        return absoluteFromLaunch(*requested, env);
    }
    for (const fs::path& game : { fs::path(env.appImage), env.executable }) {
        const fs::path candidate = game.parent_path() / env.folderName;
        std::error_code ec;
        /* A broken link or a file counts too: applyPortableHome refuses it instead of using another save. */
        if (candidate.is_absolute() && fs::exists(fs::symlink_status(candidate, ec))) {
            return candidate;
        }
    }
    return std::nullopt;
}

void applyPortableHome(const fs::path& home) {
    std::error_code ec;
    fs::create_directories(home, ec);
    if (!fs::is_directory(home, ec) || access(home.c_str(), W_OK | X_OK) != 0) {
        throw std::runtime_error("Cannot write to the data folder " + home.string() +
                                 ". Choose a folder you can write to, or remove it to use the default one.");
    }
    if (setenv(kShipHomeVariable, home.c_str(), 1) != 0 || setenv(kPortableHomeVariable, home.c_str(), 1) != 0) {
        throw std::runtime_error("Cannot set SHIP_HOME to " + home.string());
    }
}

std::optional<fs::path> enablePortableMode(const std::vector<std::string>& args, const std::string& folderName) {
    std::error_code ec;
    PortableEnvironment env;
    env.shipHome = readVariable(kShipHomeVariable);
    env.inheritedHome = readVariable(kPortableHomeVariable);
    env.appImage = readVariable("APPIMAGE");
    env.launchDirectory = readVariable(kLaunchDirectoryVariable);
    env.userHome = readVariable("HOME");
    env.currentDirectory = fs::current_path(ec);
    env.executable = fs::read_symlink("/proc/self/exe", ec);
    env.folderName = folderName;

    std::optional<fs::path> home = resolvePortableHome(args, env);
    unsetenv(kLaunchDirectoryVariable);
    unsetenv(kPortableHomeVariable);
    if (env.shipHome == env.inheritedHome && !env.shipHome.empty()) {
        unsetenv(kShipHomeVariable);
    }
    if (home) {
        applyPortableHome(*home);
    }
    return home;
}

} // namespace ssb64
