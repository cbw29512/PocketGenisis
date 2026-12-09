#pragma once
#include "world.hpp"

namespace genesis::founder_policy {
// Identity is authoritative; biological attributes never grant founder work.
inline constexpr bool is_founder(std::uint64_t id) noexcept {
    return id==1 || id==2;
}
inline constexpr bool is_mortal(std::uint64_t id) noexcept {
    return id>=3;
}
// Shared admission for research, construction and economic work.
// Elder citizens remain eligible; individual health and skills are separate.
inline bool may_work(const Citizen& c,std::uint64_t tick) noexcept {
    if(!is_mortal(c.id)||!c.health||c.birth_tick>tick) return false;
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    if(c.career_time.retired_since||
       c.military_service.status==military::service::Status::active)return false;
#endif
    const auto stage=life_stage(c,tick);
    return stage==LifeStage::adult||stage==LifeStage::elder;
}
// Ordinary reproduction belongs exclusively to mortal citizens.
struct MortalParentAdmission {
    bool operator()(const Citizen& c) const noexcept {return is_mortal(c.id);}
};
// Garden-born minors retain protection until adulthood.
inline bool protected_child(const Citizen& c,std::uint64_t tick) noexcept {
    return is_mortal(c.id)&&c.parent1==1&&c.parent2==2&&
        c.birth_tick<=tick&&life_stage(c,tick)<LifeStage::adult;
}
inline bool protected_citizen(const Citizen& c,std::uint64_t tick,bool enabled) noexcept {
    return enabled&&(is_founder(c.id)||protected_child(c,tick));
}
// Shared definition of reproductive future: temporary deprivation is
// not extinction. Stop as soon as the requested threshold is reached.
inline std::size_t reproductive_candidates(const World& w,
        std::size_t limit=descendant_capacity) noexcept {
    std::size_t count=0;
    for(std::size_t i=0;i<w.descendant_count&&count<limit;++i){
        const auto& c=w.descendants[i];
        if(c.health&&c.birth_tick<=w.tick&&life_stage(c,w.tick)<LifeStage::elder)
            ++count;
    }
    return count;
}
inline bool has_reproductive_future(const World& w) noexcept {
    return reproductive_candidates(w,2)>=2;
}
enum class Phase : std::uint8_t { founding, observing, repopulating };
// Canonical persisted sanctuary footprint. Membership is derived from these
// coordinates; do not add a second occupant list or parallel needs counter.
struct Sanctuary {
    std::uint16_t x{},y{},columns{},rows{};
    Phase phase{Phase::founding};
};
inline bool valid(const Sanctuary& s) noexcept {
    return s.columns>0&&s.rows>0&&s.x<width&&s.y<height&&
        s.columns<=width-s.x&&s.rows<=height-s.y&&
        static_cast<unsigned>(s.phase)<=static_cast<unsigned>(Phase::repopulating);
}
inline bool contains(const Sanctuary& s,std::uint16_t x,std::uint16_t y) noexcept {
    return valid(s)&&x>=s.x&&y>=s.y&&x-s.x<s.columns&&y-s.y<s.rows;
}
// Needs protection is derived from the existing footprint and current age.
// Hunger/thirst are accumulated unmet-need meters: zero represents full supply.
inline bool protects_sanctuary_needs(const World& world,const Citizen& citizen,
                                     const Sanctuary* sanctuary) noexcept {
    return sanctuary&&contains(*sanctuary,citizen.x,citizen.y)&&
        (is_founder(citizen.id)||protected_child(citizen,world.tick)||
         life_stage(citizen,world.tick)==LifeStage::infant);
}
inline void apply_sanctuary_abundance(Citizen& citizen) noexcept {
    citizen.hunger=0;
    citizen.thirst=0;
    citizen.action=Action::idle;
#ifdef PG_DEPRIVATION_CLOCK_PROBE
    citizen.food_exposure=0;
    citizen.water_exposure=0;
#endif
}
}
