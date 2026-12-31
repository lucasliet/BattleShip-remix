#include "save_import_prompt.h"

#include "app_paths.h"
#include "launcher_support.h"
#include "port_log.h"
#include "save_import.h"

#include <SDL2/SDL.h>

#include <cstdlib>
#include <exception>
#include <filesystem>
#include <optional>
#include <string>

namespace fs = std::filesystem;

namespace ssb64 {

namespace {

#ifndef SSB64_APP_NAME
#define SSB64_APP_NAME "BattleShip"
#endif

enum class Answer { Import, Decline, NotAsked };

SaveImportFolders sFolders;

/**
 * Hides the AppImage's libraries from the programs started while it lives. SDL shows its message boxes with the
 * system's zenity on Linux, and zenity does not start with the older libraries of LD_LIBRARY_PATH (AppRun sets it).
 */
class SystemLibraryScope {
  public:
    SystemLibraryScope() {
#ifdef __linux__
        const char* value = std::getenv(kVariable);
        if (value != nullptr) {
            mBundled = value;
            unsetenv(kVariable);
        }
#endif
    }
    ~SystemLibraryScope() {
#ifdef __linux__
        if (mBundled) {
            setenv(kVariable, mBundled->c_str(), 1);
        }
#endif
    }
    SystemLibraryScope(const SystemLibraryScope&) = delete;
    SystemLibraryScope& operator=(const SystemLibraryScope&) = delete;

  private:
    static constexpr const char* kVariable = "LD_LIBRARY_PATH";
    std::optional<std::string> mBundled;
};

/**
 * Finds the folder the releases before the launcher support used, without creating it as SDL_GetPrefPath does.
 * @param previousShipHome SHIP_HOME set by the player, or empty.
 * @return The folder, or an empty path when it cannot be told.
 */
fs::path findOldHome(const std::string& previousShipHome) {
#ifdef _WIN32
    /* Those releases ignored SHIP_HOME on Windows and kept their files next to the .exe. */
    (void)previousShipHome;
    return fs::path(RealAppBundlePath());
#else
    if (!previousShipHome.empty() && previousShipHome != launcherDataDirectory()) {
        return fs::path(previousShipHome);
    }
    const char* userHome = std::getenv("HOME");
    const fs::path home = userHome != nullptr ? userHome : "";
#ifdef __APPLE__
    return home.empty() ? fs::path() : home / "Library/Application Support" / SSB64_APP_NAME;
#else
    const char* xdgData = std::getenv("XDG_DATA_HOME");
    if (xdgData != nullptr && xdgData[0] != '\0') {
        return fs::path(xdgData) / SSB64_APP_NAME;
    }
    return home.empty() ? fs::path() : home / ".local/share" / SSB64_APP_NAME;
#endif
#endif
}

/**
 * Writes the question for the player.
 * @return Text of the message box.
 */
std::string describeOffer() {
    const std::string source = "\n\n" + sFolders.oldHome.string() + "\n\n";
    return "Replace your current save and settings\nwith the ones in this folder?" + source +
           "The current ones are kept as \"before-import\" files\nin the launcher's folder for this game.";
}

/**
 * Reads the answer given by a test in place of the message box.
 * @return The answer of SSB64_SAVE_IMPORT_ANSWER ("import" or "decline"), or nothing when it is unset.
 */
std::optional<Answer> readTestAnswer() {
    const char* value = std::getenv("SSB64_SAVE_IMPORT_ANSWER");
    if (value == nullptr) {
        return std::nullopt;
    }
    return std::string(value) == "import" ? Answer::Import : Answer::Decline;
}

/**
 * Shows the question and waits for the player.
 * @return The answer, or NotAsked when the box could not be shown or was closed without a choice.
 */
Answer askPlayer() {
    if (const std::optional<Answer> answer = readTestAnswer()) {
        return *answer;
    }
    constexpr int kImportButton = 1;
    /* zenity, which SDL uses on some Linux desktops, ignores the Return default and gives Enter to the first button. */
    const SDL_MessageBoxButtonData buttons[] = {
        { SDL_MESSAGEBOX_BUTTON_RETURNKEY_DEFAULT, kImportButton, "Import" },
        { SDL_MESSAGEBOX_BUTTON_ESCAPEKEY_DEFAULT, 0, "Not now" },
    };
    const std::string text = describeOffer();
    SDL_MessageBoxData box = {};
    box.flags = SDL_MESSAGEBOX_INFORMATION;
    box.title = SSB64_APP_NAME;
    box.message = text.c_str();
    box.numbuttons = SDL_arraysize(buttons);
    box.buttons = buttons;
    constexpr int kNoButton = -1; /* also what SDL gives, without an error, when zenity fails to start */
    int pressed = kNoButton;
    const SystemLibraryScope systemLibraries;
    if (SDL_ShowMessageBox(&box, &pressed) != 0) {
        port_log("SSB64: save import: no message box (%s)\n", SDL_GetError());
        return Answer::NotAsked;
    }
    port_log("SSB64: save import: message box button %d\n", pressed);
    if (pressed == kNoButton) {
        return Answer::NotAsked;
    }
    return pressed == kImportButton ? Answer::Import : Answer::Decline;
}

/**
 * Keeps the end of an import. Failing here is not a failed import: the state already says not to ask again.
 */
void recordImported() {
    port_log("SSB64: save import: imported from %s\n", sFolders.oldHome.string().c_str());
    try {
        writeSaveImportState(sFolders.dataHome, SaveImportState::Imported);
    } catch (const std::exception& e) {
        port_log("SSB64: save import: %s\n", e.what());
    }
}

/** Imports the save and tells the player when it fails. */
void importAndReport() {
    try {
        /* Written first: a copy that fails or is interrupted is then not asked about again at every launch. */
        writeSaveImportState(sFolders.dataHome, SaveImportState::Declined);
        importOldSave(sFolders);
        recordImported();
    } catch (const std::exception& e) {
        port_log("SSB64: save import failed: %s\n", e.what());
        const std::string text = std::string("The old save could not be imported. It is still in its folder.\n\n") +
                                 e.what() + "\n\nTo try again, use the game's menu: Settings > General.";
        if (!readTestAnswer()) {
            const SystemLibraryScope systemLibraries;
            SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, SSB64_APP_NAME, text.c_str(), nullptr);
        }
    }
}

} // namespace

void offerSaveImport(const std::string& previousShipHome) {
    const std::optional<std::string> dataHome = launcherDataDirectory();
    if (!dataHome || std::getenv("SSB64_SAVE_PATH") != nullptr) {
        return;
    }
    try {
        sFolders = { findOldHome(previousShipHome), fs::path(*dataHome) };
        if (!shouldConfirmSaveImport(sFolders)) {
            return;
        }
        const Answer answer = askPlayer();
        if (answer == Answer::Import) {
            importAndReport();
        } else if (answer == Answer::Decline) {
            writeSaveImportState(sFolders.dataHome, SaveImportState::Declined);
            port_log("SSB64: save import: declined\n");
        }
    } catch (const std::exception& e) {
        port_log("SSB64: save import skipped: %s\n", e.what());
    }
}

bool isSaveImportAvailable() {
    return hasImportableSave(sFolders);
}

bool requestSaveImport() {
    try {
        writeSaveImportState(sFolders.dataHome, SaveImportState::Requested);
        port_log("SSB64: save import: requested for the next launch\n");
        return true;
    } catch (const std::exception& e) {
        port_log("SSB64: save import request failed: %s\n", e.what());
        return false;
    }
}

} // namespace ssb64
