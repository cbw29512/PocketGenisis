#pragma once
#include "organic_pollution.hpp"
#include "live_population_lookup.hpp"
#include "founder_policy.hpp"

namespace genesis::pollution_exposure {
inline constexpr unsigned version=1;
inline constexpr unsigned strain=0;
// Only actual direct freshwater debits in the disease pulse qualify.
// Carried water requires source provenance and is not guessed from
// the consumer's current location. No persisted duplicate waste stock.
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
class Scope {
    Pulse pulse_;
    Pulse* previous_{active};
public:
    Scope(const World& w,const pollution::Ledger& waste,
          const founder_policy::Sanctuary* sanctuary) noexcept {
        active=nullptr;
        if(w.tick==UINT64_MAX||(w.tick+1)%60)return;
        pulse_.world=&w;pulse_.waste=&waste;pulse_.sanctuary=sanctuary;
        pulse_.tick=w.tick+1;pulse_.exposed=false;
        pulse_.drinks.fill(Drink{});
        active=&pulse_;
    }
    Scope(const Scope&)=delete;
    Scope& operator=(const Scope&)=delete;
    ~Scope(){active=previous_;}
};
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
