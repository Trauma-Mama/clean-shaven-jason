#include "hold.hpp"
#include <initializer_list>

namespace {
using mirror::Hold;
using Time = std::uint64_t;

constexpr bool neutral(Hold& h, Time start) {
    return !h.tick(start, true, false, false, false)
        && !h.tick(start + 150, true, false, false, false)
        && !h.tick(start + 249, true, false, false, false)
        && h.progress() == 0;
}

constexpr bool blocked(Hold& h, Time start, bool keyboard) {
    for (Time i = 0; i <= 1200; i += 100) {
        if (h.tick(start + i, true, keyboard, !keyboard, false) || h.progress()) return false;
    }
    return true;
}

constexpr bool success(Hold& h, Time start, bool keyboard) {
    if (!neutral(h, start)) return false;
    start += 250;
    for (Time i = 0; i < 850; i += 25) {
        if (h.tick(start + i, true, keyboard, !keyboard, false)) return false;
        if (h.progress() != i * 100 / 850) return false;
    }
    if (h.tick(start + 849, true, keyboard, !keyboard, false) || h.progress() != 99) return false;
    if (!h.tick(start + 850, true, keyboard, !keyboard, false) || h.progress() != 100) return false;
    return blocked(h, start + 850, keyboard); // same timestamp, then held past a second threshold
}

constexpr bool entry(bool key) {
    Hold h;
    if (!blocked(h, 0, key)) return false;
    if (!neutral(h, 1300) || !blocked(h, 1549, key)) return false; // 249 ms is too early
    if (!success(h, 2800, key)) return false;
    if (!neutral(h, 5200) || !blocked(h, 5449, !key)) return false;
    return success(h, 6800, !key);
}

enum class Stop { cancel, leave, mixed, switch_input, gap, reverse };
constexpr bool interrupted(bool key, Stop fault) {
    Hold h;
    if (!neutral(h, 0)) return false;
    for (Time t = 250; t <= 1050; t += 200) {
        if (h.tick(t, true, key, !key, false)) return false;
    }
    if (h.progress() != 94) return false;
    const Time t = fault == Stop::gap ? 1251 : fault == Stop::reverse ? 900 : 1100;
    bool useKey = fault == Stop::switch_input ? !key : key;
    if (h.tick(t, fault != Stop::leave, useKey || fault == Stop::mixed,
               !useKey || fault == Stop::mixed, fault == Stop::cancel)) return false;
    if (h.progress() || !blocked(h, t + 1, key)) return false;
    if (!neutral(h, t + 1300) || !blocked(h, t + 1549, key)) return false;
    return success(h, t + 2800, key);
}

constexpr bool release() {
    Hold h;
    if (!neutral(h, 0)) return false;
    for (Time t = 250; t <= 1050; t += 200) {
        if (h.tick(t, true, true, false, false)) return false;
    }
    if (!neutral(h, 1100) || !blocked(h, 1349, true)) return false;
    if (!neutral(h, 2650) || !blocked(h, 3100, false)) return false; // gap in neutral
    if (!neutral(h, 4400) || !blocked(h, 4300, true)) return false; // rollback in neutral
    return success(h, 5600, false);
}

constexpr bool suite() {
    if (!entry(true) || !entry(false) || !release()) return false;
    for (Stop fault : {Stop::cancel, Stop::leave, Stop::mixed, Stop::switch_input, Stop::gap, Stop::reverse}) {
        if (!interrupted(false, fault) || !interrupted(true, fault)) return false;
    }
    return true;
}
} // namespace

static_assert(suite(), "A mirror activation guard case failed");
int main() { return suite() ? 0 : 1; }
