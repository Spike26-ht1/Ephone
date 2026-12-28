#include "core/PhoneCore.hpp"

#include <cassert>
#include <chrono>
#include <thread>

using ephone::phone::App;
using ephone::phone::Core;
using ephone::phone::State;

namespace {
void advanceFrames(Core& phone, int count = 4) {
    for (int i = 0; i < count; ++i) {
        std::this_thread::sleep_for(std::chrono::milliseconds(60));
        phone.tick();
    }
}
}

int main() {
    auto& phone = Core::instance();

    assert(phone.snapshot().state == State::Hidden);
    assert(!phone.capturesGameInput());
    assert(!phone.beginCompose());

    phone.open();
    assert(phone.snapshot().state == State::Opening);
    assert(phone.capturesGameInput());

    phone.navigate(App::Messages);
    assert(phone.snapshot().app == App::Messages);
    advanceFrames(phone);
    assert(phone.snapshot().state == State::Open);
    assert(phone.snapshot().transition == 1.0f);

    assert(phone.beginCompose());
    phone.appendDraft("A local draft");
    assert(phone.snapshot().composerActive);
    assert(phone.draft() == "A local draft");
    phone.finishCompose();
    assert(!phone.snapshot().composerActive);
    assert(phone.draft() == "A local draft");

    phone.close();
    assert(phone.snapshot().state == State::Closing);
    advanceFrames(phone);
    assert(phone.snapshot().state == State::Hidden);
    assert(phone.snapshot().app == App::Home);
    assert(!phone.snapshot().composerActive);
    assert(phone.draft() == "A local draft");
    assert(!phone.capturesGameInput());

    phone.clearDraft();
    assert(phone.draft().empty());

    phone.navigate(App::Messages);
    assert(phone.beginCompose());
    phone.appendDraft(std::string(2047, 'x'));
    phone.appendDraft("yz");
    assert(phone.draft().size() == 2047);
    phone.finishCompose();
    phone.clearDraft();

    phone.toggle();
    assert(phone.snapshot().state == State::Opening);
    advanceFrames(phone);
    assert(phone.snapshot().state == State::Open);

    phone.toggle();
    assert(phone.snapshot().state == State::Closing);
    phone.toggle(); // Reversing a close request must reopen from current progress.
    assert(phone.snapshot().state == State::Opening);
    advanceFrames(phone);
    assert(phone.snapshot().state == State::Open);
    return 0;
}
