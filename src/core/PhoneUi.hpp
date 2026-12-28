#pragma once

#include <pl/Input.hpp>

namespace ephone::phone::ui {

void render();
bool handleTouch(const pl::input::TouchEvent& event);
bool handleKey(const pl::input::KeyEvent& event);
bool handleTextInput(const pl::input::TextInputEvent& event);

} // namespace ephone::phone::ui
