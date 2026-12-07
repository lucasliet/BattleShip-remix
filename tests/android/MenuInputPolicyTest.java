package com.jrickey.battleship;

public final class MenuInputPolicyTest {
    private static int sTestsRun = 0;

    private MenuInputPolicyTest() {
    }

    private static void assertEquals(boolean expected, boolean actual, String context) {
        if (expected != actual) {
            throw new AssertionError(context + ": expected " + expected + " but got " + actual);
        }
    }

    private static void shouldNotOpenMenu_whenBackPressedWithVirtualControlsActiveAndMenuClosed() {
        // Given
        MenuInputPolicy.MenuKey key = MenuInputPolicy.MenuKey.BACK;
        boolean virtualControlsActive = true;
        boolean menuVisible = false;

        // When
        boolean result = MenuInputPolicy.shouldToggleMenuForKey(
                key, true, false, virtualControlsActive, menuVisible);

        // Then
        assertEquals(false, result, "BACK with active virtual controls and closed menu");
    }

    private static void shouldCloseMenu_whenBackPressedWithVirtualControlsActiveAndMenuOpen() {
        // Given
        MenuInputPolicy.MenuKey key = MenuInputPolicy.MenuKey.BACK;
        boolean virtualControlsActive = true;
        boolean menuVisible = true;

        // When
        boolean result = MenuInputPolicy.shouldToggleMenuForKey(
                key, true, false, virtualControlsActive, menuVisible);

        // Then
        assertEquals(true, result, "BACK with active virtual controls and open menu");
    }

    private static void shouldToggleMenu_whenBackPressedWithPhysicalGamepadConnected() {
        // Given
        MenuInputPolicy.MenuKey key = MenuInputPolicy.MenuKey.BACK;
        boolean virtualControlsActive = false;

        // When
        boolean openResult = MenuInputPolicy.shouldToggleMenuForKey(
                key, true, false, virtualControlsActive, false);
        boolean closeResult = MenuInputPolicy.shouldToggleMenuForKey(
                key, true, false, virtualControlsActive, true);

        // Then
        assertEquals(true, openResult, "BACK opens menu when physical gamepad is active");
        assertEquals(true, closeResult, "BACK closes menu when physical gamepad is active");
    }

    private static void shouldIgnoreFallbackBack_whenGamepadConnectedOrVirtualControlsActive() {
        // Given
        MenuInputPolicy.MenuKey key = MenuInputPolicy.MenuKey.BACK;
        boolean isFallback = true;

        // When
        boolean gamepadClosed = MenuInputPolicy.shouldToggleMenuForKey(
                key, true, isFallback, false, false);
        boolean gamepadOpen = MenuInputPolicy.shouldToggleMenuForKey(
                key, true, isFallback, false, true);
        boolean touchOpen = MenuInputPolicy.shouldToggleMenuForKey(
                key, true, isFallback, true, true);

        // Then
        assertEquals(false, gamepadClosed, "Fallback BACK ignored with gamepad and closed menu");
        assertEquals(false, gamepadOpen, "Fallback BACK ignored with gamepad and open menu");
        assertEquals(false, touchOpen, "Fallback BACK ignored with virtual controls and open menu");
    }

    private static void shouldToggleMenu_whenSelectPressedRegardlessOfOverlayOrMenuState() {
        // Given
        MenuInputPolicy.MenuKey key = MenuInputPolicy.MenuKey.SELECT;

        // When
        boolean touchClosed = MenuInputPolicy.shouldToggleMenuForKey(key, true, false, true, false);
        boolean padClosed = MenuInputPolicy.shouldToggleMenuForKey(key, true, false, false, false);
        boolean padOpen = MenuInputPolicy.shouldToggleMenuForKey(key, true, true, false, true);

        // Then
        assertEquals(true, touchClosed, "SELECT toggles with virtual controls closed");
        assertEquals(true, padClosed, "SELECT toggles with gamepad closed");
        assertEquals(true, padOpen, "SELECT toggles even when fallback flag is set");
    }

    private static void shouldIgnoreNonInitialDownAndNonMenuKeys() {
        // Given
        MenuInputPolicy.MenuKey back = MenuInputPolicy.MenuKey.BACK;
        MenuInputPolicy.MenuKey select = MenuInputPolicy.MenuKey.SELECT;
        MenuInputPolicy.MenuKey none = MenuInputPolicy.MenuKey.NONE;

        // When
        boolean nonInitialBack = MenuInputPolicy.shouldToggleMenuForKey(back, false, false, false, false);
        boolean nonInitialSelect = MenuInputPolicy.shouldToggleMenuForKey(select, false, false, false, false);
        boolean noneKey = MenuInputPolicy.shouldToggleMenuForKey(none, true, false, false, false);

        // Then
        assertEquals(false, nonInitialBack, "Non-initial BACK ignored");
        assertEquals(false, nonInitialSelect, "Non-initial SELECT ignored");
        assertEquals(false, noneKey, "Non-menu key ignored");
    }

    private static void shouldCheckBounds_whenReleasingMenuButton() {
        // Given
        int width = 140;
        int height = 140;

        // When
        boolean center = MenuInputPolicy.isPointInside(70f, 70f, width, height);
        boolean topLeftEdge = MenuInputPolicy.isPointInside(0f, 0f, width, height);
        boolean bottomRightInside = MenuInputPolicy.isPointInside(139.9f, 139.9f, width, height);
        boolean negativeX = MenuInputPolicy.isPointInside(-1f, 50f, width, height);
        boolean negativeY = MenuInputPolicy.isPointInside(50f, -0.1f, width, height);
        boolean atWidth = MenuInputPolicy.isPointInside(140f, 50f, width, height);
        boolean atHeight = MenuInputPolicy.isPointInside(50f, 140f, width, height);
        boolean zeroWidth = MenuInputPolicy.isPointInside(0f, 0f, 0, height);
        boolean zeroHeight = MenuInputPolicy.isPointInside(0f, 0f, width, 0);

        // Then
        assertEquals(true, center, "Center release inside bounds");
        assertEquals(true, topLeftEdge, "Top-left corner (0,0) inside bounds");
        assertEquals(true, bottomRightInside, "Just inside bottom-right edge");
        assertEquals(false, negativeX, "Negative X outside bounds");
        assertEquals(false, negativeY, "Negative Y outside bounds");
        assertEquals(false, atWidth, "X == width outside bounds");
        assertEquals(false, atHeight, "Y == height outside bounds");
        assertEquals(false, zeroWidth, "Zero-width view rejects points");
        assertEquals(false, zeroHeight, "Zero-height view rejects points");
    }

    private static void run(String name, Runnable test) {
        test.run();
        sTestsRun++;
        System.out.println("PASS: " + name);
    }

    public static void main(String[] args) {
        run("shouldNotOpenMenu_whenBackPressedWithVirtualControlsActiveAndMenuClosed",
                MenuInputPolicyTest::shouldNotOpenMenu_whenBackPressedWithVirtualControlsActiveAndMenuClosed);
        run("shouldCloseMenu_whenBackPressedWithVirtualControlsActiveAndMenuOpen",
                MenuInputPolicyTest::shouldCloseMenu_whenBackPressedWithVirtualControlsActiveAndMenuOpen);
        run("shouldToggleMenu_whenBackPressedWithPhysicalGamepadConnected",
                MenuInputPolicyTest::shouldToggleMenu_whenBackPressedWithPhysicalGamepadConnected);
        run("shouldIgnoreFallbackBack_whenGamepadConnectedOrVirtualControlsActive",
                MenuInputPolicyTest::shouldIgnoreFallbackBack_whenGamepadConnectedOrVirtualControlsActive);
        run("shouldToggleMenu_whenSelectPressedRegardlessOfOverlayOrMenuState",
                MenuInputPolicyTest::shouldToggleMenu_whenSelectPressedRegardlessOfOverlayOrMenuState);
        run("shouldIgnoreNonInitialDownAndNonMenuKeys",
                MenuInputPolicyTest::shouldIgnoreNonInitialDownAndNonMenuKeys);
        run("shouldCheckBounds_whenReleasingMenuButton",
                MenuInputPolicyTest::shouldCheckBounds_whenReleasingMenuButton);
        System.out.println("All " + sTestsRun + " tests passed.");
    }
}
