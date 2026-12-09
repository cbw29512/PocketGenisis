#pragma once
#include "organic_pollution.hpp"
#include "live_population_lookup.hpp"
#include "founder_policy.hpp"

namespace genesis::pollution_exposure {
inline constexpr unsigned version=3,strain=0,interval=60;
struct Drink {
    std::uint64_t actor{},burden{};
    unsigned tile{},before{},after{};
    std::uint64_t source_tick{};
    unsigned prevention{};
};
struct Pulse {
    const World* world{};
    const pollution::Ledger* waste{};
    const founder_policy::Sanctuary* sanctuary{};
    std::uint64_t tick{};
    bool exposed{};
};
inline Pulse* active=nullptr;
class Scope {
    Pulse pulse_;
    Pulse* previous_{active};
public:
    Scope(const World& w,const pollution::Ledger& waste,
          const founder_policy::Sanctuary* sanctuary) noexcept:
          pulse_{&w,&waste,sanctuary,w.tick==UINT64_MAX?0:w.tick+1,false}{
        active=&pulse_;
        // No population scan on ordinary ticks.
        if(pulse_.tick&&pulse_.tick%interval==0)
            for(std::size_t i=0;i<w.descendant_count;++i)
                if(w.descendants[i].pending_water.tick){pulse_.exposed=true;break;}
    }
    Scope(const Scope&)=delete;
    Scope& operator=(const Scope&)=delete;
    ~Scope(){active=previous_;}
};
inline bool collecting(const World& w) noexcept {
    return active&&active->world==&w&&active->tick&&w.tick!=UINT64_MAX&&w.tick+1==active->tick;
}
inline bool valid_pending(const Citizen& c) noexcept {
    const auto& p=c.pending_water;
    if(!p.tick)return !p.burden&&!p.tile_plus_one&&!p.water_before&&!p.prevention_faces;
    return c.id>=3&&p.tick>=c.birth_tick&&p.burden&&p.tile_plus_one&&
        p.tile_plus_one<=std::size_t(width)*height&&p.water_before&&
        p.prevention_faces<=50&&p.prevention_faces%10==0;
}
// Boundary validators must reject future or stale unresolved exposure.
// A completed pulse has consumed or discarded the window for every Pixel.
inline bool valid_at(const Citizen& c,std::uint64_t observed) noexcept {
    return valid_pending(c)&&(!c.pending_water.tick||
        (c.pending_water.tick<=observed&&
         c.pending_water.tick>observed-observed%interval));
}
inline bool admit(World& w,const Citizen& recipient,unsigned tile,
                  std::uint64_t burden,unsigned before) noexcept {
    if(!collecting(w)||recipient.id<3||!recipient.health||!burden||!before||
       before>UINT16_MAX||tile>=w.tiles.size()||
       founder_policy::protected_citizen(recipient,w.tick,true)||
       (active->sanctuary&&
        (founder_policy::contains(*active->sanctuary,recipient.x,recipient.y)||
         founder_policy::contains(*active->sanctuary,tile%width,tile/width))))return false;
    const auto slot=live_slot(w,recipient.id);
    if(slot<2||slot>=live_capacity)return false;
    auto& c=w.descendants[slot-2];
    if(&c!=&recipient||c.pending_water.tick)return false;
    c.pending_water={active->tick,burden,static_cast<std::uint16_t>(tile+1),
                     static_cast<std::uint16_t>(before),0};
    active->exposed=true;return true;
}
// Late arbitration may collect a portion, never drink it. Its eventual
// consumption belongs to the next ordinary survival/exposure window.
inline bool late_collection(const World& w) noexcept {
    return active&&active->world==&w&&active->tick==w.tick&&w.tick&&w.tick%interval==0;
}
inline bool gather_water(const World& w,Citizen& c,unsigned tile,unsigned stock,
                         bool late=false) noexcept {
    if(!(late?late_collection(w):collecting(w))||!stock||tile>=w.tiles.size()||c.carried.water||
       c.carried.water_source_plus_one||c.carried.water_source_burden)return false;
    const auto& waste=*active->waste;
    const auto burden=waste.burden[tile];
    c.carried.water_source_plus_one=static_cast<std::uint16_t>(tile+1);
    c.carried.water_source_burden=burden;
    pollution::observe(waste,{pollution::Event::gather,tile,burden,burden,c.id,stock,stock-1,c.id});
    return true;
}
// The same existing provenance follows a collected portion to its new
// holder. No contamination is resampled and no disease exposure occurs.
inline bool handoff_carried(const World& w,const Citizen& recipient,const Citizen& provider) noexcept {
    if(!active||active->world!=&w||
       !(collecting(w)||(active->tick&&active->tick==w.tick))||
       recipient.id<3||provider.id<3||recipient.id==provider.id||
       recipient.carried.water||recipient.carried.water_source_plus_one||
       recipient.carried.water_source_burden||provider.carried.water!=1||
       !provider.carried.water_source_plus_one||
       provider.carried.water_source_plus_one>w.tiles.size())return false;
    const auto tile=unsigned(provider.carried.water_source_plus_one-1);
    const auto burden=provider.carried.water_source_burden;
    pollution::observe(*active->waste,{pollution::Event::carried_handoff,tile,
        burden,burden,recipient.id,1,0,provider.id,false});
    return true;
}
inline bool consume_carried(World& w,const Citizen& recipient,Citizen& provider) noexcept {
    if(!collecting(w)||provider.carried.water!=1||!provider.carried.water_source_plus_one||
       provider.carried.water_source_plus_one>w.tiles.size())return false;
    const auto tile=unsigned(provider.carried.water_source_plus_one-1);
    const auto burden=provider.carried.water_source_burden;
    const bool selected=admit(w,recipient,tile,burden,1);
    pollution::observe(*active->waste,{pollution::Event::carried_drink,tile,
        burden,burden,recipient.id,1,0,provider.id,selected});
    provider.carried.water_source_plus_one=0;
    provider.carried.water_source_burden=0;
    return true;
}
inline void record(World& w,const Citizen& c,unsigned tile,unsigned before,unsigned after) noexcept {
    if(!collecting(w)||tile>=w.tiles.size()||!before||after!=before-1)return;
    const auto burden=active->waste->burden[tile];
    if(admit(w,c,tile,burden,before))
        pollution::observe(*active->waste,{pollution::Event::drink,tile,burden,burden,
            c.id,before,after,0,true});
}
inline bool present(const World& w) noexcept {
    return active&&active->world==&w&&active->tick==w.tick&&
        w.tick%interval==0&&active->exposed;
}
inline Drink get(const World& w,std::size_t slot,const Citizen& c) noexcept {
    const auto& p=c.pending_water;
    if(!present(w)||slot>=live_capacity||!p.tick||p.tick>w.tick||w.tick-p.tick>=interval||
       !valid_pending(c)||(active->sanctuary&&
       founder_policy::contains(*active->sanctuary,c.x,c.y)))return {};
    return {c.id,p.burden,unsigned(p.tile_plus_one-1),p.water_before,
            unsigned(p.water_before-1),p.tick,p.prevention_faces};
}
inline void finish(World& w) noexcept {
    if(!present(w))return;
    for(std::size_t i=0;i<w.descendant_count;++i)w.descendants[i].pending_water={};
    active->exposed=false;
}
}
