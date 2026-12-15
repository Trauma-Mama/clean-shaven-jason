#define MIRROR_TEST
#include "mirror.cpp"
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
        auto vec=[&](vise::Vec3 v){
            c.return_count=2;
            r=std::bit_cast<U32>(v.x) | (U64(std::bit_cast<U32>(v.y))<<32);
            c.returns[1]=std::bit_cast<U32>(v.z);
        };
        switch (id) {
        case N::CAMERA::GET_FINAL_RENDERED_CAM_ROT:vec(pose.rot); break;
        case N::CAMERA::GET_FINAL_RENDERED_CAM_COORD:vec(pose.camera);break;
        case N::CAMERA::GET_FINAL_RENDERED_CAM_FOV:r=std::bit_cast<U32>(pose.fov);break;
        case N::CAMERA::IS_GAMEPLAY_CAM_RENDERING:r=pose.gameplay;break;
        case N::TASK::_GET_SCENARIO_TYPE_OF_POINT_PED_IS_USING:r=pose.scenario;break;
        case N::ENTITY::GET_ENTITY_COORDS:vec(pose.player);break;
        case N::PAD::IS_CONTROL_PRESSED:
            r=(alt && c.args[1]==0xFBD7B3E6u) || (accept && c.args[1]==0x43DBF61Fu) ||
              (back && c.args[1]==0x308588E6u) || (up && c.args[1]==0x911CB09Eu); break;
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
    bool alt{},accept{},back{},up{};
    Pose pose=calibration();
    void run(int ms,bool painted=true){
        current=this;
        for(int i=0;i<ms;i+=20){
            simulatedClock+=20;
            frame(nullptr,.02);
            if(painted && state.load()!=Hidden)drawnAt.store(simulatedClock);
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


struct Progress {
    std::uint64_t gen=1;
    std::string value{};
    bool unreadable=false, failWrite=false, error=false;
    int sets=0;
    void install(){
        vise_gameui_api_v1 api{};
        api.ctx=this;
        api.save_data_get=[](void* ctx,const char* name,std::uint64_t* gen,char* buf,U32 cap,U32* size,std::int32_t* present){
            auto& s=*static_cast<Progress*>(ctx);
            CHECK(std::string_view(name)=="TraumaMama.CleanShavenJason");
            if(s.error)return VISE_ERR_UNAVAILABLE;
            *gen=s.gen;
            *present=s.unreadable?-1:!s.value.empty();
            *size=static_cast<U32>(s.value.size());
            CHECK(*size<=cap);
            std::memcpy(buf,s.value.data(),*size);
            return VISE_OK;
        };
        api.save_data_set=[](void* ctx,const char* name,std::uint64_t gen,const char* data,U32 n){
            auto& s=*static_cast<Progress*>(ctx);
            CHECK(std::string_view(name)=="TraumaMama.CleanShavenJason");
            if(s.failWrite || gen!=s.gen)return VISE_ERR_NOT_FOUND;
            ++s.sets;
            s.value.assign(data,n);
            return VISE_OK;
        };
        storyStore.connect(api);
    }
    void load(std::string payload){++gen;value=std::move(payload);}
};
int main(){
    Progress save;
    save.install();
    Simulation s;
    host.emplace(&s.api);
    s.items[hair]=buzz;
    s.items[beard]=0x1F9F4954;
    auto first=s.pose;
    CHECK(matches(s.pose,first));
    auto checkBlocked=[&]{
        s.alt=true;s.run(2200);
        CHECK(state.load()==Hidden && s.writes==0);
        s.alt=false;
    };
    s.pose.player.x+=1;checkBlocked();s.pose=first;
    s.pose.camera.x-=.2f;checkBlocked();s.pose=first;
    s.pose.rot.z+=.5f;checkBlocked();s.pose=first;
    s.pose.fov=32.78f;checkBlocked();s.pose=first;
    s.pose.fov=std::numeric_limits<float>::quiet_NaN();checkBlocked();s.pose=first;
    s.pose.scenario=0x978F91CC;checkBlocked();s.pose=first;
    s.pose.gameplay=true;checkBlocked();s.pose=first;
    s.active=lucia;checkBlocked();s.active=jason;
    s.who=lucia;checkBlocked();s.who=jason;
    s.model=1;checkBlocked();s.model=jasonModel;
    s.scene=true;checkBlocked();s.scene=false;
    s.swapping=true;checkBlocked();s.swapping=false;
    s.visible=false;checkBlocked();s.visible=true;
    s.unavailable=N::CAMERA::GET_FINAL_RENDERED_CAM_COORD;checkBlocked();s.unavailable=0;
    foreground=false;s.alt=true;s.run(1600);
    CHECK(state.load()==Inactive && s.writes==0);
    s.alt=false;foreground=true;s.run(400,false);
    s.run(2000,false);s.alt=true;s.run(1500,false);
    CHECK(s.writes==0);
    s.run(2000);CHECK(s.writes==0);
    s.alt=false;s.run(2000);
    CHECK(state.load()==Choice);
    for(auto button:{&s.up,&s.back,&s.accept}){
        s.alt=true;s.run(650);*button=true;s.run(80);*button=false;
        s.run(1200);CHECK(s.writes==0);s.alt=false;s.run(800);
    }
    s.alt=true;s.run(700);foreground=false;s.run(100);foreground=true;s.run(1800);
    CHECK(s.writes==0);
    s.alt=false;s.run(500);
    s.alt=true;s.run(700);s.pose.gameplay=true;s.run(300);s.pose=first;s.run(1500);
    CHECK(s.writes==0);
    s.alt=false;s.run(500);
    s.alt=true;s.run(5000);CHECK(s.writes==1 && !verifying && !stopped && state.load()==Clean);
    CHECK(s.items[hair]==buzz && !s.items.contains(beard));
    s.alt=false;s.run(500);
    CHECK(save.sets==1 && save.value=="CSJ1:1");
    s.pose.gameplay=true;s.run(500);CHECK(state.load()==Hidden);
    s.pose=first;s.run(1000);CHECK(state.load()==Separate);
    s.accept=true;s.run(120);s.accept=false;
    s.items[beard]=chevron;s.run(6000);CHECK(s.writes==1 && state.load()==Choice);
    CHECK(save.value=="CSJ1:0" && save.sets==2);
    key(nullptr,'Z',1,VISE_KEY_MOD_CTRL);s.run(1000);CHECK(s.writes==1);
    key(nullptr,'Z',0,0);s.run(400);key(nullptr,'Z',1,0);s.run(2200);key(nullptr,'Z',0,0);
    CHECK(s.writes==2 && s.items[hair]==buzz && !s.items.contains(beard));
    CHECK(!verifying && !stopped);
    s.accept=true;s.items[beard]=chevron;s.run(1000);s.accept=false;s.stubborn=true;s.run(2900);
    s.alt=true;s.run(5000);CHECK(s.writes==3 && stopped && state.load()==Unverified);
    s.alt=false;s.run(1000);s.alt=true;s.run(2200);CHECK(s.writes==3);
    CHECK(save.value=="CSJ1:0");
    // Fresh load of a tagged shave. Restore only once, after stable gameplay.
    constexpr U32 shadow=0x1F9F4954;
    s.alt=false;s.stubborn=false;s.pose.gameplay=true;
    s.items[beard]=shadow;
    save.load("CSJ1:1");s.active=lucia;s.run(3000);CHECK(s.writes==3);
    s.active=jason;s.scene=true;s.run(2600);CHECK(s.writes==3);
    s.scene=false;s.run(1000);CHECK(s.writes==3);
    s.run(5000);CHECK(s.writes==4 && s.items.at(hair)==buzz && !s.items.contains(beard));
    CHECK(save.value=="CSJ1:1" && !verifying && !stopped);
    auto savedClean=save.value;
    // A navigation input and a short-lived preview cannot disable the choice.
    s.pose=first;s.run(400);s.up=true;s.run(300);s.up=false;
    s.items[beard]=chevron;s.run(350);s.items.erase(beard);s.run(500);
    CHECK(save.value=="CSJ1:1" && s.writes==4);
    // Applying the SAME game-loaded beard in the mirror clears the choice.
    s.accept=true;s.run(80);s.accept=false;s.items[beard]=shadow;s.run(500);
    CHECK(save.value=="CSJ1:0" && s.writes==4);
    auto savedStyle=save.value;
    s.pose.gameplay=true;s.run(6000);CHECK(s.items.at(beard)==shadow && s.writes==4);
    save.load(savedStyle);s.run(4000);CHECK(s.writes==4);
    save.load("");s.run(4000);CHECK(s.writes==4);
    save.load("CSJ1:1garbage");s.run(4000);CHECK(s.writes==4);
    save.load(savedClean);save.unreadable=true;s.run(4000);CHECK(s.writes==4);
    save.load(savedClean);save.unreadable=false;s.run(800);
    save.load("");s.run(4000);CHECK(s.writes==4);
    save.load(savedClean);s.run(3000);CHECK(s.writes==5 && !s.items.contains(beard));
    // A real change kept on exit still works if a short controller press was missed.
    s.pose=first;s.run(700);s.items[beard]=chevron;
    s.run(350);s.pose.gameplay=true;s.run(3000);CHECK(save.value=="CSJ1:0" && s.writes==5);
    // No stale setting is carried across an in-flight verification.
    s.pose=first;s.run(2200);s.alt=true;s.run(900);CHECK(s.writes==6 && verifying);
    save.load("");s.alt=false;s.items[beard]=chevron;s.run(2500);
    CHECK(save.value.empty() && !stopped && !verifying && s.items.at(beard)==chevron);
    save.failWrite=true;s.alt=true;s.run(2500);s.alt=false;
    CHECK(holdOff && save.value.empty() && state.load()==NoSave);
    save.failWrite=false;s.items[beard]=chevron;save.load("CSJ2:1");s.run(2900);
    CHECK(s.writes==7 && state.load()==NoSave && save.value=="CSJ2:1");
    save.load("");save.error=true;s.run(1000);CHECK(state.load()==NoSave);
    save.error=false;save.load(savedClean);s.pose.gameplay=true;
    s.items.erase(beard);s.run(900);s.items[beard]=shadow;
    s.run(2500);CHECK(s.writes==8 && !s.items.contains(beard));
    // A duplicate read can leave the generation unchanged in VISE.
    s.run(4500);s.items[beard]=shadow;s.run(3000);
    CHECK(s.writes==9 && !s.items.contains(beard));
    s.items[beard]=chevron;s.run(6000);CHECK(s.writes==9);
    std::cout << "Mirror persistence simulation passed\n";
}
