/*
 * ModRegistry.cpp — see ModRegistry.h.
 *
 * Walks the archives the engine already mounted (ArchiveManager) rather
 * than re-scanning the filesystem: that way a "mod" is whatever the engine
 * actually has, manifest parsing is reused from the Archive layer
 * (GetManifest), and per-archive reads avoid the VFS path collision you'd
 * hit reading "manifest.json" globally when several mods each ship one.
 */
#include "ModRegistry.h"

#include <libultraship/libultraship.h> // Ship::Context
#include <ship/resource/ResourceManager.h>
#include <ship/resource/archive/ArchiveManager.h>
#include <ship/resource/archive/Archive.h> // Archive, ArchiveManifest, GetManifest
#include <ship/scripting/ScriptLoader.h>   // GetLoadedArchive

#include <algorithm>
#include <cctype>
#include <filesystem>
#include <utility>

namespace ssb64::mods {
namespace {

bool CaseInsensitiveLess(const std::string& a, const std::string& b) {
    return std::lexicographical_compare(
        a.begin(), a.end(), b.begin(), b.end(),
        [](unsigned char x, unsigned char y) { return std::tolower(x) < std::tolower(y); });
}

/* Folder name, or archive filename without extension — a readable fallback
 * label when a mod's manifest carries no usable "name". */
std::string PathLabel(const std::string& archivePath) {
    const std::filesystem::path p(archivePath);
    std::string stem = p.stem().string();
    if (!stem.empty()) {
        return stem;
    }
    std::string fname = p.filename().string();
    return fname.empty() ? archivePath : fname;
}

/**
 * Finds the archive a Hot Reload would run in place of the running one. The script loader compiles in mount order and
 * keeps the last module of each name, skipping the archives of another code version.
 * @param archives Mounted archives, in mount order.
 * @param running Archive of the running mod.
 * @return The archive, or nullptr when none provides that mod anymore.
 */
const Ship::Archive* NextCodeArchive(const std::vector<std::shared_ptr<Ship::Archive>>& archives,
                                     Ship::Archive& running) {
    const Ship::ArchiveManifest& current = running.GetManifest();
    const auto next = std::find_if(archives.rbegin(), archives.rend(), [&](const auto& archive) {
        if (!archive) {
            return false;
        }
        const Ship::ArchiveManifest& manifest = archive->GetManifest();
        const bool isCodeMod = !manifest.Main.empty() || !manifest.Binaries.empty();
        return isCodeMod && manifest.Name == current.Name && manifest.CodeVersion == current.CodeVersion;
    });
    return next != archives.rend() ? next->get() : nullptr;
}

} // namespace

std::vector<ModInfo> ModRegistry::Snapshot() {
    std::vector<ModInfo> mods;

    auto ctx = Ship::Context::GetInstance();
    if (!ctx) {
        return mods;
    }
    auto resourceManager = ctx->GetResourceManager();
    if (!resourceManager) {
        return mods;
    }
    auto archiveManager = resourceManager->GetArchiveManager();
    if (!archiveManager) {
        return mods;
    }
    auto archives = archiveManager->GetArchives();
    if (!archives) {
        return mods;
    }

    /* If the loader is not up, every mod simply reports NotLoaded. */
    const auto scripting = ctx->GetScriptLoader();

    for (const auto& archive : *archives) {
        if (!archive) {
            continue;
        }
        /* A mounted archive is a managed mod iff it carries a manifest.json.
         * Excludes the base game + shader archives, which carry none. */
        if (!archive->HasFile("manifest.json")) {
            continue;
        }

        const Ship::ArchiveManifest& manifest = archive->GetManifest();

        ModInfo info;
        info.archivePath = archive->GetPath();
        info.version = manifest.Version;
        info.author = manifest.Author;
        info.description = manifest.Description;

        if (manifest.Name.empty()) {
            /* manifest.json exists but parsed to no name: malformed JSON or
             * a missing "name". Surface it instead of hiding it. */
            info.name = PathLabel(info.archivePath);
            info.state = ModState::InvalidManifest;
            info.note = "manifest.json is missing a \"name\" or could not be parsed";
        } else {
            info.name = manifest.Name;
            const auto running = scripting ? scripting->GetLoadedArchive(manifest.Name) : nullptr;
            const Ship::Archive* next = running ? NextCodeArchive(*archives, *running) : nullptr;
            info.state = codeModState(archive.get(), running.get(), next);
            if (info.state == ModState::PendingReload) {
                info.note = "Another copy is still running. Press Hot Reload to use this one.";
            }
        }

        mods.push_back(std::move(info));
    }

    /* Loaded mods first, then case-insensitive by name — stable across
     * frames so the rendered list does not jump around. */
    std::sort(mods.begin(), mods.end(), [](const ModInfo& a, const ModInfo& b) {
        const int rankA = (a.state == ModState::Loaded) ? 0 : 1;
        const int rankB = (b.state == ModState::Loaded) ? 0 : 1;
        if (rankA != rankB) {
            return rankA < rankB;
        }
        return CaseInsensitiveLess(a.name, b.name);
    });

    return mods;
}

} // namespace ssb64::mods
