package com.jrickey.battleship;

import java.util.Arrays;
import java.util.List;

/**
 * Pure decision logic for who updates the game, from the app that Android recorded as its installer and from the extra
 * that RecompLauncher opens it with.
 */
final class InstallerPolicy {
    private static final List<String> UPDATING_LAUNCHERS = Arrays.asList(
        "com.quiverlauncher.app",
        "com.recomplauncher.app"
    );

    private InstallerPolicy() {
    }

    /** @param installerPackage the installer's package name, or null when Android has none to report. */
    static boolean isUpdatedByLauncher(String installerPackage) {
        return UPDATING_LAUNCHERS.contains(installerPackage);
    }

    /** @param recompLauncherExtra the RECOMPLAUNCHER extra the game was opened with, or null without one. */
    static boolean isOpenedByRecompLauncher(String recompLauncherExtra) {
        return "1".equals(recompLauncherExtra);
    }
}
