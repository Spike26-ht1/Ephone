# Ephone Phone Core

## Scope

This increment adds the native smartphone state controller and registers a dedicated LeviLauncher HUD button through the existing Preloader ModMenu ButtonBuilder. The button requests opening/closing; the state controller itself does not yet draw the phone screen or render a 3D handset.

## State machine

- `Hidden`: phone is stored; game input is not captured.
- `Opening`: presentation transition advances over 200 ms.
- `Open`: phone is presented; game input is captured.
- `Closing`: reverse transition advances over 200 ms; on completion the app returns to Home.

Requests (`open`, `close`, `toggle`, `navigate`) are mutex-protected and can be issued from a launcher callback. `tick` must be called from the game frame thread. Frame delta is clamped to 100 ms to avoid a large jump after a stall.

## Applications

The initial app identifiers are Home, Contacts, Messages, Calls, Social, Gallery, and Settings. They are routing identifiers. Messages has a local-only draft buffer capped at 2,048 bytes; draft contents are held in process memory and are not delivered or persisted.

## Integration

`Runtime::wireEvents` advances the controller from `FrameEvent`. The Ephone module registers `ephone.Phone.Button` as a stateless click action that calls `Core::toggle()`. Keyboard binding also calls `Core::toggle()`. PhoneUi consumes `Core::snapshot()` and renders the full-screen launcher through Preloader draw commands. Do not call Minecraft SDK functions from a JNI/UI thread.

## Threading

The controller protects its mutable state with a mutex. The runtime advances it from `FrameEvent`, suppresses game mouse input, and routes Preloader touch/key events while the phone is transitioning or open. It does not perform I/O, allocate network resources, call JNI, or access Bedrock objects.

## Automated test

`tests/phone_core_test.cpp` covers initial hidden state, open/close transitions, app routing, input-capture state, toggle behavior, and reversing a close request. GitHub Actions compiles and runs this test with the host compiler before the Android build.
