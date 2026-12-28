#include "phone.hpp"

#include "core/PhoneCore.hpp"
#include "core/PhoneUi.hpp"
#include "core/Runtime.hpp"
#include <pl/Logger.hpp>
#include <pl/ModMenu.hpp>
#include <pl/Input.hpp>

namespace {
void closePhoneAndKeyboard() {
    if (ephone::phone::Core::instance().snapshot().composerActive) {
        pl::input::hideKeyboard();
    }
    ephone::phone::Core::instance().close();
}

void togglePhoneAndKeyboard() {
    const auto snapshot = ephone::phone::Core::instance().snapshot();
    if (snapshot.composerActive) pl::input::hideKeyboard();
    ephone::phone::Core::instance().toggle();
}

constexpr const char* kButtonId = "ephone.Phone.Button";
constexpr const char* kPhoneIcon = R"svg(<svg viewBox="0 0 24 24" xmlns="http://www.w3.org/2000/svg"><rect x="6" y="2" width="12" height="20" rx="2" fill="none" stroke="#FFFFFF" stroke-width="1.8"/><path d="M10 5h4M10 19h4" stroke="#FFFFFF" stroke-width="1.5" stroke-linecap="round"/></svg>)svg";
constexpr const char* kPhoneActiveIcon = R"svg(<svg viewBox="0 0 24 24" xmlns="http://www.w3.org/2000/svg"><rect x="6" y="2" width="12" height="20" rx="2" fill="#FFFFFF" stroke="#FFFFFF" stroke-width="1.2"/><path d="M10 5h4M10 19h4" stroke="#202020" stroke-width="1.5" stroke-linecap="round"/></svg>)svg";
}

PhoneModule::PhoneModule()
    : Module("Ephone", "Open or store the in-game smartphone.") {
    moduleId = "ephone.Phone";
    masterEnabled = true;
    enabled = true;
}

PhoneModule::~PhoneModule() {
    closePhoneAndKeyboard();
    pl::modmenu::unregisterButton(kButtonId);
}

void PhoneModule::onInit() {
    registerPhoneButton();
}

void PhoneModule::onEnable() {
    registerPhoneButton();
}

void PhoneModule::onDisable() {
    closePhoneAndKeyboard();
}

void PhoneModule::onKeybindEvent(const std::string& key, bool isDown) {
    if (key == "keybind" && isDown && enabled) {
        togglePhoneAndKeyboard();
    }
}

void PhoneModule::onMenuRegistered() {
    registerPhoneButton();
}

void PhoneModule::registerPhoneButton() {
    if (mButtonRegistered) return;

    mButtonRegistered = pl::modmenu::ButtonBuilder(kButtonId, "Ephone")
        .moduleId(moduleId)
        .modId(bedrocktools::core::Runtime::get().modId())
        .label("E")
        .behavior(pl::modmenu::ButtonBehavior::Click)
        .defaultVisible(true)
        .stylePreset(pl::modmenu::ButtonStylePreset::Keycap)
        .styleColors(0x00000001, 0x00000001, 0x00000001)
        .sizeScale(1.0f, 1.0f)
        .svgIcon(kPhoneIcon)
        .activeSvgIcon(kPhoneActiveIcon)
        .onEvent([this](std::string_view, pl::modmenu::ButtonEvent event, float) {
            if (event != pl::modmenu::ButtonEvent::Click || !enabled) return;
            togglePhoneAndKeyboard();
        })
        .registerButton();

    if (!mButtonRegistered) {
        pl::log::Logger::getOrCreate("Ephone").error("Phone HUD button registration failed");
    }
}
