# Ephone Full-Screen Phone UI

## Current implementation

The UI is rendered through the public Preloader pl::modmenu draw-command API. It does not install another hook into Minecraft's OreUI or touch the game's internal renderer.

- PhoneUi::render() reads Core::snapshot() and pl::modmenu::getHudSurfaceSize().
- It submits a full-surface background, Ephone header, app grid, app page content and controls using submitDrawCommands("ephone.Phone", ...).
- The UI is rendered from the global Runtime FrameEvent, so drawing and clearing continue even when the Ephone module is disabled. This prevents stale HUD commands from remaining visible after the module is turned off.
- When the state becomes Hidden, an empty command list is submitted to remove the UI.
- The app launcher adapts to landscape and portrait by choosing three or two columns respectively.

## Applications currently represented

Contacts, Messages, Calls, Social, Gallery and Settings have individual application identifiers and local placeholder pages. Placeholder content explicitly describes what backend or local service is not yet connected. None of the pages sends network traffic or pretends to persist data.

## Input routing

The mod registers pl::input::registerTouchCallback and registerKeyCallback.

- Touch action values are masked with 0xFF; Android ACTION_UP activates a target.
- While the phone is Opening, Open or Closing, touch events and gameplay key events are consumed to prevent interaction with the game behind the phone. Back/Escape are handled as phone navigation. The inherited Mod Menu keybind callback also checks the PhoneCore state directly, closing the one-frame gap before the next frame updates the registry keybind block.
- App cards route to their app page.
- The in-app back control and Home control return to the app grid.
- The top-right X closes the phone.
- Android KEYCODE_BACK (4) and KEYCODE_ESCAPE (111) return to Home; from Home they close the phone. Both key-down and key-up are consumed.
- Touch/key/text callbacks only read or update the thread-safe phone state and HUD geometry. They do not access Minecraft objects from the Android input thread.

## Coordinate contract

The renderer uses HudSurfaceSize returned by Preloader. HudOverlay.onSizeChanged() sets this surface to its View width and height. MinecraftActivity forwards MotionEvent.getX()/getY() into PreloaderInput; the UI uses those coordinates against the HUD surface dimensions. The coordinate mapping is expected to match the Activity content surface, but it must still be confirmed on the LeviLauncher device because view insets and orientation can affect the effective bounds.

## Test coverage

tests/phone_ui_test.cpp supplies a deterministic 1000x600 HUD surface and captures submitted commands. It verifies hidden-state clearing, full-screen home content, navigation to Contacts, touch-down/up behavior, Android Back key-up/down behavior and the X close control.

The host test job builds against the pinned Preloader public headers at commit cc08b40a31471d3e2dedb267f5f17b28da2b0604. Runtime appearance and touch routing still require validation on a LeviLauncher device.

## Not yet implemented

- Text entry and Android soft-keyboard integration.
- Persistent contacts, conversations, posts and settings.
- Backend authentication, message delivery, presence or calling.
- The 3D phone mesh, offhand attachment, first-/third-person model and animation.


## Messages draft composer

The Messages page has a local-only draft composer:

- Compose calls Preloader showKeyboard() and opens the Android input method.
- Committed TextInputEvent text is routed to PhoneCore and appended to a 2,048-byte in-memory draft.
- The draft string is fetched separately from the per-frame state snapshot so Home/other apps do not copy draft text during every frame.
- Save draft and Android Back close the composer and hide the keyboard.
- The draft remains in process memory while the phone is open/closed; it is not persisted to disk or delivered to another player.
- Closing the phone through the X, HUD button, hotkey or module disable hides the keyboard if the composer was active.

This is an input/UI foundation only. There is no recipient selection, account service, network queue or message delivery implementation yet.
