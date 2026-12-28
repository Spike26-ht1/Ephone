#pragma once

#include <chrono>
#include <cstdint>
#include <mutex>

namespace ephone::phone {

enum class State : std::uint8_t { Hidden, Opening, Open, Closing };
enum class App : std::uint8_t { Home, Contacts, Messages, Calls, Social, Gallery, Settings };

struct Snapshot {
    State state{State::Hidden};
    App app{App::Home};
    float transition{0.0f}; // 0 = stored, 1 = fully presented
    bool visible{false};
    bool capturesInput{false};
};

class Core final {
public:
    static Core& instance() noexcept;

    // Thread-safe requests; state transitions are advanced from the game frame.
    void toggle() noexcept;
    void open() noexcept;
    void close() noexcept;
    void navigate(App app) noexcept;
    void tick() noexcept;

    Snapshot snapshot() const noexcept;
    bool capturesGameInput() const noexcept;

private:
    Core() = default;
    mutable std::mutex mMutex;
    State mState{State::Hidden};
    App mApp{App::Home};
    float mTransition{0.0f};
    std::chrono::steady_clock::time_point mLastFrame{};
};

} // namespace ephone::phone
