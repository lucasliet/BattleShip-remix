package com.jrickey.battleship;

public final class InstallerPolicyTest {
    private static int sTestsRun = 0;

    private InstallerPolicyTest() {
    }

    private static void assertUpdatedByLauncher(boolean expected, String installerPackage) {
        boolean actual = InstallerPolicy.isUpdatedByLauncher(installerPackage);
        if (expected != actual) {
            throw new AssertionError(installerPackage + ": expected " + expected + " but got " + actual);
        }
    }

    private static void shouldLeaveUpdatesToLauncher_whenQuiverInstalledTheGame() {
        assertUpdatedByLauncher(true, "com.quiverlauncher.app");
    }

    private static void shouldLeaveUpdatesToLauncher_whenRecompLauncherInstalledTheGame() {
        assertUpdatedByLauncher(true, "com.recomplauncher.app");
    }

    private static void shouldSelfUpdate_whenAnotherAppInstalledTheGame() {
        assertUpdatedByLauncher(false, "com.google.android.packageinstaller");
        assertUpdatedByLauncher(false, "com.android.shell");
        assertUpdatedByLauncher(false, "com.quiverlauncher.app.other");
    }

    private static void shouldSelfUpdate_whenTheGameUpdatedItself() {
        assertUpdatedByLauncher(false, "dev.lucasliet.battleship.remix");
    }

    private static void shouldSelfUpdate_whenTheInstallerIsUnknown() {
        assertUpdatedByLauncher(false, null);
        assertUpdatedByLauncher(false, "");
    }

    private static void run(String name, Runnable test) {
        test.run();
        sTestsRun++;
        System.out.println("PASS: " + name);
    }

    public static void main(String[] args) {
        run("shouldLeaveUpdatesToLauncher_whenQuiverInstalledTheGame",
                InstallerPolicyTest::shouldLeaveUpdatesToLauncher_whenQuiverInstalledTheGame);
        run("shouldLeaveUpdatesToLauncher_whenRecompLauncherInstalledTheGame",
                InstallerPolicyTest::shouldLeaveUpdatesToLauncher_whenRecompLauncherInstalledTheGame);
        run("shouldSelfUpdate_whenAnotherAppInstalledTheGame",
                InstallerPolicyTest::shouldSelfUpdate_whenAnotherAppInstalledTheGame);
        run("shouldSelfUpdate_whenTheGameUpdatedItself",
                InstallerPolicyTest::shouldSelfUpdate_whenTheGameUpdatedItself);
        run("shouldSelfUpdate_whenTheInstallerIsUnknown",
                InstallerPolicyTest::shouldSelfUpdate_whenTheInstallerIsUnknown);
        System.out.println("All " + sTestsRun + " tests passed.");
    }
}
