#pragma once

#include <filesystem>

/**
 * save_import.h: copies a save made before the launcher support into the launcher's data folder (desktop).
 *
 * Only the rules and the file work live here. port/save_import_prompt.h asks the player. See "Save import" in
 * docs/remix/build_and_roms.md.
 */

namespace ssb64 {

/** Folders of an import. An empty path means unknown, and nothing is offered. */
struct SaveImportFolders {
    std::filesystem::path oldHome;  /* where the game kept its files before the launcher support */
    std::filesystem::path dataHome; /* RECOMPLAUNCHER_DATA */
};

/** What the player already said, kept in save-import.txt of the data folder. */
enum class SaveImportState { Unanswered, Declined, Requested, Imported };

/**
 * Tells whether the old folder holds a save that can be imported.
 * @param folders Folders of the import.
 * @return true when the save is a regular file with data in it and the two folders are different.
 */
bool hasImportableSave(const SaveImportFolders& folders);

/**
 * Reads what the player already said.
 * @param dataHome Launcher's data folder.
 * @return The saved state, or Unanswered when there is none.
 */
SaveImportState readSaveImportState(const std::filesystem::path& dataHome);

/**
 * Keeps what the player said for the next launches.
 * @param dataHome Launcher's data folder.
 * @param state State to save.
 * @throws std::runtime_error when the file cannot be written.
 */
void writeSaveImportState(const std::filesystem::path& dataHome, SaveImportState state);

/**
 * Checks for a pending import from the game's menu.
 * @param folders Folders of the import.
 * @return true only when the player requested an import and the older save is still available.
 */
bool shouldConfirmSaveImport(const SaveImportFolders& folders);

/**
 * Copies the old save, and the old settings when they exist, over the ones of the data folder. The old files are not
 * touched, and what the data folder had is kept as "<name>.before-import". Must run before any data file is opened.
 * @param folders Folders of the import.
 * @throws std::runtime_error when a file cannot be copied. The data folder then still has its previous save and
 * settings.
 */
void importOldSave(const SaveImportFolders& folders);

} // namespace ssb64
