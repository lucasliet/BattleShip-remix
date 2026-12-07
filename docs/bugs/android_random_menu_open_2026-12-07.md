# Port menu opened randomly during Android gameplay (2026-12-07)

Report: user report on Android: the in-game Port Menu (ImGui) popped up randomly while playing.

Code: `android/app/src/main/java/com/jrickey/battleship/BattleShipActivity.java`, `TouchOverlay.java`, `MenuInputPolicy.java`, `port/port.cpp`, `libultraship/src/ship/window/gui/Gui.cpp`.

## Root cause

Three separate paths could open the Port Menu unintendedly on Android:

1. **System Back gesture (`KEYCODE_BACK`) while playing with touch controls.** `BattleShipActivity.dispatchKeyEvent` toggled the menu on every `KEYCODE_BACK`, even when virtual touch controls (including the on-screen hamburger button) were active, and ignored `KeyEvent.FLAG_FALLBACK`. Because `TouchOverlay` sits near the screen edges without `setSystemGestureExclusionRects`, edge swipes near the analog stick or right-side buttons triggered Android's Back gesture and opened the menu.
2. **On-screen hamburger button (`≡`) release without bounds check.** `TouchOverlay.addMenuButton` sits over the top-left corner of `AnalogStickView` and called `toggleMenu()` on `ACTION_UP` regardless of where the finger lifted; grazing the button and dragging off it into the stick still opened the menu on release.
3. **Physical gamepad `B` mapped to `SDL_SCANCODE_ESCAPE` via HIDAPI/unattached fallback.** `port/port.cpp` pre-initialized `SDL_INIT_GAMECONTROLLER` on Android before `osContInit` set `SDL_HINT_JOYSTICK_HIDAPI=0`. When SDL's HIDAPI driver claimed a controller, SDL's Android joystick driver skipped adding it (`Android_AddJoystick`), so `Android_OnPadDown` fell into its non-joystick keyboard fallback and converted `KEYCODE_BUTTON_B` to `SDL_SCANCODE_ESCAPE` (`ImGuiKey_Escape`), which `Gui::DrawMenu` used to toggle the menu. The same fallback also fires briefly during Bluetooth reconnects or for unrecognized pads.

## Fix

- Extracted `MenuInputPolicy` and restricted `KEYCODE_BACK` in `BattleShipActivity.dispatchKeyEvent`: while virtual touch controls are active (`countGamepads() == 0`), `KEYCODE_BACK` only closes an already-open menu and is otherwise consumed silently; `KEYCODE_BUTTON_SELECT` continues toggling the menu, and `KeyEvent.FLAG_FALLBACK` Back events are ignored.
- Updated `TouchOverlay` to verify the `ACTION_UP` coordinates lie inside the hamburger button before calling `toggleMenu()`, and to register `setSystemGestureExclusionRects` on API 29+ along the left and right gameplay edges while the touch overlay is visible.
- Set `SDL_SetHint(SDL_HINT_JOYSTICK_HIDAPI, "0")` before `SDL_InitSubSystem(SDL_INIT_GAMECONTROLLER)` in `port/port.cpp`.
- Disabled the `ImGuiKey_Escape` menu toggle on `__ANDROID__` in `libultraship/src/ship/window/gui/Gui.cpp` so SDL2's `B -> ESC` fallback cannot open the menu even during controller reconnects.

## Verification

- Java unit test `tests/android/MenuInputPolicyTest.java` (7 test cases covering `BACK`, `SELECT`, `FLAG_FALLBACK`, virtual vs physical controller states, and hamburger release bounds).
- Android Remix `arm64-v8a` Debug APK build (`./gradlew --no-daemon assembleDebug -Pssb64.version=remix -Pssb64.abis=arm64-v8a`).
- Linux desktop build (`cmake --build build-linux --target ssb64 -j 4`).
