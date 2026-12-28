# Ephone Phone Core

## Scope

This increment adds the native smartphone state controller. It deliberately does not claim to render the phone or provide an Android HUD button yet.

## State machine

- `Hidden`: phone is stored; game input is not captured.
- `Opening`: presentation transition advances over 200 ms.
- `Open`: phone is presented; game input is captured.
- `Closing`: reverse transition advances over 200 ms; on completion the app returns to Home.

Requests (`open`, `close`, `toggle`, `navigate`) are mutex-protected and can be issued from a launcher callback. `tick` must be called from the game frame thread. Frame delta is clamped to 100 ms to avoid a large jump after a stall.

## Applications

The initial app identifiers are Home, Contacts, Messages, Calls, Social, Gallery, and Settings. They are routing identifiers only; no backend or UI implementation is implied.

## Integration

`Runtime::wireEvents` advances the controller from `FrameEvent`. Future UI and HUD work should consume `Core::snapshot()` and call `Core::toggle()` / `Core::close()`. Do not call Minecraft SDK functions from a JNI/UI thread.

## Threading

The controller protects its mutable state with a mutex. It does not perform I/O, allocate network resources, call JNI, or access Bedrock objects.
