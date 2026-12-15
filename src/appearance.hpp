#pragma once
#include "face.hpp"
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <optional>

namespace csj {
namespace N = vise::natives;
using Inv = vise::game::NativeInvoker;
inline constexpr U32 jason = 0x072B3FF4u;
inline constexpr U32 lucia = 0xD058819Fu;
// VISE v0.6.0, plugins/vise-menu/src/scarlett_runtime.cpp (model, NOT PersChar).
inline constexpr U64 jasonModel = 0xB7431D4F0C0A634FULL;
inline constexpr U64 storyJason = 0xFBF1DAE41545B75DULL;
inline constexpr U32 crewCut = 0xCC9F8AB2u;

inline constexpr bool allowedIdentity(U64 model, U32 active, U32 who, bool partner) {
    return (model == jasonModel || model == storyJason) &&
           (partner ? active == lucia && who == jason : active == jason && (who == jason || who == 0));
}
} // namespace csj
