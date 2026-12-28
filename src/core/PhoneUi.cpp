#include "PhoneUi.hpp"

#include "PhoneCore.hpp"

#include <pl/ModMenu.hpp>
#include <algorithm>
#include <array>
#include <cmath>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace ephone::phone::ui {
namespace {

constexpr std::string_view kModuleId{"ephone.Phone"};
constexpr int kMotionActionMask = 0xFF;
constexpr int kMotionActionUp = 1;
constexpr int kAndroidKeyBack = 4;
constexpr int kAndroidKeyEscape = 111;

struct AppInfo {
    App app;
    const char* title;
    const char* subtitle;
    const char* glyph;
    std::uint32_t accent;
    const char* emptyTitle;
    const char* emptyBody;
};

constexpr std::array<AppInfo, 6> kApps{{
    {App::Contacts, "Contacts", "People you know", "C", 0xFF53B7A5,
     "No contacts yet", "Connect an Ephone account to sync people."},
    {App::Messages, "Messages", "Private conversations", "M", 0xFF629BE8,
     "No conversations", "Connect Ephone messaging to send messages."},
    {App::Calls, "Calls", "Voice communication", "P", 0xFF62BA7A,
     "Calling is not connected", "Voice calls need the Ephone voice service."},
    {App::Social, "Social", "Community feed", "S", 0xFFB27AE5,
     "Your feed is empty", "Your feed appears after account sign-in."},
    {App::Gallery, "Gallery", "Shared media", "G", 0xFFE3A45E,
     "No shared media", "Shared media appears after storage setup."},
    {App::Settings, "Settings", "Phone preferences", "T", 0xFF8A9AAE,
     "Phone settings", "Phone preferences will be available here."},
}};

struct Rect {
    float x;
    float y;
    float w;
    float h;
};

struct Layout {
    float width{};
    float height{};
    float margin{};
    float headerBottom{};
    float tileHeight{};
    int columns{};
    std::array<Rect, 6> tiles{};
    Rect back{};
    Rect home{};
    Rect close{};
    Rect messageAction{};
};

Layout makeLayout(float width, float height) {
    Layout layout{};
    layout.width = width;
    layout.height = height;
    layout.margin = std::clamp(std::min(width, height) * 0.045f, 14.0f, 34.0f);
    layout.headerBottom = std::max(92.0f, height * 0.22f);
    layout.columns = width > height * 1.12f ? 3 : 2;

    const float gap = std::clamp(layout.margin * 0.55f, 10.0f, 22.0f);
    const float availableWidth = width - 2.0f * layout.margin - gap * (layout.columns - 1);
    const float tileWidth = std::max(1.0f, availableWidth / layout.columns);
    layout.tileHeight = std::clamp(height * (layout.columns == 3 ? 0.19f : 0.145f), 66.0f, 124.0f);
    const float startY = layout.headerBottom + layout.margin * 0.55f;

    for (std::size_t i = 0; i < layout.tiles.size(); ++i) {
        const int row = static_cast<int>(i) / layout.columns;
        const int column = static_cast<int>(i) % layout.columns;
        layout.tiles[i] = {
            layout.margin + column * (tileWidth + gap),
            startY + row * (layout.tileHeight + gap),
            tileWidth,
            layout.tileHeight
        };
    }

    layout.back = {layout.margin, layout.margin + 12.0f, 58.0f, 42.0f};
    layout.home = {width * 0.5f - 42.0f, height - layout.margin - 34.0f, 84.0f, 30.0f};
    layout.close = {width - layout.margin - 48.0f, layout.margin + 12.0f, 48.0f, 42.0f};
    const float messageCardY = height * 0.34f;
    const float messageCardHeight = std::min(height * 0.32f, 190.0f);
    layout.messageAction = {
        layout.margin * 2.0f,
        messageCardY + messageCardHeight - 54.0f,
        std::min(164.0f, width - 4.0f * layout.margin),
        38.0f
    };
    return layout;
}

void addRect(std::vector<pl::modmenu::DrawCommand>& out, Rect rect,
             std::uint32_t color, bool outline = false, float thickness = 1.0f) {
    pl::modmenu::DrawCommand command{};
    command.type = outline ? pl::modmenu::DrawCommandType::Rect
                           : pl::modmenu::DrawCommandType::RectFilled;
    command.x = rect.x;
    command.y = rect.y;
    command.w = rect.w;
    command.h = rect.h;
    command.color = color;
    command.size = thickness;
    out.push_back(std::move(command));
}

void addText(std::vector<pl::modmenu::DrawCommand>& out, float x, float y,
             std::string value, float size, std::uint32_t color) {
    pl::modmenu::DrawCommand command{};
    command.type = pl::modmenu::DrawCommandType::Text;
    command.x = x;
    command.y = y;
    command.color = color;
    command.size = size;
    command.text = std::move(value);
    out.push_back(std::move(command));
}

const AppInfo* findApp(App app) {
    const auto it = std::find_if(kApps.begin(), kApps.end(),
        [app](const AppInfo& entry) { return entry.app == app; });
    return it == kApps.end() ? nullptr : &*it;
}

} // namespace

void render() {
    const auto snapshot = Core::instance().snapshot();
    std::vector<pl::modmenu::DrawCommand> commands;

    if (snapshot.state == State::Hidden) {
        pl::modmenu::submitDrawCommands(kModuleId, commands);
        return;
    }

    const auto surface = pl::modmenu::getHudSurfaceSize();
    if (!std::isfinite(surface.width) || !std::isfinite(surface.height) ||
        surface.width <= 0.0f || surface.height <= 0.0f) {
        pl::modmenu::submitDrawCommands(kModuleId, commands);
        return;
    }

    const auto layout = makeLayout(surface.width, surface.height);
    commands.reserve(48);
    const std::string draft = snapshot.app == App::Messages ? Core::instance().draft() : std::string{};

    addRect(commands, {0.0f, 0.0f, layout.width, layout.height}, 0xF20C111B);
    addRect(commands, {0.0f, 0.0f, layout.width, layout.height * 0.145f}, 0xFF111A28);
    addText(commands, layout.margin, layout.margin + 8.0f, "EPHONE", 15.0f, 0xFF83C9FF);
    addText(commands, layout.margin, layout.margin + 34.0f, "Connected to your world", 10.0f, 0xFF9BAFC5);
    addRect(commands, layout.close, 0xFF26364A);
    addText(commands, layout.close.x + 17.0f, layout.close.y + 28.0f, "X", 15.0f, 0xFFFFFFFF);

    if (snapshot.app == App::Home) {
        addText(commands, layout.margin, layout.headerBottom - 6.0f, "Your apps", 23.0f, 0xFFF3F6FA);
        addText(commands, layout.margin, layout.headerBottom + 15.0f, "Choose an application", 11.0f, 0xFF9BAFC5);

        for (std::size_t i = 0; i < kApps.size(); ++i) {
            const auto& app = kApps[i];
            const auto rect = layout.tiles[i];
            addRect(commands, rect, 0xFF1C2736);
            addRect(commands, {rect.x, rect.y, 4.0f, rect.h}, app.accent);
            addRect(commands, {rect.x + 15.0f, rect.y + 13.0f, 38.0f, 38.0f}, app.accent);
            addText(commands, rect.x + 28.0f, rect.y + 39.0f, app.glyph, 18.0f, 0xFFFFFFFF);
            addText(commands, rect.x + 64.0f, rect.y + 29.0f, app.title, 14.0f, 0xFFF3F6FA);
            addText(commands, rect.x + 64.0f, rect.y + 48.0f, app.subtitle, 9.0f, 0xFF9BAFC5);
        }

        addText(commands, layout.margin, layout.height - layout.margin - 8.0f,
                "LOCAL PHONE PREVIEW  |  SERVICES NOT CONNECTED", 9.0f, 0xFF74869B);
    } else {
        const auto* app = findApp(snapshot.app);
        if (!app) {
            Core::instance().navigate(App::Home);
            pl::modmenu::submitDrawCommands(kModuleId, commands);
            return;
        }

        addRect(commands, layout.back, 0xFF26364A);
        addText(commands, layout.back.x + 17.0f, layout.back.y + 27.0f, "<", 22.0f, 0xFFFFFFFF);
        addText(commands, layout.back.x + layout.back.w + 12.0f,
                layout.back.y + 16.0f, app->title, 21.0f, 0xFFF3F6FA);
        addText(commands, layout.back.x + layout.back.w + 12.0f,
                layout.back.y + 34.0f, app->subtitle, 10.0f, 0xFF9BAFC5);

        const float cardY = layout.height * 0.34f;
        const float cardHeight = std::min(layout.height * 0.32f, 190.0f);
        const Rect card{layout.margin, cardY, layout.width - 2.0f * layout.margin, cardHeight};
        addRect(commands, card, 0xFF1C2736);

        if (snapshot.app == App::Messages) {
            if (snapshot.composerActive) {
                addText(commands, card.x + layout.margin, card.y + 42.0f,
                        "New message draft", 16.0f, 0xFFF3F6FA);
                const std::string preview = draft.empty()
                    ? "Type using the Android keyboard."
                    : draft.substr(0, 58);
                addText(commands, card.x + layout.margin, card.y + 72.0f,
                        preview, 11.0f, 0xFF9BAFC5);
                addText(commands, card.x + layout.margin, card.y + 92.0f,
                        "Saved locally only - not delivered", 9.0f, 0xFF74869B);
            } else if (!draft.empty()) {
                addText(commands, card.x + layout.margin, card.y + 42.0f,
                        "Draft saved locally", 16.0f, 0xFFF3F6FA);
                addText(commands, card.x + layout.margin, card.y + 72.0f,
                        draft.substr(0, 58), 11.0f, 0xFF9BAFC5);
            } else {
                addText(commands, card.x + layout.margin, card.y + 42.0f,
                        app->emptyTitle, 18.0f, 0xFFF3F6FA);
                addText(commands, card.x + layout.margin, card.y + 72.0f,
                        app->emptyBody, 11.0f, 0xFF9BAFC5);
            }

            addRect(commands, layout.messageAction, 0xFF315477);
            addText(commands, layout.messageAction.x + 16.0f,
                    layout.messageAction.y + 25.0f,
                    snapshot.composerActive ? "Save draft" : "Compose",
                    11.0f, 0xFFFFFFFF);
        } else {
            addText(commands, card.x + layout.margin, card.y + 48.0f,
                    app->emptyTitle, 18.0f, 0xFFF3F6FA);
            addText(commands, card.x + layout.margin, card.y + 78.0f,
                    app->emptyBody, 11.0f, 0xFF9BAFC5);
        }

        addRect(commands, layout.home, 0xFF26364A);
        addText(commands, layout.home.x + 19.0f, layout.home.y + 20.0f,
                "Home", 11.0f, 0xFFFFFFFF);
    }

    pl::modmenu::submitDrawCommands(kModuleId, commands);
}

bool handleTouch(const pl::input::TouchEvent& event) {
    if (!Core::instance().capturesGameInput()) return false;

    const int action = event.action & kMotionActionMask;
    if (action != kMotionActionUp) return true;

    const auto surface = pl::modmenu::getHudSurfaceSize();
    if (!std::isfinite(surface.width) || !std::isfinite(surface.height) ||
        surface.width <= 0.0f || surface.height <= 0.0f ||
        !std::isfinite(event.x) || !std::isfinite(event.y)) {
        return true;
    }

    const auto layout = makeLayout(surface.width, surface.height);
    const auto inside = [&event](Rect rect) {
        return event.x >= rect.x && event.x <= rect.x + rect.w &&
               event.y >= rect.y && event.y <= rect.y + rect.h;
    };

    const auto snapshot = Core::instance().snapshot();
    if (inside(layout.close)) {
        if (snapshot.composerActive) pl::input::hideKeyboard();
        Core::instance().close();
        return true;
    }

    if (snapshot.app == App::Home) {
        for (std::size_t i = 0; i < layout.tiles.size(); ++i) {
            if (inside(layout.tiles[i])) {
                Core::instance().navigate(kApps[i].app);
                break;
            }
        }
        return true;
    }

    if (snapshot.app == App::Messages && inside(layout.messageAction)) {
        if (snapshot.composerActive) {
            Core::instance().finishCompose();
            pl::input::hideKeyboard();
        } else if (Core::instance().beginCompose()) {
            pl::input::showKeyboard();
        }
        return true;
    }

    if (inside(layout.back) || inside(layout.home)) {
        if (snapshot.composerActive) {
            Core::instance().finishCompose();
            pl::input::hideKeyboard();
        }
        Core::instance().navigate(App::Home);
    }
    return true;
}

bool handleKey(const pl::input::KeyEvent& event) {
    if (!Core::instance().capturesGameInput()) return false;

    const bool isBack = event.keyCode == kAndroidKeyBack ||
                        event.keyCode == kAndroidKeyEscape;
    if (!isBack) return true; // Prevent gameplay keys (movement, slots, actions) reaching Bedrock.
    if (!event.isKeyDown) return true;

    const auto snapshot = Core::instance().snapshot();
    if (snapshot.composerActive) {
        Core::instance().finishCompose();
        pl::input::hideKeyboard();
        return true;
    }
    if (snapshot.app != App::Home) Core::instance().navigate(App::Home);
    else Core::instance().close();
    return true;
}

bool handleTextInput(const pl::input::TextInputEvent& event) {
    const auto snapshot = Core::instance().snapshot();
    if (!snapshot.composerActive) return false;
    Core::instance().appendDraft(event.text);
    return true;
}

} // namespace ephone::phone::ui
