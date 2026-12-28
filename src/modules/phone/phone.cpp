#include "phone.hpp"

#include "core/PhoneCore.hpp"
#include "core/Runtime.hpp"
#include <pl/Logger.hpp>
#include <pl/ModMenu.hpp>

namespace {
constexpr const char* kButtonId = "ephone.Phone.Button";
}

PhoneModule::PhoneModule()
    : Module("Ephone", "Open or store the in-game smartphone.") {
    moduleId = "ephone.Phone";
    masterEnabled = true;
    enabled = true;
}

PhoneModule::~PhoneModule() {
    ephone::phone::Core::instance().close();
    pl::modmenu::unregisterButton(kButtonId);
}

void PhoneModule::onInit() {
    registerPhoneButton();
}

void PhoneModule::onEnable() {
    registerPhoneButton();
}

void PhoneModule::onDisable() {
    ephone::phone::Core::instance().close();
}

void PhoneModule::onFrame() {
    if (!enabled) ephone::phone::Core::instance().close();
}

void PhoneModule::onKeybindEvent(const std::string& key, bool isDown) {
    if (key == "keybind" && isDown && enabled) {
        ephone::phone::Core::instance().toggle();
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
        .behavior(pl::modmenu::ButtonBehavior::Toggle)
        .defaultVisible(true)
        .stylePreset(pl::modmenu::ButtonStylePreset::Keycap)
        .styleColors(0x00000001, 0x00000001, 0x00000001)
        .sizeScale(1.0f, 1.0f)
        .onEvent([this](std::string_view, pl::modmenu::ButtonEvent event, float value) {
            if (event != pl::modmenu::ButtonEvent::StateChanged || !enabled) return;
            if (value > 0.5f) ephone::phone::Core::instance().open();
            else ephone::phone::Core::instance().close();
        })
        .registerButton();

    if (!mButtonRegistered) {
        pl::log::Logger::getOrCreate("Ephone").error("Phone HUD button registration failed");
    }
}
