#pragma once

#include "modules/Module.hpp"

class PhoneModule final : public Module {
public:
    PhoneModule();
    ~PhoneModule() override;

    void onInit() override;
    void onEnable() override;
    void onDisable() override;
    void onFrame() override;
    void onKeybindEvent(const std::string& key, bool isDown) override;
    void onMenuRegistered() override;

private:
    void registerPhoneButton();

    bool mButtonRegistered{false};
};
