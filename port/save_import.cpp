#include "save_import.h"

#include <algorithm>
#include <array>
#include <fstream>
#include <stdexcept>
#include <string>
#include <system_error>
#include <utility>
#include <vector>

namespace fs = std::filesystem;

namespace ssb64 {

namespace {

constexpr const char* kSaveName = "ssb64_save.bin";
constexpr const char* kSettingsName = "BattleShip.cfg.json";
constexpr const char* kStateName = "save-import.txt";
constexpr const char* kStagedSuffix = ".importing";
constexpr const char* kBackupSuffix = ".before-import";

constexpr std::array<std::pair<SaveImportState, const char*>, 3> kStateWords = { {
    { SaveImportState::Declined, "declined" },
    { SaveImportState::Requested, "requested" },
    { SaveImportState::Imported, "imported" },
} };

/**
 * Tells whether a path exists, whatever it is. An unreadable path counts as existing, so it is never replaced.
 * @param path Path to look at.
 * @return false only when the system says there is nothing there.
 */
bool isTaken(const fs::path& path) {
    std::error_code ec;
    return fs::symlink_status(path, ec).type() != fs::file_type::not_found;
}

/**
 * Copies a file and makes the copy writable, since the game writes to it later.
 * @param from File to copy.
 * @param to Destination, replaced when it exists.
 * @throws std::runtime_error when the copy fails.
 */
void copyWritable(const fs::path& from, const fs::path& to) {
    std::error_code ec;
    fs::copy_file(from, to, fs::copy_options::overwrite_existing, ec);
    if (!ec) {
        fs::permissions(to, fs::perms::owner_read | fs::perms::owner_write, fs::perm_options::add, ec);
    }
    if (ec) {
        throw std::runtime_error("Cannot copy " + from.string() + " to " + to.string() + ": " + ec.message());
    }
}

/**
 * Finds a free name for the backup of a file, so an earlier backup is never replaced.
 * @param file File to back up.
 * @return "<file>.before-import", or the same with a number when it is taken.
 */
fs::path freeBackupPath(const fs::path& file) {
    const std::string base = file.string() + kBackupSuffix;
    fs::path candidate = base;
    for (int number = 2; isTaken(candidate); number++) {
        candidate = base + "-" + std::to_string(number);
    }
    return candidate;
}

/** A file of the data folder that an import replaces. */
struct Replacement {
    fs::path target;
    fs::path backup; /* empty when the target did not exist */
};

/**
 * Puts a staged copy in place.
 * @param target File of the data folder.
 * @throws std::runtime_error when the replacement fails. The target is then unchanged.
 */
void installStaged(const fs::path& target) {
    std::error_code ec;
    fs::rename(target.string() + kStagedSuffix, target, ec);
    if (ec) {
        throw std::runtime_error("Cannot replace " + target.string() + ": " + ec.message());
    }
}

/**
 * Puts back what an import replaced, as far as the system allows. The backup stays in any case.
 * @param replacement File to restore.
 */
void restorePrevious(const Replacement& replacement) {
    std::error_code ec;
    if (replacement.backup.empty()) {
        fs::remove(replacement.target, ec);
    } else {
        fs::copy_file(replacement.backup, replacement.target, fs::copy_options::overwrite_existing, ec);
    }
}

/**
 * Installs every staged copy, or none of them.
 * @param replacements Files to replace, already backed up.
 * @throws std::runtime_error when one cannot be replaced. The ones before it are restored.
 */
void installAll(const std::vector<Replacement>& replacements) {
    for (size_t i = 0; i < replacements.size(); i++) {
        try {
            installStaged(replacements[i].target);
        } catch (const std::runtime_error&) {
            std::for_each(replacements.begin(), replacements.begin() + i, restorePrevious);
            throw;
        }
    }
}

} // namespace

bool hasImportableSave(const SaveImportFolders& folders) {
    std::error_code ec;
    if (folders.oldHome.empty() || folders.dataHome.empty() ||
        fs::equivalent(folders.oldHome, folders.dataHome, ec)) {
        return false;
    }
    const fs::path save = folders.oldHome / kSaveName;
    if (!fs::is_regular_file(save, ec)) {
        return false;
    }
    std::ifstream file(save, std::ios::binary);
    /* read() reports a disk error as a short read, where a stream iterator would throw. */
    std::array<char, 4096> block;
    while (file.read(block.data(), block.size()) || file.gcount() > 0) {
        if (std::any_of(block.begin(), block.begin() + file.gcount(), [](char byte) { return byte != 0; })) {
            return true;
        }
    }
    return false;
}

SaveImportState readSaveImportState(const fs::path& dataHome) {
    std::ifstream file(dataHome / kStateName);
    std::string saved;
    file >> saved;
    for (const auto& [state, word] : kStateWords) {
        if (saved == word) {
            return state;
        }
    }
    return SaveImportState::Unanswered;
}

void writeSaveImportState(const fs::path& dataHome, SaveImportState state) {
    const auto entry = std::find_if(kStateWords.begin(), kStateWords.end(),
                                    [state](const auto& candidate) { return candidate.first == state; });
    std::ofstream file(dataHome / kStateName, std::ios::trunc);
    file << (entry != kStateWords.end() ? entry->second : "") << "\n";
    file.close();
    if (!file) {
        throw std::runtime_error("Cannot write " + (dataHome / kStateName).string());
    }
}

bool shouldConfirmSaveImport(const SaveImportFolders& folders) {
    return !folders.dataHome.empty() && readSaveImportState(folders.dataHome) == SaveImportState::Requested &&
           hasImportableSave(folders);
}

void importOldSave(const SaveImportFolders& folders) {
    std::error_code ec;
    std::vector<fs::path> targets;
    if (fs::is_regular_file(folders.oldHome / kSettingsName, ec)) {
        targets.push_back(folders.dataHome / kSettingsName);
    }
    targets.push_back(folders.dataHome / kSaveName);

    try {
        for (const fs::path& target : targets) {
            copyWritable(folders.oldHome / target.filename(), target.string() + kStagedSuffix);
        }
        std::vector<Replacement> replacements;
        for (const fs::path& target : targets) {
            replacements.push_back({ target, isTaken(target) ? freeBackupPath(target) : fs::path() });
            if (!replacements.back().backup.empty()) {
                copyWritable(target, replacements.back().backup);
            }
        }
        installAll(replacements);
    } catch (const std::runtime_error&) {
        for (const fs::path& target : targets) {
            fs::remove(target.string() + kStagedSuffix, ec);
        }
        throw;
    }
}

} // namespace ssb64
