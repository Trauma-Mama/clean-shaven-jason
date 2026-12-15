#pragma once
#include <vise/game_ui.hpp>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string_view>

namespace mirror {
using Gen = std::uint64_t;

// All calls are on the VISE script tick. Only the host touches the save.
// No file polling, profile data, custom save parser or global override.
class SaveChoice {
    static constexpr char key[] = "TraumaMama.CleanShavenJason";
    static constexpr std::string_view on = "CSJ1:1", off = "CSJ1:0";
    vise_gameui_api_v1 api{};
    bool available() noexcept {
        if(api.ctx) return true;
#ifdef MIRROR_TEST
        return false;
#else
        HMODULE core=GetModuleHandleW(L"vise_core.dll");
        if(!core) return false;
        using Fetch=int(VISE_CALL*)(void*,std::uint32_t);
        auto symbol=GetProcAddress(core,"vise_core_get_gameui_api");
        Fetch fetch{};
        static_assert(sizeof(fetch)==sizeof(symbol));
        std::memcpy(&fetch,&symbol,sizeof(fetch));
        vise_gameui_api_v1 table{};
        if(!fetch || fetch(&table,sizeof table)!=1 || table.version!=VISE_GAMEUI_API_VERSION ||
           table.size<offsetof(vise_gameui_api_v1,save_data_set)+sizeof(table.save_data_set) ||
           !table.ctx || !table.save_data_get || !table.save_data_set) return false;
        api=table;
        return true;
#endif
    }
public:
    struct Record {
        Gen generation{};
        bool known{}, clean{};
        constexpr bool operator==(const Record&) const = default;
    };
#ifdef MIRROR_TEST
    void connect(vise_gameui_api_v1 t) noexcept {api=t;}
#endif
    Record read() noexcept {
        if(!available())return {};
        Gen g{};
        char data[4096];
        std::uint32_t length{};
        std::int32_t present=-1;
        if(api.save_data_get(api.ctx,key,&g,data,sizeof data,&length,&present)!=VISE_OK ||
           !g || length>sizeof data) return {};
        if(!present && length==0)return {g,true,false};
        if(present==1){
            const std::string_view value(data,length);
            if(value==on || value==off)return {g,true,value==on};
        }
        // Late, unreadable or newer payloads must not be overwritten.
        return {g,false,false};
    }
    bool set(Record r,bool clean) noexcept {
        if(!r.known || !r.generation || read()!=r) return false;
        if(r.clean==clean)return true;
        const auto s=clean?on:off;
        if(api.save_data_set(api.ctx,key,r.generation,s.data(),static_cast<std::uint32_t>(s.size()))!=VISE_OK)
            return false;
        return read()==Record{r.generation,true,clean};
    }
};
} // namespace mirror
