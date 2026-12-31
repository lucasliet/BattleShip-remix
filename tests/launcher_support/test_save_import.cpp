#include "test_save_import.h"

#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <stdexcept>
#include <string>

#include <unistd.h>

#include "save_import.h"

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

void writeText(const fs::path& path, const std::string& text) {
    std::ofstream(path, std::ios::binary) << text;
}

std::string readText(const fs::path& path) {
    std::ifstream file(path, std::ios::binary);
    return { std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>() };
}

/** Old and new folders with accents and spaces, removed at the end of the test. */
struct ImportScratch {
    fs::path root;
    SaveImportFolders folders;
    ImportScratch() {
        std::string pattern = (fs::temp_directory_path() / "save_import_XXXXXX").string();
        root = mkdtemp(pattern.data());
        folders = { root / "Área antiga", root / "recomp data" };
        fs::create_directories(folders.oldHome);
        fs::create_directories(folders.dataHome / "logs");
    }
    ~ImportScratch() { fs::remove_all(root); }
    fs::path oldFile(const std::string& name) const { return folders.oldHome / name; }
    fs::path newFile(const std::string& name) const { return folders.dataHome / name; }
};

void testEmptyLauncherFolderRequiresMenuRequest() {
    const ImportScratch scratch;
    CHECK(!shouldConfirmSaveImport(scratch.folders));
    writeText(scratch.oldFile("ssb64_save.bin"), "old");
    CHECK(hasImportableSave(scratch.folders));
    CHECK(!shouldConfirmSaveImport(scratch.folders));
    CHECK(!fs::exists(scratch.newFile("save-import.txt")));
    writeSaveImportState(scratch.folders.dataHome, SaveImportState::Requested);
    CHECK(shouldConfirmSaveImport(scratch.folders));
    for (const SaveImportState state : { SaveImportState::Declined, SaveImportState::Imported }) {
        writeSaveImportState(scratch.folders.dataHome, state);
        CHECK(readSaveImportState(scratch.folders.dataHome) == state);
        CHECK(!shouldConfirmSaveImport(scratch.folders));
    }
}

void testSaveOfTheLauncherIsReplacedOnlyWhenRequested() {
    const ImportScratch scratch;
    writeText(scratch.oldFile("ssb64_save.bin"), "old");
    writeText(scratch.newFile("ssb64_save.bin"), "new");
    CHECK(!shouldConfirmSaveImport(scratch.folders));
    writeSaveImportState(scratch.folders.dataHome, SaveImportState::Requested);
    CHECK(shouldConfirmSaveImport(scratch.folders));
    fs::remove(scratch.oldFile("ssb64_save.bin"));
    CHECK(!shouldConfirmSaveImport(scratch.folders));
}

void testUnusableOldSaveIsNotOffered() {
    const ImportScratch scratch;
    writeText(scratch.oldFile("ssb64_save.bin"), "");
    CHECK(!hasImportableSave(scratch.folders));
    writeText(scratch.oldFile("ssb64_save.bin"), std::string(64, '\0'));
    CHECK(!hasImportableSave(scratch.folders));
    fs::remove(scratch.oldFile("ssb64_save.bin"));
    fs::create_directory(scratch.oldFile("ssb64_save.bin"));
    CHECK(!hasImportableSave(scratch.folders));
    CHECK(!hasImportableSave({}));
    CHECK(!hasImportableSave({ {}, scratch.folders.dataHome }));
}

void testSameFolderIsNotOffered() {
    const ImportScratch scratch;
    writeText(scratch.oldFile("ssb64_save.bin"), "old");
    fs::create_directory_symlink(scratch.folders.oldHome, scratch.root / "link");
    CHECK(!hasImportableSave({ scratch.folders.oldHome, scratch.root / "link" }));
}

void testImportKeepsEveryPreviousFile() {
    const ImportScratch scratch;
    writeText(scratch.oldFile("ssb64_save.bin"), "old save");
    writeText(scratch.oldFile("BattleShip.cfg.json"), "old settings");
    fs::permissions(scratch.oldFile("ssb64_save.bin"), fs::perms::owner_read);
    writeText(scratch.newFile("ssb64_save.bin"), "first");
    writeText(scratch.newFile("BattleShip.cfg.json"), "new settings");
    importOldSave(scratch.folders);
    CHECK(readText(scratch.newFile("ssb64_save.bin")) == "old save");
    CHECK(readText(scratch.newFile("BattleShip.cfg.json")) == "old settings");
    CHECK(readText(scratch.newFile("ssb64_save.bin.before-import")) == "first");
    CHECK(readText(scratch.newFile("BattleShip.cfg.json.before-import")) == "new settings");
    CHECK(readText(scratch.oldFile("ssb64_save.bin")) == "old save");
    CHECK(!fs::exists(scratch.newFile("ssb64_save.bin.importing")));

    writeText(scratch.newFile("ssb64_save.bin"), "second");
    importOldSave(scratch.folders);
    CHECK(readText(scratch.newFile("ssb64_save.bin.before-import")) == "first");
    CHECK(readText(scratch.newFile("ssb64_save.bin.before-import-2")) == "second");
}

void testImportWithoutOldSettingsKeepsTheCurrentOnes() {
    const ImportScratch scratch;
    writeText(scratch.oldFile("ssb64_save.bin"), "old save");
    writeText(scratch.newFile("BattleShip.cfg.json"), "new settings");
    importOldSave(scratch.folders);
    CHECK(readText(scratch.newFile("ssb64_save.bin")) == "old save");
    CHECK(readText(scratch.newFile("BattleShip.cfg.json")) == "new settings");
    CHECK(!fs::exists(scratch.newFile("BattleShip.cfg.json.before-import")));
}

void testFailedImportKeepsTheCurrentSave() {
    const ImportScratch scratch;
    writeText(scratch.oldFile("ssb64_save.bin"), "old save");
    writeText(scratch.oldFile("BattleShip.cfg.json"), "old settings");
    writeText(scratch.newFile("ssb64_save.bin"), "current");
    fs::create_directory(scratch.newFile("BattleShip.cfg.json"));
    bool threw = false;
    try {
        importOldSave(scratch.folders);
    } catch (const std::runtime_error&) {
        threw = true;
    }
    CHECK(threw);
    CHECK(readText(scratch.newFile("ssb64_save.bin")) == "current");
    CHECK(!fs::exists(scratch.newFile("ssb64_save.bin.importing")));
    CHECK(!fs::exists(scratch.newFile("BattleShip.cfg.json.importing")));
}

/** Checks that a failure on the save leaves the data folder as it was. */
void checkSaveFailureRestoresSettings(const ImportScratch& scratch, const std::string& expectedSettings) {
    bool threw = false;
    try {
        importOldSave(scratch.folders);
    } catch (const std::runtime_error&) {
        threw = true;
    }
    CHECK(threw);
    CHECK(readText(scratch.newFile("BattleShip.cfg.json")) == expectedSettings);
    CHECK(!fs::exists(scratch.newFile("BattleShip.cfg.json.importing")));
    CHECK(!fs::exists(scratch.newFile("ssb64_save.bin.importing")));
}

void testFailureOnTheSaveKeepsTheCurrentSettings() {
    const ImportScratch scratch;
    writeText(scratch.oldFile("ssb64_save.bin"), "old save");
    writeText(scratch.oldFile("BattleShip.cfg.json"), "old settings");
    writeText(scratch.newFile("BattleShip.cfg.json"), "new settings");
    fs::create_symlink(scratch.root / "missing", scratch.newFile("ssb64_save.bin"));
    checkSaveFailureRestoresSettings(scratch, "new settings");
    fs::remove(scratch.newFile("ssb64_save.bin"));
    fs::create_directory(scratch.newFile("ssb64_save.bin.importing"));
    checkSaveFailureRestoresSettings(scratch, "new settings");
}

void testUnreadableOldSaveDoesNotThrow() {
    const ImportScratch scratch;
    const fs::path unreadable = "/proc/self/mem";
    if (!fs::exists(unreadable)) {
        return;
    }
    fs::create_symlink(unreadable, scratch.oldFile("ssb64_save.bin"));
    CHECK(!hasImportableSave(scratch.folders));
}

} // namespace

int runSaveImportTests() {
    testEmptyLauncherFolderRequiresMenuRequest();
    testSaveOfTheLauncherIsReplacedOnlyWhenRequested();
    testUnusableOldSaveIsNotOffered();
    testSameFolderIsNotOffered();
    testImportKeepsEveryPreviousFile();
    testImportWithoutOldSettingsKeepsTheCurrentOnes();
    testFailedImportKeepsTheCurrentSave();
    testFailureOnTheSaveKeepsTheCurrentSettings();
    testUnreadableOldSaveDoesNotThrow();
    return s_failures;
}
