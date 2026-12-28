#include "Runtime.hpp"
#include "AndroidLog.hpp"
#include "PhoneCore.hpp"
#include "PhoneUi.hpp"
#include "GameHooks.hpp"
#include "config/ConfigManager.hpp"
#include "launcher/ModuleMenu.hpp"
#include "launcher/OverlayBridge.hpp"
#include "modules/ModuleRegistry.hpp"
#include "modules/misc/nodisconnect.hpp"
#include "core/memory/Hooks.hpp"
#include <bedrocktools/events/EventBus.hpp>
#include <bedrocktools/memory/Signatures.hpp>
#include <pl/Input.hpp>
#include <atomic>
#include <cstring>
#include <dlfcn.h>
#include <fcntl.h>
#include <mutex>
#include <unistd.h>

namespace bedrocktools::core {
namespace {
std::atomic_bool enabled = false;
std::atomic_bool resolved = false;
std::atomic_bool installed = false;
std::mutex resolveMutex;
std::mutex installMutex;
thread_local bool resolvingFromDlopen = false;
void* (*dlopenOriginal)(const char*, int) = nullptr;
bedrocktools::hooks::Handle dlopenHook = nullptr;
bool eventsWired = false;
int containerDepth = 0;
int chatDepth = 0;

class ResolveGuard {
public:
    ResolveGuard() : mPrevious(resolvingFromDlopen) { resolvingFromDlopen = true; }
    ~ResolveGuard() { resolvingFromDlopen = mPrevious; }
private:
    bool mPrevious;
};

void* dlopenDetour(const char* filename, int flags) {
    void* handle = dlopenOriginal ? dlopenOriginal(filename, flags) : nullptr;
    if (handle && filename && !(flags & RTLD_NOLOAD) && !resolvingFromDlopen
        && std::strstr(filename, "libminecraftpe.so")) {
        Runtime::get().minecraftLoaded();
    }
    return handle;
}
}

Runtime& Runtime::get() {
    static Runtime runtime;
    return runtime;
}

const std::filesystem::path& Runtime::resourceDirectory() const noexcept {
    return mResourceDirectory;
}

const std::string& Runtime::modId() const noexcept {
    return mModId;
}

bool Runtime::launcherContext() const {
    int fd = open("/proc/self/cmdline", O_RDONLY);
    if (fd < 0) return false;
    char command[256]{};
    const auto size = read(fd, command, sizeof(command) - 1);
    close(fd);
    if (size <= 0) return false;
    return std::strcmp(command, "org.levimc.launcher") == 0
        || std::strcmp(command, "org.levimc.launcher:minecraft") == 0
        || std::strcmp(command, "com.mojang.minecraftpe") == 0;
}

bool Runtime::resolveSignatures() {
    EPHONE_LOGI("runtime", "Resolving Bedrock signatures for libminecraftpe.so");
    std::lock_guard lock(resolveMutex);
    if (resolved.load(std::memory_order_acquire)) return true;
    ResolveGuard guard;
    const bool ok = bedrocktools::memory::resolveAll("libminecraftpe.so");
    resolved.store(ok, std::memory_order_release);
    EPHONE_LOGI("runtime", "Signature resolution %s", ok ? "succeeded" : "failed");
    return ok;
}

void Runtime::wireEvents() {
    if (eventsWired) return;
    eventsWired = true;
    using namespace bedrocktools::events;
    bus().subscribe<FrameEvent>([](auto&) {
        ephone::phone::Core::instance().tick();
        ModuleRegistry::get().setKeybindBlocked(
            containerDepth > 0 || chatDepth > 0 ||
            ephone::phone::Core::instance().capturesGameInput());
        ModuleRegistry::get().onFrame();
        // Render/clear the phone independently of the module enabled state.
        ephone::phone::ui::render();
        launcher::pollOverlayBridge();
    });
    bus().subscribe<MouseInputEvent>([](auto& event) {
        if (ephone::phone::Core::instance().capturesGameInput()) {
            event.cancel();
            return;
        }
        if (ModuleRegistry::get().onMouseEvent(event.button, event.down)) event.cancel();
    });
    bus().subscribe<ScreenStateEvent>([](auto& event) {
        int& depth = event.screen == ScreenKind::Container ? containerDepth : chatDepth;
        if (event.phase == ScreenPhase::Opened) ++depth;
        else if (depth > 0) --depth;
        ModuleRegistry::get().setKeybindBlocked(
            containerDepth > 0 || chatDepth > 0 ||
            ephone::phone::Core::instance().capturesGameInput());
    });
    EPHONE_LOGI("events", "Frame, screen, mouse, touch, key and text callbacks registered");
    pl::input::registerMouseCallback([](const pl::input::MouseEvent& input) {
        MouseInputEvent event{input.button, input.isDown};
        bus().publish(event);
        return event.cancelled();
    });
    pl::input::registerTouchCallback([](const pl::input::TouchEvent& input) {
        return ephone::phone::ui::handleTouch(input);
    });
    pl::input::registerKeyCallback([](const pl::input::KeyEvent& input) {
        return ephone::phone::ui::handleKey(input);
    });
    pl::input::registerTextInputCallback([](const pl::input::TextInputEvent& input) {
        return ephone::phone::ui::handleTextInput(input);
    });
}

bool Runtime::install() {
    EPHONE_LOGI("runtime", "Install requested");
    std::lock_guard lock(installMutex);
    if (installed.load(std::memory_order_acquire)) {
        EPHONE_LOGD("runtime", "Install skipped: already installed");
        return true;
    }
    if (!resolved.load(std::memory_order_acquire) && !resolveSignatures()) {
        EPHONE_LOGE("runtime", "Install aborted: signature resolution failed");
        return false;
    }
    if (!gamehooks::install()) {
        EPHONE_LOGE("runtime", "Install aborted: game hook installation failed");
        return false;
    }
    registerAllModules();
    wireEvents();
    ModuleRegistry::get().initialize();
    bedrocktools::config::ConfigManager::get().load();
    registerModulesWithLauncher();
    installed.store(true, std::memory_order_release);
    EPHONE_LOGI("runtime", "Install completed successfully");
    return true;
}

void Runtime::minecraftLoaded() {
    EPHONE_LOGI("runtime", "Minecraft library load detected");
    if (!resolveSignatures()) {
        EPHONE_LOGE("runtime", "Minecraft signature resolution failed after load");
        return;
    }
    if (enabled.load(std::memory_order_acquire)) install();
}

bool Runtime::load(pl::mod::ModContext& context) {
    EPHONE_LOGI("lifecycle", "load begin");
    mModId = context.id();
    launcher::initializeOverlayBridge(context.javaVm());
    mResourceDirectory = context.resourceDir();
    bedrocktools::config::ConfigManager::get().setConfigPath((context.configDir() / "config.json").string());
    if (!launcherContext()) {
        EPHONE_LOGW("lifecycle", "load outside supported launcher process; hooks deferred");
        return true;
    }
    void* minecraft = dlopen("libminecraftpe.so", RTLD_NOW | RTLD_NOLOAD);
    if (minecraft) {
        resolveSignatures();
        dlclose(minecraft);
        return true;
    }
    EPHONE_LOGI("lifecycle", "Minecraft library not loaded yet; installing dlopen observer");
    bedrocktools::hooks::LibraryHandle libdl = bedrocktools::hooks::openLibrary("libdl.so");
    if (!libdl) {
        EPHONE_LOGE("lifecycle", "Unable to open libdl.so; deferred load observer unavailable");
        return true;
    }
    void* symbol = reinterpret_cast<void*>(bedrocktools::hooks::symbol(libdl, "dlopen"));
    if (symbol) {
        dlopenHook = bedrocktools::hooks::install(symbol, reinterpret_cast<void*>(dlopenDetour), reinterpret_cast<void**>(&dlopenOriginal));
        EPHONE_LOGI("lifecycle", "dlopen observer installation %s", dlopenHook ? "succeeded" : "failed");
    } else {
        EPHONE_LOGE("lifecycle", "dlopen symbol not found in libdl.so");
    }
    bedrocktools::hooks::closeLibrary(libdl);
    EPHONE_LOGI("lifecycle", "load complete; mod_id=%s", mModId.c_str());
    return true;
}

bool Runtime::enable(pl::mod::ModContext&) {
    EPHONE_LOGI("lifecycle", "enable begin");
    NoDisconnectModule::setRuntimeActive(true);
    enabled.store(true, std::memory_order_release);
    if (!launcherContext()) {
        EPHONE_LOGW("lifecycle", "Enable outside supported launcher process; runtime remains inactive");
        return true;
    }
    if (!resolved.load(std::memory_order_acquire)) {
        void* minecraft = dlopen("libminecraftpe.so", RTLD_NOW | RTLD_NOLOAD);
        if (!minecraft) {
            EPHONE_LOGW("lifecycle", "Minecraft library is not loaded; waiting for dlopen observer");
            return true;
        }
        resolveSignatures();
        dlclose(minecraft);
    }
    const bool installedNow = install();
    EPHONE_LOGI("lifecycle", "enable finished; install=%s", installedNow ? "ok" : "pending_or_failed");
    return true;
}

bool Runtime::disable(pl::mod::ModContext&) {
    EPHONE_LOGI("lifecycle", "disable begin");
    NoDisconnectModule::setRuntimeActive(false);
    enabled.store(false, std::memory_order_release);
    bedrocktools::config::ConfigManager::get().flush();
    return true;
}

bool Runtime::unload(pl::mod::ModContext&) {
    EPHONE_LOGI("lifecycle", "unload begin");
    NoDisconnectModule::setRuntimeActive(false);
    enabled.store(false, std::memory_order_release);
    bedrocktools::config::ConfigManager::get().flush();
    return true;
}

}
