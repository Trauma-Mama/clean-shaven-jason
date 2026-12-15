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

enum class Mode { disabled, observe, shave };
struct Settings {
    Mode mode = Mode::disabled;
    unsigned interval = 300;
    bool verbose = false;
};
inline constexpr bool allowedIdentity(U64 model, U32 active, U32 who, bool partner) {
    return (model == jasonModel || model == storyJason) &&
           (partner ? active == lucia && who == jason : active == jason && (who == jason || who == 0));
}
// Observe only the active player or a positively identified Jason partner.
// The game may record his change of appearance as an unequipped style.
class Groom {
    vise::Host host;
    Inv inv;
    Settings cfg{};
    Handle stable{};
    U64 stableSince = 0, next = 0, nextDiagnostic = 0, lastAttempt = 0;
    U64 cleanSince = 0;
    unsigned attempts = 0;

    bool pending = false, configured = false;
    Face before{};
    bool crewBefore = false, stopped = false, first = true;
    struct Subject {
        Handle handle;
        bool partner;
    };
    template <class... A> void trace(const char* format, A... args) const noexcept {
        char msg[320]{};
        std::snprintf(msg, sizeof(msg), format, args...);
        host.log(VISE_LOG_INFO, msg);
    }
    void reset() noexcept {
        cleanSince = 0;
        stable = {};
        pending = false;
        first = true;
    }
    void stop(const char* reason) noexcept {
        stopped = true;
        host.log(VISE_LOG_WARN, reason);
    }
    std::optional<Subject> target(U64 now) noexcept {
        if (!inv.ready()) return {};
        const auto swap = inv.try_call<bool>(N::PLAYER::_GET_PLAYER_CHARACTER_SWAP_ACTIVE);
        const auto scene = inv.try_call<bool>(N::ANIMSCENE::_IS_CUTSCENE_PLAYING);
        const auto switching = inv.try_call<bool>(N::STREAMING::IS_PLAYER_SWITCH_IN_PROGRESS);
        const auto visible = inv.try_call<bool>(N::CAMERA::IS_SCREEN_FADED_IN);
        if (swap.value_or(true) || scene.value_or(true) || switching.value_or(true) ||
            !visible.value_or(false)) {
            if (cfg.verbose && now >= nextDiagnostic) {
                trace("CSJ waiting: swap=%d scene=%d switching=%d visible=%d", swap ? int(*swap) : -1,
                      scene ? int(*scene) : -1, switching ? int(*switching) : -1,
                      visible ? int(*visible) : -1);
                nextDiagnostic = now + 15000;
            }
            return {};
        }
        const auto active = vise::game::Protagonist(inv).get_character_hash();
        vise::game::PersChar pc(inv);
        bool partner = active == lucia;
        if (!partner && active != jason) {
            if (cfg.verbose && now >= nextDiagnostic) {
                trace("CSJ waiting: no story character (%08X)", active);
                nextDiagnostic = now + 15000;
            }
            return {};
        }
        Handle h = partner ? pc.ped_handle(pc.query_from_hash(jason))
                           : vise::game::Player::local(inv).ped_handle();
        vise::game::Ped ped(inv, h);
        if (!h.valid() || !ped.exists()) return {};
        const U64 model = ped.model_hash();
        // The active player can have no PersChar during free roam. The model
        // and local player identity are both required in this fallback.
        // Distinguish a successful empty result from a failed native call.
        const auto character = inv.try_call<Handle>(N::PERSCHAR::_GET_PERSCHAR_INDEX_FROM_PED_INDEX, h);
        if (!character) return {};
        U32 who = 0;
        if (character->valid()) {
            const auto identity = inv.try_call<U32>(N::PERSCHAR::_GET_PERSCHAR_INFO_HASH, *character);
            if (!identity) return {};
            who = *identity;
        }
        if (!allowedIdentity(model, active, who, partner)) {
            if (cfg.verbose && now >= nextDiagnostic) {
                trace("CSJ rejected: model=%016llX active=%08X identity=%08X", model, active, who);
                nextDiagnostic = now + 15000;
            }
            return {};
        }
        return Subject{h, partner};
    }
    std::optional<bool> wearing(Handle h, U32 hash) const noexcept {
        return inv.try_call<bool>(N::PED::IS_META_PED_USING_COMPONENT, h, hash);
    }

public:
    explicit Groom(vise::Host h) noexcept : host(h), inv(h) {}
    void configure(Settings s) noexcept {
        if (!configured || s.mode != cfg.mode) {
            configured = true;
            reset();
            trace("CSJ mode: %s", s.mode == Mode::shave     ? "clean shave"
                                  : s.mode == Mode::observe ? "preview only"
                                                            : "disabled");
        }
        cfg = s;
        cfg.interval = std::clamp(cfg.interval, 200u, 2000u);
    }
    void tick(U64 now) noexcept {
        if (now < next || cfg.mode == Mode::disabled || stopped) return;
        next = now + cfg.interval;
        auto subject = target(now);
        if (!subject) {
            reset();
            return;
        }
        Handle h = subject->handle;
        if (stable != h) {
            reset();
            stable = h;
            stableSince = now;
            return;
        }
        if (now - stableSince < 600) return;
        const auto crew = wearing(h, crewCut);
        if (!crew) return;
        Face face{};
        const auto result = render(host, h, face, false);
        if (result == Result::waiting) return;
        if (result != Result::ready) {
            stop(result == Result::fault ? "CSJ stopped: model access failed."
                                         : "CSJ stopped: visual model version mismatch.");
            return;
        }
        if (first || pending) {
            if (cfg.verbose || pending)
                trace("CSJ %s (%s) beard pieces=%u first=%08X stubble=%08X other pieces=%u "
                      "fingerprint=%08X Crew Cut=%d",
                      first ? "observed" : "readback", subject->partner ? "partner" : "player",
                      face.count, face.firstItem, face.stubble, face.others, face.fingerprint,
                      int(*crew));
            first = false;
        }
        if (pending) {
            if (crewBefore && !*crew) {
                stop("CSJ stopped: haircut changed during verification.");
                return;
            }
            if (before.others != face.others || before.fingerprint != face.fingerprint) {
                stop("CSJ stopped: other pieces changed during refresh.");
                return;
            }
            pending = false;
        }
        if (cfg.mode != Mode::shave) return;
        if (!face.count) {
            if (!cleanSince) cleanSince = now;
            if (now - cleanSince >= 2500) attempts = 0;
            return;
        }
        cleanSince = 0;
        if (now - lastAttempt > 30000) attempts = 0;
        if (attempts >= 3) {
            stop("CSJ stopped after repeated appearance changes. Restart the game to retry.");
            return;
        }
        if (attempts && now - lastAttempt < 3000) return;
        crewBefore = *crew;
        Face confirmed{};
        auto change = render(host, h, confirmed, true);
        if (change == Result::waiting) return;
        if (change != Result::ready) {
            stop("CSJ stopped: live beard removal failed.");
            return;
        }
        if (!confirmed.count) return;
        before = confirmed;
        ++attempts;
        lastAttempt = now;
        pending = true;
        trace("CSJ requested removal of %u beard pieces (%08X).", confirmed.count, confirmed.firstItem);
    }
};
} // namespace csj
