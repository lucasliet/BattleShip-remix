/*
 * ModRegistry.h — read-only inventory of the engine's mounted mods.
 *
 * Phase 1 of the in-game Mod Manager (see docs/mod_manager_menu_plan.md).
 * This is the *model* behind the Mods menu panel: a pure, side-effect-free
 * query that enumerates the mods the engine currently has mounted, reads
 * their manifest metadata, and marks which ones actually loaded.
 *
 * It deliberately knows nothing about ImGui — the menu renders a snapshot.
 * That keeps mod discovery testable and reusable independently of the UI.
 *
 * Source of truth: a mounted archive (folder or .o2r/.otr/.zip) is treated
 * as a mod iff it carries a manifest.json at its root — exactly how
 * MountModsDir (port.cpp) recognises a mod folder. The base game and shader
 * archives carry no manifest.json and are therefore excluded automatically.
 *
 * "Loaded" means that the running code came from that very archive. The
 * manifest name alone is not enough: after a Rescan another copy with the same
 * name can be mounted while the old code runs until a Hot Reload.
 *
 * Only compiled when scripting is enabled (the whole port/mods/ tree is
 * filtered out under DISABLE_SCRIPTING by the top-level CMakeLists).
 */
#pragma once

#include <string>
#include <vector>

namespace ssb64::mods {

/* Lifecycle state of an installed mod, as the user should see it. */
enum class ModState {
    Loaded,          /* compiled + ModInit ran: live in the engine        */
    NotLoaded,       /* mounted/installed but not currently loaded         */
    PendingReload,   /* mounted, but another copy runs until Hot Reload    */
    InvalidManifest, /* mounted, but manifest.json is unnamed/unparseable  */
};

/**
 * Tells whether the code of a mounted mod is the one running.
 * @param mounted Archive of the listed mod.
 * @param running Archive the running mod of the same name was compiled from, or nullptr when none runs.
 * @param next Archive that a Hot Reload would run under that name.
 * @return Loaded, PendingReload or NotLoaded.
 */
constexpr ModState codeModState(const void* mounted, const void* running, const void* next) {
    if (running == nullptr) {
        return ModState::NotLoaded;
    }
    if (running == mounted) {
        return ModState::Loaded;
    }
    return mounted == next ? ModState::PendingReload : ModState::NotLoaded;
}

/* A single installed mod, flattened for display. Plain value type. */
struct ModInfo {
    std::string name;        /* manifest "name" (or a path-derived fallback) */
    std::string version;     /* manifest "version"                           */
    std::string author;      /* manifest "author"                            */
    std::string description; /* manifest "description"                       */
    std::string archivePath; /* absolute path of the mounted folder / .o2r   */
    ModState state = ModState::NotLoaded;
    std::string note; /* human-readable detail; set for InvalidManifest and PendingReload */
};

class ModRegistry {
  public:
    /*
     * Snapshot the currently-mounted mods. Pure query: no side effects,
     * never throws. Returns an empty vector if the resource/archive
     * subsystems are not up yet (e.g. called too early in boot).
     *
     * Result is ordered deterministically: loaded mods first, then
     * case-insensitively by name — so the list does not reshuffle between
     * frames when the menu re-renders.
     */
    static std::vector<ModInfo> Snapshot();
};

} // namespace ssb64::mods
