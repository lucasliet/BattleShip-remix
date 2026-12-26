package com.jrickey.battleship;

/**
 * Pure sizing rules of the on-screen touch controls.
 */
final class TouchControlsScale {
    static final int DEFAULT_PERCENT = 100;
    static final int MIN_PERCENT = 50;
    static final int MAX_PERCENT = 150;

    /** Sizes in dp at 100% that the overlap limit depends on; TouchOverlay places the buttons with them. */
    static final int B_DIAMETER_DP = 110;
    static final int B_MARGIN_END_DP = 150;
    static final int B_MARGIN_BOTTOM_DP = 90;
    static final int START_DIAMETER_DP = 70;
    static final int SHOULDER_DIAMETER_DP = 90;
    static final int SHOULDER_MARGIN_TOP_DP = 24;
    /** Distance in dp, at 100%, from the stick centre to the left and to the bottom edge. */
    static final int STICK_CENTER_MARGIN_DP = 130;

    /** Width in dp, at 100%, from the screen centre to the edge that Start (half of it) and B with its margin need. */
    static final int HALF_WIDTH_DP = START_DIAMETER_DP / 2 + B_MARGIN_END_DP + B_DIAMETER_DP;
    /** Height in dp, at 100%, that the Z/R row and the B button need above each other. */
    static final int HEIGHT_DP = SHOULDER_MARGIN_TOP_DP + SHOULDER_DIAMETER_DP + B_DIAMETER_DP + B_MARGIN_BOTTOM_DP;

    private TouchControlsScale() {
    }

    /**
     * Limits the chosen size to the supported range and, above 100%, to what fits without buttons overlapping.
     *
     * @param requestedPercent size chosen in the port menu
     * @param widthDp overlay width in dp, 0 before the first layout
     * @param heightDp overlay height in dp, 0 before the first layout
     * @return the size to lay the controls out with, in percent
     */
    static int effectivePercent(int requestedPercent, float widthDp, float heightDp) {
        int percent = Math.max(MIN_PERCENT, Math.min(MAX_PERCENT, requestedPercent));
        if (percent <= DEFAULT_PERCENT || widthDp <= 0f || heightDp <= 0f) {
            return percent;
        }
        float fit = Math.min(widthDp / 2f / HALF_WIDTH_DP, heightDp / HEIGHT_DP);
        int fitPercent = Math.max(DEFAULT_PERCENT, (int) Math.floor(fit * 100f));
        return Math.min(percent, fitPercent);
    }

    /**
     * Converts a size designed at 100% to pixels.
     *
     * @param dp size in dp at 100%
     * @param percent size of the controls in percent
     * @param density display density
     * @return size in pixels
     */
    static int scaledPx(float dp, int percent, float density) {
        return Math.round(dp * density * percent / 100f);
    }

    /**
     * Places the stick centre near an edge. The distance follows the size, so a smaller stick stays in the corner, and
     * never passes the middle of a small overlay.
     *
     * @param lengthPx overlay length in pixels along the axis
     * @param percent size of the controls in percent
     * @param density display density
     * @return distance in pixels from the edge to the stick centre
     */
    static float stickCenterMarginPx(int lengthPx, int percent, float density) {
        return Math.min(scaledPx(STICK_CENTER_MARGIN_DP, percent, density), lengthPx / 2f);
    }
}
