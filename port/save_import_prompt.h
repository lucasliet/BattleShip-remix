#pragma once

#include <string>

/**
 * save_import_prompt.h: asks the player about the save import of port/save_import.h (desktop, under a launcher).
 */

namespace ssb64 {

/**
 * Sets up the menu and confirms an import only when the player requested it there on a previous run.
 * Does nothing without a launcher. Must run after the log opens,
 * before any data file is opened, and never with --prepare, which has no window.
 * @param previousShipHome SHIP_HOME as it was before the launcher's folder replaced it, or empty.
 */
void offerSaveImport(const std::string& previousShipHome);

/**
 * Tells whether the menu can offer the import.
 * @return true when a launcher started the game and there is an old save.
 */
bool isSaveImportAvailable();

/**
 * Makes the next launch ask about the import again. The game writes its save and settings while it runs, so the copy
 * cannot happen now.
 * @return false when the request could not be saved.
 */
bool requestSaveImport();

} // namespace ssb64
