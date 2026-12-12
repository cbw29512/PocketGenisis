#pragma once
#if !defined(PG_LAB_RECOVERY_RUNTIME_EXPERIMENT) || !defined(PG_LAB_DISEASE_EVIDENCE)
#error "Water treatment requires the disposable recovery/evidence profile"
#endif
#include "live_population_lookup.hpp"
#include "probability.hpp"

namespace genesis::water_treatment {
// Only the existing fictional strain zero's environmental exposure is
// modeled as water-associated in this candidate. Contact stays unchanged.
// Benefits apply to the actual drink in the current tick only.
inline constexpr unsigned version=probability::ordinary_runtime_version,environmental_strain=0,fuel_cost=1;
struct Receipt {
    std::uint64_t tick{},recipient{},provider{},community{};
    std::size_t hearth{};
    unsigned level{},wood_before{},wood_after{};
};
using Sink=bool(*)(void*,const Receipt&) noexcept;
inline Sink sink=nullptr;
inline void* context=nullptr;
struct Pulse {
    std::array<std::uint8_t,live_capacity> levels{};
    std::uint64_t tick{};
    bool fault{};
};
inline Pulse* active=nullptr;
class Scope {
    Pulse pulse_{};
    Pulse* previous_{active};
public:
    explicit Scope(std::uint64_t tick) noexcept {pulse_.tick=tick;active=&pulse_;}
    Scope(const Scope&)=delete;
    Scope& operator=(const Scope&)=delete;
    ~Scope(){active=previous_;}
    bool good() const noexcept {return !pulse_.fault;}
};
inline bool pay(World& w,const Citizen& recipient,const Citizen& provider,
                std::uint64_t community,unsigned level,std::size_t hearth) noexcept {
    if(!active||active->fault||w.tick==UINT64_MAX||active->tick!=w.tick+1||
       !community||!level||level>5||hearth>=w.tiles.size())return false;
    const auto slot=live_slot(w,recipient.id);
    if(slot>=live_capacity||active->levels[slot])return false;
    auto& wood=w.tiles[hearth].wood;
    if(wood<fuel_cost)return false;
    const Receipt r{active->tick,recipient.id,provider.id,community,hearth,
                    level,wood,unsigned(wood)-fuel_cost};
    if(!sink||!sink(context,r)){active->fault=true;return false;}
    wood-=fuel_cost;active->levels[slot]=static_cast<std::uint8_t>(level);
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    if(slot>=2){
        auto& pending=w.descendants[slot-2].pending_water;
        if(pending.tick==active->tick)
            pending.prevention_faces=static_cast<std::uint16_t>(probability::operating_level(level).benefit);
    }
#endif
    return true;
}
inline unsigned reduction(const World& w,std::size_t slot,std::size_t strain) noexcept {
    if(!active||active->fault||active->tick!=w.tick||slot>=live_capacity||
       strain!=environmental_strain)return 0;
    return static_cast<unsigned>(probability::operating_level(active->levels[slot]).benefit);
}
}
