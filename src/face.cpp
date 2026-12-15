// VISE 0.6.0 scarlett_runtime.cpp, remove_ped_metaped_categories (MIT, see THIRD-PARTY-NOTICES.txt).
// Live component layout described in ACDevkit/Kerosene src/metaped.cpp for Series X 1.0.2.1.
// Use the host-provided image on the script tick only. No hooks, patching or stored entity pointers.
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <cstring>
#include "face.hpp"
namespace csj {
namespace {
using Ptr = std::uintptr_t;
using Id = std::uint32_t;
struct Selection {
    const Id* ids;
    Id size;
    Id reserved;
};
static_assert(sizeof(Selection) == 16);
using Resolve = Ptr (*)(const vise::NativeHandle*);
using Look = Ptr (*)(Id);
using Strip = void (*)(Ptr, const Selection*, void*, std::uint8_t);
constexpr Ptr getPed = 0x0526E340, getLook = 0x00FE83B0, removeCategories = 0x027AB720;
template <typename T> T field(Ptr p) noexcept {
    T value{};
    std::memcpy(&value, reinterpret_cast<const void*>(p), sizeof(T));
    return value;
}
bool compatible(Ptr base) noexcept {
    constexpr unsigned char ped[]{0x56, 0x48, 0x83, 0xEC, 0x20, 0xE8};
    constexpr unsigned char meta[]{0x89, 0xC8, 0x25, 0x00, 0x00, 0x3E,
                                   0x00, 0x3D, 0x00, 0x00, 0x06, 0x00};
    constexpr unsigned char strip[]{0x41, 0x56, 0x56, 0x57, 0x55, 0x53, 0x48, 0x83,
                                    0xEC, 0x30, 0x48, 0x85, 0xC9, 0x74, 0x48, 0x83};
    return !std::memcmp(reinterpret_cast<const void*>(base + getPed), ped, sizeof ped) &&
           !std::memcmp(reinterpret_cast<const void*>(base + getLook), meta, sizeof meta) &&
           !std::memcmp(reinterpret_cast<const void*>(base + removeCategories), strip, sizeof strip);
}
Result check(Ptr base, vise::NativeHandle h, Face& f, bool shave) noexcept {
    alignas(16) vise::NativeHandle current = h;
    __try {
        if (!compatible(base)) return Result::incompatible;
        const Ptr ped = reinterpret_cast<Resolve>(base + getPed)(&current);
        if (ped < 0x10000) return Result::waiting;
        const Id ecs = field<Id>(ped + 0x9c);
        if (!ecs || ecs == 0xffffffffu) return Result::waiting;
        const Ptr model = reinterpret_cast<Look>(base + getLook)(ecs);
        if (model < 0x10000) return Result::waiting;
        // Each block stores three 40-byte records. Read only the item and
        // category in each definition. Skip an incomplete or changing model.
        const Id num = field<Id>(model + 0x160);
        if (!num || num > 512) return Result::waiting;
        for (Id i = 0; i < num; ++i) {
            const Ptr group = field<Ptr>(model + 0x168 + (i / 3) * sizeof(Ptr));
            if (group < 0x10000) return Result::waiting;
            const Ptr def = field<Ptr>(group + (i % 3) * 0x28);
            if (def < 0x10000) return Result::waiting;
            f.observe(field<Id>(def + 0x50), field<Id>(def + 0x54));
        }
        if (shave && f.count) {
            const Selection list{categories.data(), static_cast<Id>(categories.size()), 0};
            reinterpret_cast<Strip>(base + removeCategories)(ped, &list, nullptr, 0x1D);
        }
        return Result::ready;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return Result::fault;
    }
}
} // namespace
Result render(vise::Host host, Handle h, Face& f, bool shave) noexcept {
    vise_target_image_info_v1 game{};
    game.size = sizeof game;
    if (host.target_image(&game) != VISE_OK || !game.base_address) return Result::waiting;
    if (!supportedGame(game)) return Result::incompatible;
    return check(game.base_address, h, f, shave);
}
} // namespace csj
