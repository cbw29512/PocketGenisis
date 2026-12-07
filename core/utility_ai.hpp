#pragma once
#include "population.hpp"
#include "probability.hpp"
#include <algorithm>
#include <cstdlib>
namespace genesis::utility_ai {
// Use existing trait indices; do not alter the checkpoint's trait meanings.
enum Drive : std::uint8_t {care,survival,wonder,invention,exploration,social,creativity,rest,drive_count};
enum Choice : std::uint8_t {idle,feed,forage,investigate,experiment,wander,interact,create,sleep,choice_count};
using Mask=std::uint16_t;
inline constexpr Mask bit(Choice c) noexcept {return Mask(1u<<unsigned(c));}
struct Context {
    std::uint16_t dependents{}; // Locally observed, actual responsibilities
    std::uint8_t dependent_need{};
    Mask eligible{};
};
struct Drives {std::array<std::uint8_t,drive_count> value{};};
struct Weights {std::array<std::uint8_t,choice_count> value{};};
inline unsigned cap(unsigned v) noexcept {return std::min(100u,v);}
inline Drives evaluate(const Citizen& c,const Context& context) noexcept {
    const auto& p=c.personality;
    const unsigned burden=context.dependents?
        cap(35u+15u*std::min(4u,unsigned(context.dependents))+unsigned(context.dependent_need)/2):0u;
    unsigned stress=std::max({unsigned(c.hunger),unsigned(c.thirst),100u-cap(c.health)});
#ifdef PG_FATIGUE_PROBE
    stress=std::max(stress,unsigned(c.fatigue));
#endif
    stress=cap(stress);
    // Integer math; available attention falls under care and survival pressure.
    const auto discretionary=[&](unsigned baseline){
        return std::uint8_t(cap(baseline)*(100u-burden*3/4)*(100u-stress*3/4)/10000u);
    };
    Drives d{};
    d.value[care]=std::uint8_t(context.dependents?cap(burden+unsigned(p[2])/4):0);
    d.value[survival]=std::uint8_t(stress);
    d.value[wonder]=discretionary(p[0]);
    d.value[invention]=discretionary((unsigned(p[0])+p[3]+p[1])/3);
    d.value[exploration]=discretionary((unsigned(p[0])+p[5])/2);
    d.value[social]=discretionary(p[4]);
    d.value[creativity]=discretionary(p[3]);
#ifdef PG_FATIGUE_PROBE
    d.value[rest]=std::uint8_t(cap(c.fatigue));
#endif
    return d;
}
// Read-only context projection from validated live state. Only nearby living
// infants with known family/guardian links contribute. No observer history.
using Contexts=std::array<Context,live_capacity>;
inline Contexts local_contexts(const World& w) noexcept {
    Contexts result{};
    const auto count=std::min(w.descendant_count,w.descendants.size());
    for(std::size_t i=0;i<count;++i){
        const auto& child=w.descendants[i];
        if(!child.health||life_stage(child,w.tick)!=LifeStage::infant)continue;
        const std::array<std::uint64_t,3> carers{{child.parent1,child.parent2,child.guardian_id}};
        for(unsigned k=0;k<carers.size();++k){
            const auto id=carers[k];
            if(!id||(k>0&&id==carers[0])||(k>1&&id==carers[1]))continue;
            const auto slot=live_slot(w,id);
            if(slot>=result.size())continue;
            const auto* adult=slot<2?&w.founders[slot]:&w.descendants[slot-2];
            if(!adult->health)continue;
            const int dx=int(adult->x)-int(child.x),dy=int(adult->y)-int(child.y);
            // Local perception (same or adjacent tile); not a care execution rule.
            if(std::abs(dx)+std::abs(dy)>1)continue;
            auto& context=result[slot];
            if(context.dependents<65535)++context.dependents;
            context.dependent_need=std::max(context.dependent_need,
                std::max({child.hunger,child.thirst,std::uint8_t(100u-cap(child.health))}));
        }
    }
    return result;
}
inline Weights weights(const Drives& d,Mask eligible) noexcept {
    Weights w{};
    constexpr Drive mapping[]={care,survival,wonder,invention,exploration,social,creativity,rest};
    if(eligible&bit(idle))w.value[idle]=10;
    for(unsigned i=1;i<choice_count;++i)
        if(eligible&bit(static_cast<Choice>(i)))w.value[i]=std::uint8_t(cap(d.value[mapping[i-1]]));
    return w;
}
inline bool select(const Weights& w,Rng& rng,Choice& choice) noexcept {
    unsigned total=0;for(auto v:w.value)total+=v;
    choice=idle;
    std::uint32_t roll{};
    if(!rng.bounded(total,roll))return false;
    std::size_t selected{};
    if(!probability::select_ticket(w.value,total,roll,selected))return false;
    choice=static_cast<Choice>(selected);return true;
}
}
