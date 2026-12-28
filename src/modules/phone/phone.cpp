#include "phone.hpp"

#include "core/PhoneCore.hpp"
#include "core/PhoneUi.hpp"
#include "core/Runtime.hpp"
#include <pl/Logger.hpp>
#include <pl/ModMenu.hpp>

namespace {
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
    if (!enabled) {
        ephone::phone::Core::instance().close();
        ephone::phone::ui::render();
        return;
    }
    ephone::phone::ui::render();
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
        .svgIcon(kPhoneIcon)
        .activeSvgIcon(kPhoneActiveIcon)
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
