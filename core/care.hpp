#pragma once
#include "population.hpp"
#include "potable_water_access.hpp"
#include "land_movement.hpp"
#include "founder_policy.hpp"
#include "survival_priority.hpp"
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
#include "pollution_exposure.hpp"
#endif
#ifdef PG_AGE_NUTRITION_PROBE
#include "age_nutrition.hpp"
#endif
#ifdef PG_LAB_THERMAL_EXPERIMENT
#include "thermal_context.hpp"
#endif
#include <algorithm>
#include <cstdlib>
#if defined(PG_FAMILY_PROVISIONING_PROBE) && !(defined(PG_INFANT_CARE_PROBE) && defined(PG_CARE_TRIAGE_PROBE))
#error "Family provisioning requires existing ranked infant care and triage"
#endif

namespace genesis {
inline void accrue_needs(Citizen& c) noexcept {
    c.action=Action::idle;
    c.hunger=static_cast<std::uint8_t>(std::min(100,c.hunger+1));
    c.thirst=static_cast<std::uint8_t>(std::min(100,c.thirst+1));
}
// Keep the existing one-argument primitive for legacy callers and tests.
inline void accrue_needs(Citizen& c,std::uint64_t tick) noexcept {
#ifdef PG_AGE_NUTRITION_PROBE
    nutrition::accrue(c,tick);
#else
    (void)tick;
    accrue_needs(c);
#endif
}
// Authoritative world-aware path shared by independently acting Pixels and
// dependent preparation. The legacy primitive remains available for tests.
inline void accrue_needs(World& w,Citizen& c) noexcept {
    accrue_needs(c,w.tick);
#ifdef PG_LAB_THERMAL_EXPERIMENT
    thermal::accrue_needs(w,c);
#endif
}
inline bool urgent_need(const Citizen& c) noexcept {
    return c.hunger>=12||c.thirst>=12;
}
inline int distance_between(const Citizen& a,const Citizen& b) noexcept {
    return std::abs(int(a.x)-int(b.x))+std::abs(int(a.y)-int(b.y));
}
inline std::uint16_t& resource_stock(World& w,int x,int y,bool water) noexcept {
    auto& t=w.tiles[static_cast<std::size_t>(y)*width+static_cast<std::size_t>(x)];
    return water?t.water:t.food;
}
// Shared need satisfaction after a real food/water unit has been debited.
inline void satisfy_need(Citizen& recipient,bool water) noexcept {
    auto& need=water?recipient.thirst:recipient.hunger;
    need=static_cast<std::uint8_t>(std::max(0,need-12));
    recipient.action=water?Action::drink:Action::eat;
}
// Authoritative consumption, shared by independent survival and dependent care.
inline bool consume_resource(World& w,Citizen& recipient,int x,int y,bool water) noexcept {
    if(x<0||x>=width||y<0||y>=height||(water&&!drinkable_water_location(w,x,y)))return false;
    auto& stock=resource_stock(w,x,y,water);
    if(!stock)return false;
    --stock;
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    if(water)pollution_exposure::record(w,recipient,unsigned(y*width+x),unsigned(stock)+1,stock);
#endif
    satisfy_need(recipient,water);
    return true;
}
inline bool consume_need(World& w,Citizen& recipient,int x,int y) noexcept {
    return consume_resource(w,recipient,x,y,priority::water_first(recipient));
}
// Optional local food reserve policy; default paths have identical behavior.
struct NoReserveFood {
    bool operator()(World&,Citizen&,const Citizen&) const noexcept {return false;}
    void after_food(World&,Citizen&,const Citizen&) const noexcept {}
};
// Optional food choice before vegetation. The default preserves all legacy
// policies; a specialized policy may use actual alternate local food.
// ADL hook for a real successful drink, including carried water.
template<class Food>
inline void after_water(World&,Citizen&,const Citizen&,const Food&) noexcept {}
template<class Food>
inline bool preferred_food(World&,Citizen&,const Citizen&,const Food&) noexcept {return false;}
template<class Food>
inline bool consume_with_reserve(World& w,Citizen& recipient,
#ifdef PG_PORTABLE_SUPPLIES_PROBE
                                 Citizen& provider,
#else
                                 const Citizen& provider,
#endif
                                 bool water,const Food& reserve) noexcept {
#if defined(PG_PORTABLE_SUPPLIES_PROBE) && defined(PG_PORTABLE_USE_FIRST_PROBE)
    // Consume carried supplies before harvesting, hunting or fishing.
    // take() performs the sole debit, expiry and shared-supply accounting.
    if(portable::take(w,recipient,provider,water)){
        satisfy_need(recipient,water);
        if(water)after_water(w,recipient,provider,reserve);
        return true;
    }
#endif
#ifdef PG_RESERVE_GOAL_PROBE
    // Draw down usable local reserves before collecting fresh food when
    // the store is in its consumption phase. The policy enforces locality.
    if(!water&&reserve(w,recipient,provider)){
        reserve.after_food(w,recipient,provider);return true;
    }
#endif
    if(!water&&preferred_food(w,recipient,provider,reserve)) {
        reserve.after_food(w,recipient,provider);return true;
    }
    if(!consume_resource(w,recipient,provider.x,provider.y,water)){
#if defined(PG_PORTABLE_SUPPLIES_PROBE) && !defined(PG_PORTABLE_USE_FIRST_PROBE)
        if(portable::take(w,recipient,provider,water)){
            satisfy_need(recipient,water);
            if(water)after_water(w,recipient,provider,reserve);
            return true;
        }
#endif
        if(water||!reserve(w,recipient,provider))return false;
    }
    // Exactly one successful food debit precedes any optional cooking benefit.
    if(!water) reserve.after_food(w,recipient,provider);
    else after_water(w,recipient,provider,reserve);
    return true;
}
using CareRequests=std::array<std::uint16_t,live_capacity>;
#ifdef PG_CARE_TRIAGE_PROBE
// A healthy caregiver can defer a mildly urgent personal need for one
// actual care action when the infant is in severe distress. These are
// provisional simulator thresholds, not human physiological measurements.
inline bool care_window(const Citizen& adult,const Citizen& child,unsigned upcoming=0) noexcept {
    const unsigned own=std::max(adult.hunger,adult.thirst)+upcoming;
    return adult.health>=50&&(own<12||
           (own<24&&std::max(child.hunger,child.thirst)>=72));
}
#endif
// Temporary local care, never a change to biological genealogy.
inline const Citizen* local_orphan_carer(const World& w,const Citizen& child,
                                        int radius,const CareRequests* requests=nullptr,bool protect=false) noexcept {
    auto eligible=[&](const Citizen& c,std::size_t slot) {
        return !founder_policy::protected_citizen(c,w.tick,protect)&&life_stage(c,w.tick)>=LifeStage::adult&&c.health>=50&&c.personality[2]>=50&&
#ifdef PG_CARE_TRIAGE_PROBE
               care_window(c,child,1)&&
#else
               c.hunger<11&&c.thirst<11&&
#endif
               (!requests||!(*requests)[slot]);
    };
    const auto guardian_slot=live_slot(w,child.guardian_id);
    if(guardian_slot<live_capacity) {
        const auto& guardian=guardian_slot<2?w.founders[guardian_slot]:w.descendants[guardian_slot-2];
        if(distance_between(guardian,child)<=radius&&eligible(guardian,guardian_slot)) return &guardian;
    }
    const Citizen* best=nullptr;
    int best_distance=radius+1;
    auto consider=[&](const Citizen& c,std::size_t slot) {
        // Reject distant candidates before any age/eligibility work.
        // Slots are stable during this phase, so no repeated ID search.
        const int distance=distance_between(c,child);
        if(distance>radius||!eligible(c,slot)) return;
        // Nearest available adult; stable compassion and ID tie breakers.
        if(!best||distance<best_distance||(distance==best_distance&&
           (c.personality[2]>best->personality[2]||
            (c.personality[2]==best->personality[2]&&c.id<best->id)))) {
            best=&c;best_distance=distance;
        }
    };
    for(std::size_t i=0;i<w.founders.size();++i) consider(w.founders[i],i);
    for(std::size_t i=0;i<w.descendant_count;++i) consider(w.descendants[i],i+2);
    return best;
}
inline CareRequests prepare_care(World& w,bool protect=false,
                                 const founder_policy::Sanctuary* sanctuary=nullptr) noexcept {
    CareRequests requests{};
#ifdef PG_INFANT_CARE_PROBE
    // Accrue exactly once, then rank dependents by low health and severe need.
    // Fixed scratch, no random draw or heap allocation; ID breaks ties.
    std::array<std::uint16_t,descendant_capacity> order{};
    std::size_t count=0;
    for(std::size_t i=0;i<w.descendant_count;++i) {
        auto& c=w.descendants[i];
        if(founder_policy::protects_sanctuary_needs(w,c,sanctuary)) {
            founder_policy::apply_sanctuary_abundance(c);
            continue;
        }
        if(founder_policy::protected_child(c,w.tick)&&protect)continue;
        const auto stage=life_stage(c,w.tick);
#ifdef PG_FAMILY_PROVISIONING_PROBE
        if(stage!=LifeStage::infant&&stage!=LifeStage::child)continue;
#else
        if(stage!=LifeStage::infant)continue;
#endif
        accrue_needs(w,c);
#ifdef PG_FAMILY_PROVISIONING_PROBE
        // Mobile children can forage independently unless severely deprived.
        if(stage==LifeStage::child&&std::max(c.hunger,c.thirst)<72)continue;
#endif
        if(urgent_need(c))order[count++]=static_cast<std::uint16_t>(i);
    }
    std::sort(order.begin(),order.begin()+count,[&](auto i,auto j){
        const auto& a=w.descendants[i];const auto& b=w.descendants[j];
        if(a.health!=b.health)return a.health<b.health;
        const auto na=std::max(a.hunger,a.thirst),nb=std::max(b.hunger,b.thirst);
        if(na!=nb)return na>nb;
        return a.id<b.id;
    });
    // One primary caregiver per urgent child before assigning redundant help.
    for(std::size_t n=0;n<count;++n){
        const auto i=order[n];const auto& c=w.descendants[i];
        bool assigned=false;
        for(auto id:{c.parent1,c.parent2}){
            const auto* p=live_citizen(w,id);const auto slot=live_slot(w,id);
            if(p&&!founder_policy::protected_citizen(*p,w.tick,protect)&&distance_between(*p,c)<=1&&!requests[slot]&&
               #ifdef PG_CARE_TRIAGE_PROBE
               care_window(*p,c,1)){
#else
               p->health>=50&&p->hunger<11&&p->thirst<11){
#endif
                requests[slot]=static_cast<std::uint16_t>(i+1);
                assigned=true;break;
            }
        }
        if(!assigned)
            if(const auto* carer=local_orphan_carer(w,c,1,&requests,protect))
                requests[live_slot(w,carer->id)]=static_cast<std::uint16_t>(i+1);
    }
#else
    for(std::size_t i=0;i<w.descendant_count;++i) {
        auto& c=w.descendants[i];
        if(founder_policy::protects_sanctuary_needs(w,c,sanctuary)) {
            founder_policy::apply_sanctuary_abundance(c);
            continue;
        }
        if(founder_policy::protected_child(c,w.tick)&&protect)continue;
        if(life_stage(c,w.tick)!=LifeStage::infant) continue;
        accrue_needs(w,c);
        if(!urgent_need(c)) continue;
        for(auto id:{c.parent1,c.parent2}) {
            const auto* p=live_citizen(w,id);
            const auto slot=live_slot(w,id);
            if(p&&!founder_policy::protected_citizen(*p,w.tick,protect)&&distance_between(*p,c)<=1&&!requests[slot]
#ifdef PG_INFANT_CARE_PROBE
               // A parent who cannot act this tick must not block other care.
               &&p->health>=50&&p->hunger<11&&p->thirst<11
#endif
              )
                requests[slot]=static_cast<std::uint16_t>(i+1);
        }
    }
    // Biological dependents reserve their parents first. Orphans compete only
    // for remaining local adult actions, in ascending infant ID order.
    for(std::size_t i=0;i<w.descendant_count;++i) {
        const auto& c=w.descendants[i];
        if(founder_policy::protected_child(c,w.tick)&&protect)continue;
        if(life_stage(c,w.tick)!=LifeStage::infant||!urgent_need(c)) continue;
#ifdef PG_INFANT_CARE_PROBE
        // Community help is temporary, not adoption. If neither parent is
        // assigned, admit a willing available nearby adult, even if parents live.
        const auto a=live_slot(w,c.parent1),b=live_slot(w,c.parent2);
        if((a<live_capacity&&requests[a]==i+1)||(b<live_capacity&&requests[b]==i+1))continue;
#else
        if(live_citizen(w,c.parent1)||live_citizen(w,c.parent2))continue;
#endif
        if(const auto* carer=local_orphan_carer(w,c,1,&requests,protect))
            requests[live_slot(w,carer->id)]=static_cast<std::uint16_t>(i+1);
    }
#endif
    return requests;
}
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
namespace guardianship_evidence {
struct Receipt {
    std::uint64_t tick{},child{},previous{},guardian{};
    Action care{};
};
inline constexpr unsigned version=1;
inline void* context{};
inline void (*sink)(void*,const Receipt&) noexcept{};
}
#endif
template<class Food=NoReserveFood>
inline bool give_care(World& w,Citizen& parent,Citizen* child,const Food& reserve={}) noexcept {
    if(!child||child->action!=Action::idle||!urgent_need(*child)||
#ifdef PG_CARE_TRIAGE_PROBE
       !care_window(parent,*child)||
#else
       urgent_need(parent)||parent.health<50||
#endif
       distance_between(parent,*child)>1) return false;
    const bool water=priority::water_first(*child);
    if(!consume_with_reserve(w,*child,parent,water,reserve)) {
#ifdef PG_INFANT_CARE_PROBE
        // If the primary resource is absent, meet the other urgent need.
        if((water?child->hunger:child->thirst)<12||
           !consume_with_reserve(w,*child,parent,!water,reserve))return false;
#else
        return false;
#endif
    }
    parent.action=Action::care;
#ifdef PG_PARENTAL_DEVELOPMENT_PROBE
    // Credit only a paid food transaction for a developing dependent.
    // Adoptive/community caregivers can provide the same real support.
    if(child->action==Action::eat&&life_stage(*child,w.tick)<LifeStage::adult&&
       child->childhood_meals<4096)++child->childhood_meals;
#endif
    // Only an actual successful care transaction establishes guardianship.
    if(life_stage(*child,w.tick)==LifeStage::infant&&
       !live_citizen(w,child->parent1)&&!live_citizen(w,child->parent2)&&
       !live_citizen(w,child->guardian_id)) {
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
        const auto previous=child->guardian_id;
#endif
        child->guardian_id=parent.id;
        child->guardian_since_tick=w.tick;
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
        if(guardianship_evidence::sink)
            guardianship_evidence::sink(guardianship_evidence::context,
                {w.tick,child->id,previous,parent.id,child->action});
#endif
    }
    return true;
}
inline void follow_parent(World& w,Citizen& child) noexcept {
    if(child.action!=Action::idle) return;
    const auto* a=live_citizen(w,child.parent1);
    const auto* b=live_citizen(w,child.parent2);
    const auto* p=!a?b:!b?a:distance_between(child,*a)<=distance_between(child,*b)?a:b;
    // Follow a known local guardian even when they cannot offer care now.
    if(!p) {
        const auto* guardian=live_citizen(w,child.guardian_id);
        p=guardian&&distance_between(child,*guardian)<=4?guardian:local_orphan_carer(w,child,4);
    }
    if(!p||!distance_between(child,*p)) return;
    // Dependent transport abstraction; no RNG or independent resource search.
    move_toward(w,child,p->x,p->y);
}
} // namespace genesis
