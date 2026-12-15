#pragma once
#include <cstdint>

namespace mirror {

// Sample on every script tick, including while the option is unavailable.
// A release starts a new neutral interval. No press can span a lost sample
// window, focus change, cancellation or switch of input device.
class Hold {
    enum class State { blocked, neutral, keyboard, controller };
    State state_{State::blocked};
    std::uint64_t last_{};
    std::uint64_t since_{};
    unsigned progress_{};

public:
    constexpr unsigned progress() const noexcept { return progress_; }

    constexpr bool tick(std::uint64_t nowMs, bool eligible, bool key,
                        bool pad, bool cancel) noexcept {
        if (nowMs < last_ || nowMs - last_ > 200) state_ = State::blocked;
        last_ = nowMs;
        progress_ = 0;
        if (!eligible || cancel || (key && pad)) {
            state_ = State::blocked;
            return false;
        }
        if (!key && !pad) {
            if (state_ != State::neutral) since_ = nowMs;
            state_ = State::neutral;
            return false;
        }

        const auto input = key ? State::keyboard : State::controller;
        if (state_ == State::neutral && nowMs - since_ >= 250) {
            state_ = input;
            since_ = nowMs;
        }
        if (state_ != input) {
            state_ = State::blocked;
            return false;
        }

        const auto elapsed = nowMs - since_;
        if (elapsed < 850) {
            progress_ = static_cast<unsigned>(elapsed * 100 / 850);
            return false;
        }
        state_ = State::blocked;
        progress_ = 100; // One success frame, even if the button stays down.
        return true;
    }
};

} // namespace mirror
