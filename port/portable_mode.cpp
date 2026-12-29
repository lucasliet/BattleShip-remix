#include "portable_mode.h"

#include <algorithm>
#include <cstdlib>
#include <stdexcept>
#include <system_error>

#include <unistd.h>

namespace fs = std::filesystem;

namespace ssb64 {

namespace {

constexpr const char* kDataDirFlag = "--data-dir";
constexpr const char* kDataDirAssignment = "--data-dir=";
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
 * Finds the directory the player called the game from. AppRun changes the working directory to the AppImage contents, so
 * it passes the original one. OWD is not used: the AppImage runtime leaves it unset without FUSE.
 * @return The directory, or an empty path when AppRun or the system could not tell it.
 */
fs::path readLaunchDirectory() {
    const char* fromAppRun = std::getenv(kLaunchDirectoryVariable);
    std::error_code ec;
    return fromAppRun != nullptr ? fs::path(fromAppRun) : fs::current_path(ec);
}

/**
 * Removes the "." and ".." parts of a path as the system does: ".." is the parent of the folder a link points to.
 * @param path Absolute path.
 * @return Absolute path without those parts or a trailing separator.
 * @throws std::runtime_error when ".." follows a folder that does not exist.
 */
fs::path resolveDotParts(const fs::path& path) {
    fs::path resolved = path.root_path();
    for (const fs::path& part : path.relative_path()) {
        if (part.empty() || part == ".") {
            continue;
        }
        if (part != "..") {
            resolved /= part;
            continue;
        }
        std::error_code ec;
        const fs::path target = fs::canonical(resolved, ec);
        if (ec || !fs::is_directory(target, ec)) {
            throw std::runtime_error("Cannot use --data-dir " + path.string() + ": the folder " + resolved.string() +
                                     " does not exist.");
        }
        resolved = target.parent_path();
    }
    return resolved;
}

/**
 * Makes a path typed by the player absolute.
 * @param typed Path as typed.
 * @param env Process state.
 * @return Absolute path without "." or ".." parts.
 * @throws std::runtime_error when the folder it names cannot be determined.
 */
fs::path absoluteFromLaunch(const std::string& typed, const PortableEnvironment& env) {
    const bool startsAtUserHome = !env.userHome.empty() && (typed == "~" || typed.rfind("~/", 0) == 0);
    const fs::path expanded = startsAtUserHome ? env.userHome + typed.substr(1) : typed;
    std::error_code ec;
    if (expanded.is_relative() && !(env.launchDirectory.is_absolute() && fs::is_directory(env.launchDirectory, ec))) {
        throw std::runtime_error("Cannot use --data-dir " + typed +
                                 ": the folder the game was called from is unknown. Use an absolute path.");
    }
    return resolveDotParts(env.launchDirectory / expanded);
}

/**
 * Reads the portable folder argument when it applies to this launch.
 * @param args Command line without the program name.
 * @return The folder as typed, or no value when the flag is absent.
 * @throws std::invalid_argument when the flag has no value.
 */
std::optional<std::string> dataDirArgument(const std::vector<std::string>& args) {
    const std::string prefix = kDataDirAssignment;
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

} // namespace

bool hasDataDirArgument(const std::vector<std::string>& args) {
    return std::any_of(args.begin(), args.end(), [](const std::string& arg) {
        return arg == kDataDirFlag || arg.starts_with(kDataDirAssignment);
    });
}

std::optional<fs::path> resolvePortableHome(const std::vector<std::string>& args, const PortableEnvironment& env) {
    if (!env.shipHome.empty() && env.shipHome != env.inheritedHome) {
        return std::nullopt;
    }
    if (const auto requested = dataDirArgument(args)) {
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
    env.userHome = readVariable("HOME");
    env.launchDirectory = readLaunchDirectory();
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
