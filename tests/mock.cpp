#include "appearance.hpp"
#include <cstdlib>
#include <iostream>
#include <map>
#include <vector>
#define CHECK(x)                                                                                         \
    do {                                                                                                 \
        if (!(x)) {                                                                                      \
            std::cerr << "FAILED line " << __LINE__ << ": " #x "\n";                                     \
            std::exit(1);                                                                                \
        }                                                                                                \
    } while (0)
using namespace csj;
constexpr U32 chevron = 0xCA49803Au, beard = 0x44D2709Fu, hair = 0x864B03AEu;
constexpr Settings shaveOn{Mode::shave, 300, false};
struct Simulation {
    vise_host_api_v1 api{};
    U32 active = jason, who = jason;
    U64 model = storyJason;
    bool visible = true, scene = false, swapping = false, fail = false, stubborn = false, offline = false;
    std::map<U32, U32> items{{beard, chevron},
                             {hair, crewCut},
                             {0x435C1AA9u, 0x922B201Du},
                             {0x7C50AD43u, 0x025F155Au},
                             {0x1D4C528Au, 0x1915B216u}};
    U32 localID = 99, partnerID = 121;
    bool missing = false;
    U64 unavailable = 0;
    std::vector<U32> changes;
    unsigned reads = 0, writes = 0;
    U64 now = 0;
    Simulation() {
        api.size = sizeof(api);
        api.abi_major = VISE_ABI_MAJOR;
        api.abi_minor = VISE_ABI_MINOR;
        api.ctx = this;
        api.query_capability = [](void* u, vise_str_view_t key, int32_t* out) {
            *out = !static_cast<Simulation*>(u)->offline && vise::view(key) == "natives";
            return VISE_OK;
        };
        api.invoke_native = [](void* u, uint64_t id, vise_native_ctx_v1* ctx) {
            return static_cast<Simulation*>(u)->call(id, *ctx);
        };
    }
    vise_status_t call(U64 id, vise_native_ctx_v1& c) {
        if (id == unavailable) return VISE_ERR_UNAVAILABLE;
        U64& r = c.returns[0];
        c.return_count = 1;
        switch (id) {
        case N::PLAYER::_GET_PLAYER_CHARACTER_HASH:
            r = active;
            break;
        case N::ANIMSCENE::_IS_CUTSCENE_PLAYING:
            r = scene;
            break;
        case N::PLAYER::_GET_PLAYER_CHARACTER_SWAP_ACTIVE:
        case N::STREAMING::IS_PLAYER_SWITCH_IN_PROGRESS:
            r = swapping;
            break;
        case N::CAMERA::IS_SCREEN_FADED_IN:
            r = visible;
            break;
        case N::PLAYER::GET_PLAYER_PED:
        case N::PLAYER::PLAYER_PED_ID:
            c.return_count = 2;
            r = localID;
            c.returns[1] = 19;
            break;
        case N::PERSCHAR::_GET_PERSCHAR_PED_INDEX:
            c.return_count = 2;
            r = partnerID;
            c.returns[1] = 19;
            break;
        case N::PERSCHAR::_QUERY_PERSCHAR_INDEX_FROM_HASH:
        case N::PERSCHAR::_GET_PERSCHAR_INDEX_FROM_PED_INDEX:
            c.return_count = 2;
            r = 99;
            c.returns[1] = 19;
            break;
        case N::ENTITY::DOES_ENTITY_EXIST:
            r = !missing;
            break;
        case N::ENTITY::GET_ENTITY_MODEL:
            r = model;
            break;
        case N::PERSCHAR::_GET_PERSCHAR_INFO_HASH:
            r = who;
            break;
        case N::PED::IS_META_PED_USING_COMPONENT:
            CHECK(c.arg_count == 3 && c.args[0] == (active == lucia ? partnerID : localID) &&
                  c.args[1] == 19);
            if (fail) return VISE_ERR_UNAVAILABLE;
            r = items.contains(hair) && items.at(hair) == U32(c.args[2]);
            break;
        default:
            std::cerr << "Unexpected native " << std::hex << id;
            std::exit(2);
        }
        return VISE_OK;
    }
    static inline Simulation* current = nullptr;
    Result status = Result::ready;
    void run(Groom& g, int n = 1600) {
        current = this;
        while (n-- > 0) {
            g.tick(now);
            now += 16;
        }
    }
};
// Simulate the live model. The test never opens the player, save or game files.
Result csj::render(vise::Host, Handle h, Face& f, bool shave) noexcept {
    auto& s = *Simulation::current;
    CHECK(h.valid() && h.lo == (s.active == lucia ? s.partnerID : s.localID));
    if (shave)
        ++s.writes;
    else
        ++s.reads;
    if (s.status != Result::ready) return s.status;
    for (const auto& [slot, id] : s.items)
        f.observe(id, slot);
    if (shave) {
        CHECK(f.count > 0);
        for (auto slot : categories) {
            if (!s.items.contains(slot)) continue;
            s.changes.push_back(s.items.at(slot));
            if (!s.stubborn) s.items.erase(slot);
        }
    }
    return Result::ready;
}

void compatibility() {
    CHECK(supportedRunnerHash("4F83A0EDE5CAF7FC022D705E5DD2AB1C8E8C3CE5850FE471EC20A373B245A629"));
    CHECK(supportedRunnerHash("515E2AF1BBC04FD883DA3E09D1CADDBEEA08D98D00512F2847443D778A55262D"));
    CHECK(!supportedRunnerHash("515E2AF1BBC04FD883DA3E09D1CADDBEEA08D98D00512F2847443D778A55262E"));
    CHECK(!supportedRunnerHash(""));
    vise_target_image_info_v1 image{};
    image.base_address = 0x140000000;
    image.image_size = 184995840;
    image.coff_timestamp = 0x6AF783D4;
    image.build = vise::view("1.0.2.1");
    CHECK(supportedGame(image));
    auto bad = image;
    bad.base_address = 0;
    CHECK(!supportedGame(bad));
    bad = image;
    bad.image_size++;
    CHECK(!supportedGame(bad));
    bad = image;
    bad.coff_timestamp++;
    CHECK(!supportedGame(bad));
    bad = image;
    bad.build = vise::view("1.0.2.2");
    CHECK(!supportedGame(bad));
}

void guards() {
    for (auto failure : {Result::waiting, Result::fault, Result::incompatible}) {
        Simulation s;
        s.status = failure;
        Groom g{vise::Host(&s.api)};
        g.configure(shaveOn);
        s.run(g);
        CHECK(!s.writes);
        s.status = Result::ready;
        s.run(g);
        CHECK(s.writes == (failure == Result::waiting ? 1u : 0u));
    }
    for (auto native : {N::PERSCHAR::_GET_PERSCHAR_INDEX_FROM_PED_INDEX,
                        N::PERSCHAR::_GET_PERSCHAR_INFO_HASH}) {
        for (auto actor : {jason, lucia}) {
            Simulation s;
            s.active = actor;
            s.unavailable = native;
            Groom g{vise::Host(&s.api)};
            g.configure(shaveOn);
            s.run(g);
            CHECK(!s.writes && !s.reads);
            s.unavailable = 0;
            s.run(g);
            CHECK(s.writes == 1);
        }
    }
    for (U32 test = 0; test < 13; ++test) {
        Simulation s;
        Groom g{vise::Host(&s.api)};
        auto c = shaveOn;
        switch (test) {
        case 0:
            s.who = lucia;
            break;
        case 1:
            s.active = lucia;
            s.who = 0;
            break;
        case 2:
            s.model = 0x6B13B6B43F959856ULL;
            break;
        case 3:
            s.swapping = true;
            break;
        case 4:
            s.scene = true;
            break;
        case 5:
            s.fail = true;
            break;
        case 6:
            s.offline = true;
            break;
        case 7:
            s.active = 0;
            break;
        case 8:
            c.mode = Mode::disabled;
            break;
        case 9:
            c.mode = Mode::observe;
            break;
        case 10:
            s.visible = false;
            break;
        case 11:
            s.items.erase(beard);
            break;
        case 12:
            s.missing = true;
            break;
        }
        g.configure(c);
        s.run(g);
        CHECK(!s.writes);
    }
}

void appearance() {
    Simulation s;
    Groom g{vise::Host(&s.api)};
    s.items[hair] = 0x12456789u;        // different haircut
    s.items[0x129C4311u] = 0x5BB615ACu; // separate stubble slot
    s.items.erase(beard);
    const auto unchanged = s.items;
    s.items[beard] = chevron;
    s.items[0xB84DB493u] = 20;
    s.items[0x85DC8364u] = 30;
    g.configure({Mode::observe, 300, true});
    s.run(g);
    CHECK(s.reads > 0 && !s.writes && s.items.size() == unchanged.size() + 3);
    g.configure(shaveOn);
    s.run(g);
    CHECK(s.writes == 1 && s.changes.size() == 3 && s.items == unchanged);

    s.active = lucia;
    s.scene = true;
    s.items[beard] = chevron;
    s.run(g);
    CHECK(s.writes == 1);
    s.scene = false;
    s.run(g);
    CHECK(s.writes == 2 && s.items == unchanged);
    s.active = jason;
    s.model = jasonModel;
    s.who = 0;
    for (auto slot : categories) {
        s.items[slot] = 0xA0A0A0A0u;
        s.run(g, 350);
        CHECK(s.items == unchanged);
    }
}

void timing() {
    Simulation s;
    Groom g{vise::Host(&s.api)};
    g.configure(shaveOn);
    s.run(g, 25);
    s.localID = 100;
    s.run(g, 25);
    CHECK(!s.writes);
    s.run(g, 1600);
    CHECK(s.writes == 1 && s.reads < 100);

    Simulation t;
    t.stubborn = true;
    Groom throttle{vise::Host(&t.api)};
    throttle.configure(shaveOn);
    t.run(throttle, 6500);
    CHECK(t.writes == 3);
    for (bool haircut : {true, false}) {
        Simulation a;
        Groom drift{vise::Host(&a.api)};
        drift.configure(shaveOn);
        a.run(drift, 40);
        CHECK(a.writes == 1);
        if (haircut)
            a.items.erase(hair);
        else
            a.items[0x1D4C528Au] = 7;
        a.items[beard] = chevron;
        a.run(drift);
        CHECK(a.writes == 1);
    }
}

int main() {
    compatibility();
    guards();
    appearance();
    timing();
    std::cout
        << "OK. Runner and game checks, identity, categories, appearance, timing and retry limits.\n";
}
