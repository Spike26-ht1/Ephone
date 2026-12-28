#include "core/PhoneCore.hpp"
#include "core/PhoneUi.hpp"

#include <pl/ModMenu.hpp>

#include <cassert>
#include <chrono>
#include <cstdint>
#include <string>
#include <thread>
#include <vector>

namespace {
pl::modmenu::HudSurfaceSize g_surface{1000.0f, 600.0f};
std::vector<pl::modmenu::DrawCommand> g_commands;
}

namespace pl::modmenu {
HudSurfaceSize getHudSurfaceSize() { return g_surface; }
void submitDrawCommands(std::string_view, std::span<const DrawCommand> commands) {
    g_commands.assign(commands.begin(), commands.end());
}
}

namespace pl::input {
int g_keyboardShown = 0;
int g_keyboardHidden = 0;
void showKeyboard() { ++g_keyboardShown; }
void hideKeyboard() { ++g_keyboardHidden; }
}

static bool hasText(const char* needle) {
    for (const auto& command : g_commands) {
        if (command.type == pl::modmenu::DrawCommandType::Text &&
            command.text.find(needle) != std::string::npos) return true;
    }
    return false;
}

static void settleOpen() {
    auto& core = ephone::phone::Core::instance();
    std::this_thread::sleep_for(std::chrono::milliseconds(120));
    core.tick();
    std::this_thread::sleep_for(std::chrono::milliseconds(120));
    core.tick();
    assert(core.snapshot().state == ephone::phone::State::Open);
}

int main() {
    using ephone::phone::App;
    using ephone::phone::Core;
    using ephone::phone::State;

    auto& core = Core::instance();
    core.close();
    core.tick();
    ephone::phone::ui::render();
    assert(g_commands.empty());

    core.open();
    settleOpen();
    ephone::phone::ui::render();
    assert(!g_commands.empty());
    assert(hasText("EPHONE"));
    assert(hasText("Your apps"));
    assert(hasText("Messages"));

    // Ordinary gameplay keys are consumed while the phone is visible.
    const pl::input::KeyEvent movementKey{.keyCode = 51, .unicodeChar = 'w', .isKeyDown = true};
    assert(ephone::phone::ui::handleKey(movementKey));
    assert(core.snapshot().state == State::Open);
    assert(core.snapshot().app == App::Home);

    // Touch down is consumed without changing pages; ACTION_UP selects Contacts.
    const pl::input::TouchEvent contactsDown{.action = 0, .pointerId = 0, .x = 40.0f, .y = 160.0f};
    assert(ephone::phone::ui::handleTouch(contactsDown));
    assert(core.snapshot().app == App::Home);

    // The first card is Contacts at (27, 147) for the mocked 1000x600 HUD surface.
    const pl::input::TouchEvent contactsTap{.action = 1, .pointerId = 0, .x = 40.0f, .y = 160.0f};
    assert(ephone::phone::ui::handleTouch(contactsTap));
    assert(core.snapshot().app == App::Contacts);

    ephone::phone::ui::render();
    assert(hasText("No contacts yet"));
    assert(hasText("Contacts"));

    // Android BACK key-up is consumed, and key-down returns to Home.
    const pl::input::KeyEvent backUp{.keyCode = 4, .unicodeChar = 0, .isKeyDown = false};
    assert(ephone::phone::ui::handleKey(backUp));
    assert(core.snapshot().app == App::Contacts);

    const pl::input::KeyEvent back{.keyCode = 4, .unicodeChar = 0, .isKeyDown = true};
    assert(ephone::phone::ui::handleKey(back));
    assert(core.snapshot().app == App::Home);

    // Messages opens an Android keyboard-backed local draft composer.
    const pl::input::TouchEvent messagesTap{.action = 1, .pointerId = 0, .x = 400.0f, .y = 160.0f};
    assert(ephone::phone::ui::handleTouch(messagesTap));
    assert(core.snapshot().app == App::Messages);
    ephone::phone::ui::render();
    assert(hasText("No conversations"));

    const pl::input::TouchEvent composeTap{.action = 1, .pointerId = 0, .x = 70.0f, .y = 350.0f};
    assert(ephone::phone::ui::handleTouch(composeTap));
    assert(core.snapshot().composerActive);
    assert(pl::input::g_keyboardShown == 1);

    const pl::input::TextInputEvent committedText{.text = "Meet me in the lobby"};
    assert(ephone::phone::ui::handleTextInput(committedText));
    assert(core.draft() == "Meet me in the lobby");
    ephone::phone::ui::render();
    assert(hasText("New message draft"));
    assert(hasText("Meet me in the lobby"));

    // The on-screen Save Draft control stores the text in local process memory.
    assert(ephone::phone::ui::handleTouch(composeTap));
    assert(!core.snapshot().composerActive);
    assert(pl::input::g_keyboardHidden == 1);
    ephone::phone::ui::render();
    assert(hasText("Draft in this session"));

    // Reopening the composer and pressing Back also dismisses the keyboard.
    assert(ephone::phone::ui::handleTouch(composeTap));
    assert(core.snapshot().composerActive);
    assert(pl::input::g_keyboardShown == 2);
    assert(ephone::phone::ui::handleKey(back));
    assert(!core.snapshot().composerActive);
    assert(core.snapshot().app == App::Messages);
    assert(pl::input::g_keyboardHidden == 2);

    // Back returns to Home; the next Back closes the phone.
    assert(ephone::phone::ui::handleKey(back));
    assert(core.snapshot().app == App::Home);
    assert(ephone::phone::ui::handleKey(back));
    assert(core.snapshot().state == State::Closing);

    // A top-right close tap is also available directly from Home.
    core.open();
    settleOpen();
    const pl::input::TouchEvent closeTap{.action = 1, .pointerId = 0, .x = 945.0f, .y = 50.0f};
    assert(ephone::phone::ui::handleTouch(closeTap));
    assert(core.snapshot().state == State::Closing);
    return 0;
}
