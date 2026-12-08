#pragma once
#include "organic_pollution.hpp"
#include "live_population_lookup.hpp"
#include "founder_policy.hpp"

namespace genesis::pollution_exposure {
inline constexpr unsigned version=2;
inline constexpr unsigned strain=0;
// Direct drinks use current local burden; a carried portion retains
// collection-time burden. The existing disease pulse owns risk evaluation.
struct Drink {
    std::uint64_t actor,burden;
    unsigned tile,before,after;
};
struct Pulse {
    const World* world;
    const pollution::Ledger* waste;
    const founder_policy::Sanctuary* sanctuary;
    std::uint64_t tick;
    bool exposed;
    std::array<Drink,live_capacity> drinks;
};
inline Pulse* active=nullptr;
struct SourceContext {
    const World* world{};
    const pollution::Ledger* waste{};
    const founder_policy::Sanctuary* sanctuary{};
};
inline const SourceContext* source_context=nullptr;
class Scope {
    Pulse pulse_;
    Pulse* previous_{active};
    SourceContext source_;
    const SourceContext* previous_source_{source_context};
public:
    Scope(const World& w,const pollution::Ledger& waste,
          const founder_policy::Sanctuary* sanctuary) noexcept:
          source_{&w,&waste,sanctuary}{
        source_context=&source_;
        active=nullptr;
        if(w.tick==UINT64_MAX||(w.tick+1)%60)return;
        pulse_.world=&w;pulse_.waste=&waste;pulse_.sanctuary=sanctuary;
        pulse_.tick=w.tick+1;pulse_.exposed=false;
        pulse_.drinks.fill(Drink{});
        active=&pulse_;
    }
    Scope(const Scope&)=delete;
    Scope& operator=(const Scope&)=delete;
    ~Scope(){active=previous_;source_context=previous_source_;}
};
inline bool gather_water(const World& w,Citizen& c,unsigned tile,unsigned stock) noexcept {
    if(!source_context||source_context->world!=&w||!stock||tile>=w.tiles.size()||
       c.carried.water||c.carried.water_source_plus_one||c.carried.water_source_burden)return false;
    const auto& waste=*source_context->waste;
    const auto burden=waste.burden[tile];
    c.carried.water_source_plus_one=static_cast<std::uint16_t>(tile+1);
    c.carried.water_source_burden=burden;
    pollution::observe(waste,{pollution::Event::gather,tile,burden,burden,c.id,stock,stock-1,c.id});
    return true;
}
inline bool consume_carried(const World& w,const Citizen& recipient,Citizen& provider) noexcept {
    if(!source_context||source_context->world!=&w||provider.carried.water!=1||
       !provider.carried.water_source_plus_one||
       provider.carried.water_source_plus_one>w.tiles.size())return false;
    const auto tile=unsigned(provider.carried.water_source_plus_one-1);
    const auto burden=provider.carried.water_source_burden;
    pollution::observe(*source_context->waste,{pollution::Event::carried_drink,tile,
        burden,burden,recipient.id,1,0,provider.id});
    // The physical debit remains in portable::take; no second stock
    // withdrawal or thirst relief. A protected source/recipient draws no risk.
    if(active&&active->world==&w&&w.tick+1==active->tick&&recipient.id>=3&&
       recipient.health&&burden&&!(active->sanctuary&&
       (founder_policy::contains(*active->sanctuary,recipient.x,recipient.y)||
        founder_policy::contains(*active->sanctuary,tile%width,tile/width)))){
        const auto slot=live_slot(w,recipient.id);
        if(slot<live_capacity&&!active->drinks[slot].actor){
            active->drinks[slot]={recipient.id,burden,tile,1,0};
            active->exposed=true;
        }
    }
    provider.carried.water_source_plus_one=0;
    provider.carried.water_source_burden=0;
    return true;
}
inline void record(const World& w,const Citizen& c,unsigned tile,unsigned before,unsigned after) noexcept {
    if(!active||active->world!=&w||w.tick+1!=active->tick||
       c.id<3||!c.health||tile>=w.tiles.size()||!before||after!=before-1||
       !active->waste->burden[tile]||
       (active->sanctuary&&
        (founder_policy::contains(*active->sanctuary,c.x,c.y)||
         founder_policy::contains(*active->sanctuary,tile%width,tile/width))))return;
    const auto slot=live_slot(w,c.id);
    if(slot>=live_capacity||active->drinks[slot].actor)return;
    active->drinks[slot]={c.id,active->waste->burden[tile],tile,before,after};
    active->exposed=true;
    pollution::observe(*active->waste,{pollution::Event::drink,tile,
        active->waste->burden[tile],active->waste->burden[tile],c.id,before,after});
}
inline bool present(const World& w) noexcept {
    return active&&active->world==&w&&active->tick==w.tick&&active->exposed;
}
inline Drink get(const World& w,std::size_t slot,const Citizen& c) noexcept {
    if(!present(w)||slot>=live_capacity||active->drinks[slot].actor!=c.id||
       (active->sanctuary&&founder_policy::contains(*active->sanctuary,c.x,c.y)))return {};
    return active->drinks[slot];
}
}
