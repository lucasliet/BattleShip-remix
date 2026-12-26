package com.jrickey.battleship;

public final class TouchControlsScaleTest {
    private static final float PHONE_WIDTH_DP = 800f;
    private static final float PHONE_HEIGHT_DP = 360f;
    private static int sTestsRun = 0;

    private TouchControlsScaleTest() {
    }

    private static void assertEquals(int expected, int actual, String context) {
        if (expected != actual) {
            throw new AssertionError(context + ": expected " + expected + " but got " + actual);
        }
    }

    private static void shouldKeepRequestedSize_whenAtOrBelowDefault() {
        // Given
        int[] sizes = {50, 75, 100};

        for (int size : sizes) {
            // When
            int result = TouchControlsScale.effectivePercent(size, PHONE_WIDTH_DP, PHONE_HEIGHT_DP);

            // Then
            assertEquals(size, result, "size " + size);
        }
    }

    private static void shouldClampSize_whenOutsideRange() {
        // Given
        float tabletWidthDp = 1280f;
        float tabletHeightDp = 800f;

        // When
        int tooSmall = TouchControlsScale.effectivePercent(-10, tabletWidthDp, tabletHeightDp);
        int tooLarge = TouchControlsScale.effectivePercent(900, tabletWidthDp, tabletHeightDp);

        // Then
        assertEquals(50, tooSmall, "below the range");
        assertEquals(150, tooLarge, "above the range");
    }

    private static void shouldLimitGrowth_whenButtonsWouldOverlap() {
        // Given
        int requested = 150;

        // When
        int byHeight = TouchControlsScale.effectivePercent(requested, PHONE_WIDTH_DP, PHONE_HEIGHT_DP);
        int byWidth = TouchControlsScale.effectivePercent(requested, 708f, 1000f);

        // Then
        assertEquals(114, byHeight, "360 dp of height for 314 dp of controls");
        assertEquals(120, byWidth, "354 dp of half width for 295 dp of controls");
    }

    private static void shouldNeverShrinkBelowDefault_whenScreenIsTiny() {
        // Given
        float tinyDp = 200f;

        // When
        int result = TouchControlsScale.effectivePercent(130, tinyDp, tinyDp);

        // Then
        assertEquals(100, result, "tiny screen");
    }

    private static void shouldKeepRequestedSize_whenOverlayHasNoLayoutYet() {
        // When
        int result = TouchControlsScale.effectivePercent(150, 0f, 0f);

        // Then
        assertEquals(150, result, "no layout");
    }

    private static void shouldScalePixels() {
        // When
        int unchanged = TouchControlsScale.scaledPx(120f, 100, 3f);
        int half = TouchControlsScale.scaledPx(120f, 50, 3f);

        // Then
        assertEquals(360, unchanged, "120 dp at 100%");
        assertEquals(180, half, "120 dp at 50%");
    }

    private static void shouldKeepStickInCorner_whenSizeShrinks() {
        // Given
        int heightPx = 1080;

        // When
        float full = TouchControlsScale.stickCenterMarginPx(heightPx, 100, 3f);
        float half = TouchControlsScale.stickCenterMarginPx(heightPx, 50, 3f);

        // Then
        assertEquals(390, Math.round(full), "130 dp at 100%");
        assertEquals(195, Math.round(half), "130 dp at 50%");
    }

    private static void shouldStopStickAtTheMiddle_whenOverlayIsSmall() {
        // When
        float result = TouchControlsScale.stickCenterMarginPx(300, 150, 3f);

        // Then
        assertEquals(150, Math.round(result), "300 px overlay");
    }

    private static void run(String name, Runnable test) {
        test.run();
        sTestsRun++;
        System.out.println("PASS: " + name);
    }

    public static void main(String[] args) {
        run("shouldKeepRequestedSize_whenAtOrBelowDefault",
                TouchControlsScaleTest::shouldKeepRequestedSize_whenAtOrBelowDefault);
        run("shouldClampSize_whenOutsideRange", TouchControlsScaleTest::shouldClampSize_whenOutsideRange);
        run("shouldLimitGrowth_whenButtonsWouldOverlap",
                TouchControlsScaleTest::shouldLimitGrowth_whenButtonsWouldOverlap);
        run("shouldNeverShrinkBelowDefault_whenScreenIsTiny",
                TouchControlsScaleTest::shouldNeverShrinkBelowDefault_whenScreenIsTiny);
        run("shouldKeepRequestedSize_whenOverlayHasNoLayoutYet",
                TouchControlsScaleTest::shouldKeepRequestedSize_whenOverlayHasNoLayoutYet);
        run("shouldScalePixels", TouchControlsScaleTest::shouldScalePixels);
        run("shouldKeepStickInCorner_whenSizeShrinks",
                TouchControlsScaleTest::shouldKeepStickInCorner_whenSizeShrinks);
        run("shouldStopStickAtTheMiddle_whenOverlayIsSmall",
                TouchControlsScaleTest::shouldStopStickAtTheMiddle_whenOverlayIsSmall);
        System.out.println("All " + sTestsRun + " tests passed.");
    }
}
