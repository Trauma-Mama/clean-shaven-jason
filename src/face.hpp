#pragma once

#include <vise_game.hpp>
#include <array>
#include <cstdint>
#include <string_view>

namespace csj {
using U32 = std::uint32_t;
using U64 = std::uint64_t;
using Handle = vise::NativeHandle;

// SHA-256 of vodka.exe, not its installer or ZIP. Match the two distributions
// independently because they share a version number but differ on disk.
constexpr bool supportedRunnerHash(std::string_view digest) noexcept {
    constexpr auto americas = "4F83A0EDE5CAF7FC022D705E5DD2AB1C8E8C3CE5850FE471EC20A373B245A629";
    constexpr auto official = "515E2AF1BBC04FD883DA3E09D1CADDBEEA08D98D00512F2847443D778A55262D";
    return digest == americas || digest == official;
}

constexpr bool supportedGame(const vise_target_image_info_v1& game) noexcept {
    return game.base_address != 0 && game.image_size == 184995840 && game.coff_timestamp == 0x6AF783D4 &&
           vise::view(game.build) == "1.0.2.1";
}

// The game assigns these categories to beard, altbeard and proxybeard.
// Dye, stubble, eyebrows and all unrelated slots stay outside the selection.
inline constexpr std::array<U32, 3> categories{0x44D2709Fu, 0xB84DB493u, 0x85DC8364u};
constexpr bool isBeard(U32 slot) noexcept {
    for (auto allowed : categories)
        if (slot == allowed) return true;
    return false;
}

struct Face {
    U32 count = 0, firstItem = 0, stubble = 0, others = 0, fingerprint = 0;

    void observe(U32 item, U32 slot) noexcept {
        if (isBeard(slot)) {
            if (!count) firstItem = item;
            ++count;
            return;
        }
        if (slot == 0x129C4311u) stubble = item;
        ++others;
        // Order-independent diagnostic for unexpected changes during refresh.
        fingerprint += item * 0x8650E195u + slot;
    }
};

enum class Result { ready, waiting, incompatible, fault };
Result render(vise::Host host, Handle ped, Face& snapshot, bool shave) noexcept;
} // namespace csj
