// Story mode only. No game input injection, menu replacement or inventory edits.
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <bcrypt.h>
#include <atomic>
#include <cmath>
#include <cstring>
#include "appearance.hpp"
#include "runner.hpp"
#include "hold.hpp"
#include "pose.hpp"
#include "save_choice.hpp"

namespace {
using namespace csj;
using namespace vise::game;
std::optional<vise::Host> host;
vise_handle_t tickId{}, hudId{}, keyId{};
constexpr U32 buzz = 0x1DB87671u;
std::atomic_bool keyboard{};
std::atomic_uint progress{}, state{};
std::atomic<U64> publishedAt{}, drawnAt{};
enum View : unsigned { Hidden, Choice, Waiting, Clean, Unverified, Separate, Inactive, NoSave };
mirror::Hold hold;
Handle subject{};
Face prior{};
bool previousBuzz{}, previousCrew{}, verifying{}, stopped{};
U64 appliedAt{};
bool refreshNeeded{};
#ifdef MIRROR_TEST
U64 simulatedClock{};
bool foreground=true;
bool focused(){return foreground;}
U64 timeMs(){return simulatedClock;}
#else
U64 timeMs(){return GetTickCount64();}
bool focused() {
    DWORD pid = 0;
    GetWindowThreadProcessId(GetForegroundWindow(), &pid);
    return pid != 0 && pid == GetCurrentProcessId();
}
#endif
template<class... A> void trace(const char* fmt, A... args) {
    char b[420]{};
    std::snprintf(b, sizeof b, fmt, args...);
    host->log(VISE_LOG_INFO,b);
}
std::optional<Handle> player(Inv& inv) {
    if (!inv.ready() || inv.try_call<bool>(N::PLAYER::_GET_PLAYER_CHARACTER_SWAP_ACTIVE).value_or(true) ||
        inv.try_call<bool>(N::ANIMSCENE::_IS_CUTSCENE_PLAYING).value_or(true) ||
        inv.try_call<bool>(N::STREAMING::IS_PLAYER_SWITCH_IN_PROGRESS).value_or(true) ||
        !inv.try_call<bool>(N::CAMERA::IS_SCREEN_FADED_IN).value_or(false)) return {};
    const auto active = Protagonist(inv).get_character_hash();
    if(active != jason) return {};
    auto h = Player::local(inv).ped_handle();
    Ped p(inv,h);
    if(!h.valid() || !p.exists()) return {};
    const auto pers = inv.try_call<Handle>(N::PERSCHAR::_GET_PERSCHAR_INDEX_FROM_PED_INDEX,h);
    if(!pers) return {};
    U32 who=0;
    if(pers->valid()){
        auto id=inv.try_call<U32>(N::PERSCHAR::_GET_PERSCHAR_INFO_HASH,*pers);
        if(!id) return {};
        who=*id;
    }
    if(!allowedIdentity(p.model_hash(),active,who,false)) return {};
    return h;
}
std::optional<Pose> observe(Inv& inv, Handle h) {
    auto cam=inv.try_call<vise::Vec3>(N::CAMERA::GET_FINAL_RENDERED_CAM_COORD);
    auto rot=inv.try_call<vise::Vec3>(N::CAMERA::GET_FINAL_RENDERED_CAM_ROT,2);
    auto fov=inv.try_call<float>(N::CAMERA::GET_FINAL_RENDERED_CAM_FOV);
    auto gameplay=inv.try_call<bool>(N::CAMERA::IS_GAMEPLAY_CAM_RENDERING);
    auto scenario=inv.try_call<U32>(N::TASK::_GET_SCENARIO_TYPE_OF_POINT_PED_IS_USING,h);
    if(!cam || !rot || !fov || !gameplay || !scenario) return {};
    auto pos=Ped(inv,h).coords();
    return Pose{pos,*cam,*rot,*fov,*scenario,*gameplay};
}
void VISE_CALL key(void*, U32 vk, int down, U32 mods) noexcept {
    if(vk=='Z' && (!down || !(mods & VISE_KEY_MOD_REPEAT)))
        keyboard.store(down && !(mods & (VISE_KEY_MOD_ALT|VISE_KEY_MOD_CTRL|VISE_KEY_MOD_SHIFT)));
}

void VISE_CALL ui(void*,const vise_draw_api_v1* d) noexcept {
    const auto v=state.load();
    const auto published=publishedAt.load();
    const auto now=timeMs();
    if(v==Hidden || now-published>200 || !d || d->size<sizeof(*d) ||
       !d->draw_text || !d->draw_rect || !d->measure_text) return;
    const float w=d->viewport_width, h=d->viewport_height;
    if(w<640 || h<360) return;
    const float s=std::min(h/1440.f,w/2560.f);
    const float x=43*s, y=480*s, width=650*s, height=84*s;
    auto label=[&](const char* msg,float dx,float size,int align,float opacity){
        float tw{},th{};
        d->measure_text(d->ctx,vise::view(msg),1.f,&tw,&th);
        if(!(tw>0 && th>0))return;
        float scale=std::min(size*s/th,(align==VISE_TEXT_ALIGN_LEFT?335.f:278.f)*s/tw);
        d->draw_text(d->ctx,x+dx*s,y+(height-scale*th)*.50f,vise::view(msg),
                     scale,1.f,1.f,1.f,opacity,align);
    };
    d->draw_rect(d->ctx,x,y,width,height,.055f,.055f,.08f,.80f,3*s);
    label("Clean Shaven",22,45,VISE_TEXT_ALIGN_LEFT,1.f);
    const char* action = v==NoSave?"Save unavailable":v==Inactive?"Focus game":v==Clean?"Shaved":v==Waiting?"Checking...":
        v==Unverified?"Check after exit":v==Separate?"Already clean":"Hold X (pad) or Z";
    label(action,628,31,VISE_TEXT_ALIGN_RIGHT,.93f);
    const float pct=static_cast<float>(progress.load())/100.f;
    if(v==Choice && pct>0)
        d->draw_rect(d->ctx,x,y+height-5*s,width*pct,5*s,1.f,1.f,1.f,1.f,0.f);
    if(v==Clean) {
        float tw{},th{};
        auto msg=vise::view("Reopen to refresh. Save to keep the shave.");
        d->measure_text(d->ctx,msg,1.f,&tw,&th);
        if(tw>0 && th>0){
            d->draw_rect(d->ctx,x,y+height,width,54*s,.055f,.055f,.08f,.80f,2*s);
            d->draw_text(d->ctx,x+22*s,y+height+9*s,msg,std::min(28*s/th,606*s/tw),1,1,1,.95f,VISE_TEXT_ALIGN_LEFT);
        }
    }
    drawnAt.store(now);
}
void hide(U64 now) {
    keyboard.store(false);
    (void)hold.tick(now,false,false,false,false);
    state.store(Hidden);progress.store(0);drawnAt.store(0);
}
void show(View v,U64 now) {
    progress.store(v==Choice ? hold.progress() : 0);
    publishedAt.store(now);state.store(v);
}
bool pressed(Inv& inv, U32 a, U32 b, U32 c, bool missing=false) {
    for(U32 id:{a,b,c})
        if(inv.try_call<bool>(N::PAD::IS_CONTROL_PRESSED,0,id).value_or(missing)) return true;
    return false;
}


mirror::SaveChoice storyStore;
using Record=mirror::SaveChoice::Record;
Record record{};
bool restoring{}, observedClean{}, holdOff{}, lastAtMirror{};
U64 acceptedAt{}, firstBeard{}, lastAt{}, restoredAt{}, stable{}, last{}, nextLook{}, next{};
U32 candidate{}, removedPiece{};
unsigned attempts{};
bool clean{}, seenLoad{};

void resetChoice(U64 now,Record initial) {
    record=initial;
    verifying=restoring=observedClean=holdOff=lastAtMirror=false;
    refreshNeeded=stopped=seenLoad=clean=false;
    acceptedAt=firstBeard=lastAt=restoredAt=appliedAt=nextLook=0;
    candidate=removedPiece=0;attempts=0;
    subject={}; stable=now;
    hide(now);
    trace("Mirror: save generation %llu, %s.",record.generation,
        !record.known?"unavailable":record.clean?"Clean Shaven":"ordinary style");
}

bool remember(bool value) {
    if(!storyStore.set(record,value)) {
        holdOff=true;
        trace("Mirror: unable to stage choice. No more automatic changes for this load.");
        return false;
    }
    record.clean=value;
    trace("Mirror: %s staged for the next normal save.",value?"Clean Shaven":"stock style");
    return true;
}

void apply(Inv& inv,Handle h,U64 now,bool automatic,bool kb) {
    auto crew=inv.try_call<bool>(N::PED::IS_META_PED_USING_COMPONENT,h,crewCut);
    auto cut=inv.try_call<bool>(N::PED::IS_META_PED_USING_COMPONENT,h,buzz);
    Face f{};
    if(!cut || !crew || render(*host,h,f,false)!=Result::ready || !f.count || f.stubble || !f.others) return;
    if(!automatic && (!focused() || kb!=keyboard.load() ||
       kb==pressed(inv,0xFBD7B3E6u,0xA4DB0458u,0x6DB8C62Fu)))return;
    if(host->is_menu_open() || !record.known || storyStore.read()!=record || player(inv)!=h) return;
    if(automatic && !record.clean)return;
    previousBuzz=*cut; previousCrew=*crew;
    prior={};
    const auto res=render(*host,h,prior,true);
    if(res!=Result::ready || prior.fingerprint!=f.fingerprint || prior.count!=f.count) {
        stopped=true;
        trace("Mirror: action could not be verified. No retries.");
        if(!automatic)show(Unverified,now);
        return;
    }
    trace("Mirror: requested one shave via %s. Beard=%u piece=%08X other=%u fingerprint=%08X buzz=%d crew=%d.",
        automatic?"saved choice":kb?"Z":"X",prior.count,prior.firstItem,prior.others,prior.fingerprint,int(*cut),int(*crew));
    appliedAt=now; verifying=true; restoring=automatic; refreshNeeded=!automatic; nextLook=0;
    candidate=0;firstBeard=acceptedAt=0;
    removedPiece=f.firstItem;
    if(automatic){
        if(now-restoredAt>30000)attempts=0;
        ++attempts;
        restoredAt=now;
    } else {
        attempts=0;
        show(Waiting,now);
    }
}

void verify(Inv& inv,Handle h,U64 now){
    if(!verifying || now-appliedAt<80)return;
    Face after{};
    auto crew=inv.try_call<bool>(N::PED::IS_META_PED_USING_COMPONENT,h,crewCut);
    auto cut=inv.try_call<bool>(N::PED::IS_META_PED_USING_COMPONENT,h,buzz);
    auto res=render(*host,h,after,false);
    if(res==Result::ready && cut && crew && after.count==0 && after.others==prior.others &&
       after.fingerprint==prior.fingerprint && *crew==previousCrew && *cut==previousBuzz) {
        trace("Mirror: confirmed zero beard. Other parts=%u fingerprint=%08X buzz=%d crew=%d.",
              after.others,after.fingerprint,int(*cut),int(*crew));
        verifying=false;
        observedClean=clean=true;
        if(!restoring)remember(true);
        restoring=false;
    } else if(now-appliedAt>=1300 || res==Result::incompatible || res==Result::fault){
        verifying=false;
        stopped=true;
        trace("Mirror: unverified result. No automatic retry. No further changes this load.");
    }
}

// The menu uses a separate preview model. A highlight is not an application.
// Watch the real Jason, including when the chosen beard is the same one that
// the game loaded before restoration. Never enforce the look in a mirror.
void inspect(Inv& inv,Handle h,U64 now,bool atMirror,bool select,const Pose& view,const Face& f){
    if(!record.clean || holdOff || stopped || verifying)return;
    if(atMirror){
        if(select && observedClean)acceptedAt=now;
        lastAt=now;
    }
    if(!f.count){
        if(atMirror || now-stable>=2000)observedClean=true;
        firstBeard=0;candidate=0;
        return;
    }
    if(!firstBeard || f.firstItem!=candidate){
        firstBeard=now;
        candidate=f.firstItem;
    }
    const bool exitWindow=lastAt && now-lastAt<=1800;
    if(observedClean && (atMirror || exitWindow)){
        const bool confirmed=acceptedAt && now-acceptedAt<=1600;
        const bool keptAfterExit=!atMirror && view.gameplay && now-firstBeard>=180;
        if((confirmed && now-firstBeard>=60) || keptAfterExit){
            trace("Mirror: live beard %08X after grooming. Releasing saved choice.",f.firstItem);
            remember(false);
            observedClean=false;
            firstBeard=acceptedAt=0;
        }
        return;
    }
    if(atMirror || exitWindow || !view.gameplay || host->is_menu_open() ||
       now-stable<1200 || now-firstBeard<300 || (restoredAt && now-restoredAt<3500))return;
    // The game can stream a beard late, or reload the same slot without a
    // new generation. Allow the old piece to return first. Do not chase
    // changes to a different style on a known, already restored character.
    if(observedClean && removedPiece && removedPiece!=f.firstItem)return;
    if(observedClean && now-firstBeard<900)return;
    if(attempts>=3 && now-restoredAt<=30000){
        stopped=true;
        trace("Mirror: repeated changes detected. No further changes this load.");
        return;
    }
    apply(inv,h,now,true,false);
}

void VISE_CALL frame(void*,double) noexcept {
    if(!host)return;
    const auto now=timeMs();
    if(state.load()==Hidden && !verifying && now<next)return;
    next=now+100;
    Inv inv(*host);
    if(!inv.ready()){hide(now);return;}
    const Record active=storyStore.read();
    if(active!=record)resetChoice(now,active);
    const auto target=player(inv);
    if(!target || subject!=*target || now-last>450) {
        if(verifying){
            verifying=false;
            stopped=true;
            trace("Mirror: readback interrupted. No further changes this load.");
        }
        if(target && subject!=*target){
            observedClean=false;
            firstBeard=acceptedAt=lastAt=0;
            candidate=0;
        }
        subject=target.value_or(Handle{});stable=now;
        lastAtMirror=false;
        hide(now);
    }
    last=now;
    if(!target || now-stable<550)return;
    auto h=*target;
    verify(inv,h,now);
    auto view=observe(inv,h);
    if(!view){hide(now);return;}
    const bool atMirror=matches(*view,calibration());
    const bool select=atMirror && pressed(inv,0x43DBF61Fu,0x37933367u,0xC7B5340Au);
    if(atMirror && select && observedClean && record.clean)acceptedAt=now;
    if(!atMirror)refreshNeeded=false;
    if(!verifying && (!seenLoad || (atMirror!=lastAtMirror) || now>=nextLook)){
        lastAtMirror=atMirror;
        nextLook=now+(atMirror?45:140);
        if(atMirror || record.clean || !seenLoad){
            Face f{};
            if(render(*host,h,f,false)!=Result::ready || f.stubble || !f.others) {
                nextLook=0;hide(now);return;
            }
            if(!seenLoad){
                seenLoad=true;
                auto cut=inv.try_call<bool>(N::PED::IS_META_PED_USING_COMPONENT,h,buzz);
                trace("Mirror: initial look, beard=%u piece=%08X other=%u fingerprint=%08X buzz=%d.",
                    f.count,f.firstItem,f.others,f.fingerprint,cut?int(*cut):-1);
            }
            clean=f.count==0;
            if(!clean)refreshNeeded=false;
            inspect(inv,h,now,atMirror,select,*view,f);
        }
    }
    if(!atMirror || host->is_menu_open()){hide(now);return;}
    if(!record.known || holdOff || stopped){
        hide(now);
        show(stopped?Unverified:NoSave,now);
        return;
    }
    if(!focused()){
        keyboard.store(false);
        (void)hold.tick(now,false,false,false,true);
        drawnAt.store(0);
        show(Inactive,now);return;
    }
    auto pad=pressed(inv,0xFBD7B3E6u,0xA4DB0458u,0x6DB8C62Fu);
    auto back=pressed(inv,0x308588E6u,0x22A3B800u,0x156F7119u,true);
    const bool kb=keyboard.load();
    const auto drawn=drawnAt.load();
    const bool visible=drawn && timeMs()-drawn<=180;
    const bool can=visible && !verifying && !clean && (!appliedAt || now-appliedAt>=2000);
    const bool navigating=(kb || pad) && (
        pressed(inv,0x911CB09Eu,0x0DC15ADDu,0x6319DB71u,true) ||
        pressed(inv,0x4403F97Fu,0xB1DA5574u,0x05CA7C52u,true) ||
        pressed(inv,0xAD7FCC5Bu,0x1AF81D9Eu,0xA65EBAB4u,true) ||
        pressed(inv,0x65F9EC5Bu,0x82A9B758u,0xDEB34313u,true));
    bool fire=hold.tick(now,can,kb,pad,select || back || navigating);
    show(verifying?Waiting:clean?(refreshNeeded?Clean:Separate):Choice,now);
    if(fire)apply(inv,h,now,false,kb);
}
void detach(vise::Host h){
    if(tickId.id)h.unregister_tick(tickId);
    if(keyId.id)h.unregister_key(keyId);
    if(hudId.id)h.unregister_hud(hudId);
    tickId={};keyId={};hudId={};
    host.reset();
}
} // namespace
VISE_PLUGIN_ENTRY(const vise_host_api_v1* api,vise_plugin_info_v1* info) {
    vise::Host h(api);
    if(h.check()!=VISE_OK)return VISE_ERR_ABI_MISMATCH;
    auto r=vise::fill_info(info,"Clean-Shaven Jason - Mirror","0.2.0-alpha.2","Trauma-Mama");
    if(r!=VISE_OK)return r;
    if(!supportedRunner() || !h.has_overlay_draw() || !h.has_keyboard()) {
        h.log(VISE_LOG_WARN,"Mirror inactive: requires supported VODKA executable and VISE HUD + keyboard.");
        return VISE_OK;
    }
    host.emplace(h);
    r=h.register_hud(ui,nullptr,&hudId);
    if(r==VISE_OK)r=h.register_key(key,nullptr,&keyId);
    if(r==VISE_OK)r=h.register_tick(frame,nullptr,&tickId);
    if(r!=VISE_OK){detach(h);return r;}
    h.log(VISE_LOG_INFO,"Mirror: loaded, per-save mirror choice.");
    return r;
}
VISE_PLUGIN_SHUTDOWN(const vise_host_api_v1* api) { detach(vise::Host(api)); }
