#pragma once
#include "career_policy.hpp"
#include "personality_policy.hpp"

namespace genesis::career::selection {
// Role IDs must come from the caller's qualified occupation registry.
// A preference is not a reservation, assignment or award of skill.
namespace p=personality_policy;
namespace d=decision_probability;
inline constexpr unsigned version=1,no_roll=d::faces;
struct Option {
    std::uint16_t role_id{};
    p::Intent intent{p::Intent::work};
    LaborDemand demand{};
    unsigned aptitude{}; // Existing effective capability, 0..100.
    bool available{},qualified{},training_available{};
};
// Shared existing career readiness formula for actual vacancies and
// normalized resource-shortage offers. Demand pressure is basis points;
// aptitude is a capability score. No new probability coefficient.
inline constexpr unsigned readiness_weight(unsigned pressure,unsigned aptitude) noexcept {
    return pressure>scale||aptitude>100?0u:1+(pressure/100+aptitude)*99/200;
}
template<std::size_t N> struct Assessment {
    d::ChoiceWeights<N> inputs{};
    d::Distribution<N> distribution{};
};
template<std::size_t N>
inline Assessment<N> assess(const std::array<Option,N>& options,
        const p::Traits& traits,bool adult_mortal,bool can_seek_work) noexcept {
    static_assert(N>0&&N<=d::faces);
    if(!adult_mortal||!can_seek_work||!p::valid(traits))return {};
    Assessment<N> a{};
    for(std::size_t i=0;i<N;++i){
        const auto& o=options[i];
        // Stable registry ordering prevents accidental tie-order changes.
        if(!o.role_id||(i&&options[i-1].role_id>=o.role_id)||
           o.aptitude>100||unsigned(o.intent)>=unsigned(p::Intent::count))return {};
        const bool vacancy=o.demand.required>o.demand.staffed;
        a.inputs.eligible[i]=o.available&&vacancy&&(o.qualified||o.training_available);
        a.inputs.factor[i]=p::factor(o.intent,traits);
        if(!a.inputs.eligible[i])continue;
        // Low aptitude never eliminates a genuinely accessible occupation.
        a.inputs.baseline[i]=readiness_weight(shortage_bps(o.demand.required,o.demand.staffed),o.aptitude);
    }
    a.distribution=d::allocate(a.inputs);
    return a;
}
template<std::size_t N> struct Receipt {
    bool valid{},rolled{};
    std::uint16_t role_id{};
    unsigned roll{no_roll};
    Assessment<N> assessment{};
};
template<std::size_t N>
inline Receipt<N> choose(const std::array<Option,N>& options,const p::Traits& traits,
        bool adult_mortal,bool can_seek_work,unsigned roll) noexcept {
    const auto a=assess(options,traits,adult_mortal,can_seek_work);
    if(!a.distribution.valid)return {};
    unsigned active=0;std::size_t selected=N;
    for(std::size_t i=0;i<N;++i)if(a.distribution.count[i]){++active;selected=i;}
    if(active==1){
        if(roll!=no_roll)return {};
        return {true,false,options[selected].role_id,no_roll,a};
    }
    if(!d::select(a.distribution,roll,selected))return {};
    return {true,true,options[selected].role_id,roll,a};
}
}
