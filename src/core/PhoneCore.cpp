#include "PhoneCore.hpp"

#include <algorithm>
#include <cmath>

namespace ephone::phone {
namespace {
constexpr float kTransitionSeconds = 0.20f;
constexpr float kMaximumFrameDelta = 0.10f;
}

Core& Core::instance() noexcept {
    static Core core;
    return core;
}

void Core::toggle() noexcept {
    std::lock_guard lock(mMutex);
    if (mState == State::Hidden || mState == State::Closing) {
        mState = State::Opening;
    } else {
        mState = State::Closing;
    }
    mLastFrame = std::chrono::steady_clock::now();
}

void Core::open() noexcept {
    std::lock_guard lock(mMutex);
    if (mState == State::Open || mState == State::Opening) return;
    mState = State::Opening;
    mLastFrame = std::chrono::steady_clock::now();
}

void Core::close() noexcept {
    std::lock_guard lock(mMutex);
    if (mState == State::Hidden || mState == State::Closing) return;
    mState = State::Closing;
    mLastFrame = std::chrono::steady_clock::now();
}

void Core::navigate(App app) noexcept {
    std::lock_guard lock(mMutex);
    if (mState == State::Hidden || mState == State::Closing) return;
    mApp = app;
}

void Core::tick() noexcept {
    const auto now = std::chrono::steady_clock::now();
    std::lock_guard lock(mMutex);
    if (mState != State::Opening && mState != State::Closing) {
        mLastFrame = now;
        return;
    }

    if (mLastFrame.time_since_epoch().count() == 0) {
        mLastFrame = now;
        return;
    }

    const auto elapsed = std::chrono::duration<float>(now - mLastFrame).count();
    mLastFrame = now;
    const float delta = std::clamp(elapsed, 0.0f, kMaximumFrameDelta);
    const float step = delta / kTransitionSeconds;

    if (mState == State::Opening) {
        mTransition = std::min(1.0f, mTransition + step);
        if (mTransition >= 1.0f) mState = State::Open;
    } else {
        mTransition = std::max(0.0f, mTransition - step);
        if (mTransition <= 0.0f) {
            mState = State::Hidden;
            mApp = App::Home;
        }
    }
}

Snapshot Core::snapshot() const noexcept {
    std::lock_guard lock(mMutex);
    const bool visible = mState != State::Hidden;
    const bool capture = mState != State::Hidden;
    return {mState, mApp, mTransition, visible, capture};
}

bool Core::capturesGameInput() const noexcept {
    std::lock_guard lock(mMutex);
    return mState != State::Hidden;
}

} // namespace ephone::phone
