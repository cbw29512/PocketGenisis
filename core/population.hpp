#pragma once
#include "death_validation.hpp"
#include "genealogy.hpp"
#include <algorithm>
#ifdef PG_DEPRIVATION_CLOCK_PROBE
#include "deprivation.hpp"
#endif
#if defined(PG_INHERITED_CONSTITUTION_PROBE) && !defined(PG_DEPRIVATION_CLOCK_PROBE)
#error "Constitution requires independent deprivation clock"
#endif
#if defined(PG_INHERITED_STRENGTH_PROBE) && !defined(PG_PORTABLE_SUPPLIES_PROBE)
#error "Strength experiment requires portable supplies"
#endif
#ifdef PG_PORTABLE_SUPPLIES_PROBE
#include "portable_supplies.hpp"
#endif

#if defined(PG_PARENTAL_DEVELOPMENT_PROBE) && !(defined(PG_RPG_BIRTH_ROLL_PROBE) && defined(PG_RPG_MATURATION_PROBE) && defined(PG_INHERITED_ENDURANCE_PROBE) && defined(PG_INHERITED_PERCEPTION_PROBE) && defined(PG_INHERITED_CONSTITUTION_PROBE) && defined(PG_INHERITED_STRENGTH_PROBE) && defined(PG_INHERITED_INTELLIGENCE_PROBE))
#error "Parental development requires all five implemented RPG capabilities and maturity"
#endif
#if defined(PG_RPG_AGING_PROBE) && !defined(PG_PARENTAL_DEVELOPMENT_PROBE)
#error "Aging treatment requires the matched parental development profile"
#endif
#if defined(PG_SKILLS_PROBE) && !defined(PG_RPG_AGING_PROBE)
#error "Skill pilot requires RPG aging baseline"
#endif
namespace genesis {
inline bool valid_agent(const Citizen& c) noexcept {
    if(c.x>=width || c.y>=height || c.hunger>100 || c.thirst>100 || c.health>100 ||
#ifdef PG_FATIGUE_PROBE
       c.fatigue>100||c.rest_intent>1||
#endif
#ifdef PG_SKILLS_PROBE
       static_cast<unsigned>(c.action)>static_cast<unsigned>(Action::learn_skill)||
#elif defined(PG_BUILDING_UPKEEP_PROBE)
       static_cast<unsigned>(c.action)>static_cast<unsigned>(Action::learn_maintenance)||
#elif defined(PG_PORTABLE_SUPPLIES_PROBE)
       static_cast<unsigned>(c.action)>static_cast<unsigned>(Action::gather)||
#elif defined(PG_FATIGUE_PROBE)
       static_cast<unsigned>(c.action)>static_cast<unsigned>(Action::rest)||
#else
       static_cast<unsigned>(c.action)>static_cast<unsigned>(Action::care)||
#endif
#ifdef PG_REPRODUCTIVE_DRIVE_PROBE
       c.reproductive_drive>100||
#endif
       static_cast<unsigned>(c.birth_outcome)>static_cast<unsigned>(BirthOutcome::fatal)) return false;
#ifdef PG_MORTAL_FARMING_PROBE
    if(c.farming_lessons>7||(c.id<3&&c.farming_lessons))return false;
#endif
#ifdef PG_RESOURCE_MEMORY_PROBE
    if(c.remembered.food>std::size_t(width)*height||c.remembered.water>std::size_t(width)*height)return false;
#endif
#ifdef PG_PORTABLE_SUPPLIES_PROBE
    if(!portable::valid(c))return false;
#endif
#ifdef PG_BUILDING_UPKEEP_PROBE
    if(c.maintenance_learned>1||(c.id<=2&&c.maintenance_learned))return false;
#endif
    #ifdef PG_INHERITED_ENDURANCE_PROBE
    if(c.endurance>100)return false;
    #endif
#ifdef PG_INHERITED_PERCEPTION_PROBE
    if(c.perception>100)return false;
#endif
    #ifdef PG_DEPRIVATION_CLOCK_PROBE
    if(!deprivation::valid(c))return false;
    #endif
    #ifdef PG_INHERITED_CONSTITUTION_PROBE
    if(c.constitution>100)return false;
    #endif
#ifdef PG_INHERITED_STRENGTH_PROBE
    if(c.strength>100)return false;
#endif
#ifdef PG_INHERITED_INTELLIGENCE_PROBE
    if(c.intelligence>100)return false;
#endif
#ifdef PG_PARENTAL_DEVELOPMENT_PROBE
    if(c.childhood_meals>4096||(c.id<=2&&c.childhood_meals))return false;
    for(auto n:c.parental_aptitude)if(n<-5||n>5||(c.id<=2&&n))return false;
#endif
#ifdef PG_SKILLS_PROBE
    if(!skills::valid(c.skills))return false;
#endif
    if(!valid_diseases(c)) return false;
    for(auto trait:c.personality) if(trait>100) return false;
    return static_cast<unsigned>(c.purpose)<=static_cast<unsigned>(Purpose::inventor);
}
inline bool valid_pair(std::uint64_t a,std::uint64_t b) noexcept {
    return (a==1 && b==2) || (a>=3 && a<b);
}
inline constexpr std::size_t live_capacity=descendant_capacity+2;
// Slots are transient: valid only while the active array is not compacted.
inline std::size_t live_slot(const World& w,std::uint64_t id) noexcept {
    if(id==1||id==2) return static_cast<std::size_t>(id-1);
    // Active array is ID sorted; binary lookup avoids scanning every agent.
    std::size_t lo=0,hi=w.descendant_count;
    while(lo<hi) {
        const auto mid=lo+(hi-lo)/2;
        if(w.descendants[mid].id<id) lo=mid+1;
        else hi=mid;
    }
    return lo<w.descendant_count&&w.descendants[lo].id==id?lo+2:live_capacity;
}
inline const Citizen* live_citizen(const World& w,std::uint64_t id) noexcept {
    const auto slot=live_slot(w,id);
    if(slot==live_capacity) return nullptr;
    return slot<2?&w.founders[slot]:&w.descendants[slot-2];
}
inline bool valid_founders(const World& w) noexcept {
    for(std::size_t i=0;i<w.founders.size();++i) {
        const auto& c=w.founders[i];
        if(!valid_agent(c)||c.id!=i+1||c.parent1||c.parent2||c.birth_tick||
           c.purpose==Purpose::none||c.health==0||c.guardian_id||c.guardian_since_tick||
           c.birth_outcome!=BirthOutcome::normal) return false;
    }
    return true;
}
inline bool valid_gestations(const World& w) noexcept {
    if(w.descendant_count>descendant_capacity||w.archive_count>history_capacity) return false;
    // Each gestation reserves an active slot and a future archive identity.
    if(w.next_citizen_id<3||w.pregnancy_count>std::numeric_limits<std::uint64_t>::max()-w.next_citizen_id||
       w.pregnancy_count>pregnancy_capacity||
       w.descendant_count+w.pregnancy_count>descendant_capacity||
       w.descendant_count+w.archive_count+w.pregnancy_count>history_capacity) return false;
    // Only initialized live slots can be indexed below. Avoid clearing the
    // maximum capacity on every tick when the actual population is small.
    std::array<bool,live_capacity> participating;
    std::fill_n(participating.begin(),w.descendant_count+2,false);
    std::uint64_t previous_due=0;
    for(std::size_t i=0;i<w.pregnancy_count;++i) {
        const auto& p=w.pregnancies[i];
#ifdef PG_REALISTIC_GESTATION_PROBE
        // A calibrated pregnancy has a real, reconstructible conception tick.
        if(p.due_tick<gestation_ticks||(p.due_tick-gestation_ticks)%600)return false;
#endif
        if(!valid_pair(p.parent1,p.parent2)||p.due_tick<=w.tick||
           p.due_tick-w.tick>gestation_ticks||p.due_tick<previous_due) return false;
        // Reuse the resolved slots instead of performing both binary searches twice.
        const auto sa=live_slot(w,p.parent1),sb=live_slot(w,p.parent2);
        if(sa==live_capacity||sb==live_capacity) return false;
        const auto& a=sa<2?w.founders[sa]:w.descendants[sa-2];
        const auto& b=sb<2?w.founders[sb]:w.descendants[sb-2];
        if(life_stage(a,w.tick)<LifeStage::adult||life_stage(b,w.tick)<LifeStage::adult) return false;
        if(participating[sa]||participating[sb]) return false;
        participating[sa]=participating[sb]=true;
        previous_due=p.due_tick;
    }
    for(std::size_t i=w.pregnancy_count;i<pregnancy_capacity;++i) {
        const auto& p=w.pregnancies[i];
        if(p.parent1||p.parent2||p.due_tick) return false;
    }
    return true;
}
namespace detail {
// A verified index uses zero for absent, a 1-based live slot, or an archived slot.
inline constexpr std::uint16_t archived_identity=0x8000;
using PopulationIndex=std::array<std::uint16_t,history_capacity>;
inline bool valid_population_indexed(const World& w,PopulationIndex& index) noexcept {
    if(w.descendant_count>descendant_capacity || w.archive_count>history_capacity ||
       w.descendant_count+w.archive_count>history_capacity ||
       w.next_citizen_id!=w.descendant_count+w.archive_count+3) return false;
    // Every access is bounded by next_citizen_id, checked against the
    // combined record count above. Clear only that reachable prefix.
    // The remaining scratch is never read; preserve all genealogy checks.
    constexpr auto archived=archived_identity;
    std::fill_n(index.begin(),w.descendant_count+w.archive_count,std::uint16_t{0});
    auto identity=[&](const Citizen& c,std::uint16_t entry) {
        if(c.id<3||c.id>=w.next_citizen_id||!valid_pair(c.parent1,c.parent2)||
           c.parent2>=c.id||c.birth_tick==0||c.birth_tick>w.tick||
           c.lifespan_years<60||c.lifespan_years>80||!valid_agent(c)) return false;
        auto& slot=index[static_cast<std::size_t>(c.id-3)];
        if(slot) return false;
        slot=entry; return true;
    };
    if(!valid_founders(w)) return false;
    std::uint64_t last_id=2;
    for(std::size_t i=0;i<w.descendant_count;++i) {
        const auto& c=w.descendants[i];
        if(!identity(c,static_cast<std::uint16_t>(i+1))||c.id<=last_id||c.health==0||
           c.birth_outcome==BirthOutcome::fatal) return false;
        if(life_stage(c,w.tick)<LifeStage::adult && c.purpose!=Purpose::none) return false;
        last_id=c.id;
    }
    for(std::size_t i=0;i<w.archive_count;++i) {
        const auto& d=w.archive[i]; const auto& c=d.citizen;
        if(!identity(c,static_cast<std::uint16_t>(archived|(i+1)))||
           d.death_tick>w.tick||!valid_death_outcome(d)) return false;
        if(i) {
            const auto& previous=w.archive[i-1];
            if(d.death_tick<previous.death_tick ||
               (d.death_tick==previous.death_tick&&c.id<=previous.citizen.id)) return false;
        }
    }
    auto lookup=[&](std::uint64_t id) noexcept -> PersonRecord {
        if(id<3||id>=w.next_citizen_id) return {};
        const auto entry=index[static_cast<std::size_t>(id-3)];
        if(!entry) return {};
        const auto pos=static_cast<std::size_t>((entry&~archived)-1);
        if(entry&archived) return {&w.archive[pos].citizen,true,w.archive[pos].death_tick};
        return {&w.descendants[pos],false,0};
    };
    for(std::size_t i=0;i<w.descendant_count;++i)
        if(!valid_genealogy(w.descendants[i],w.tick,w.next_citizen_id,lookup)) return false;
    for(std::size_t i=0;i<w.archive_count;++i)
        if(!valid_genealogy(w.archive[i].citizen,w.archive[i].death_tick,w.next_citizen_id,lookup)) return false;
    return valid_gestations(w);
}
} // namespace detail

// Public validator remains strict for untrusted worlds and checkpoint admission.
inline bool valid_population(const World& w) noexcept {
    detail::PopulationIndex index;
    return detail::valid_population_indexed(w,index);
}

} // namespace genesis
