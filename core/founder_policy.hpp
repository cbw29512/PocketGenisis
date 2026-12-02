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
enum class Phase : std::uint8_t { founding, observing, repopulating };
// Explicit sanctuary state; footprint and viability thresholds are not
// selected here. This is not yet a persistent codec or tick policy.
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
}
