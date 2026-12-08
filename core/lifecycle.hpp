#pragma once
#include "population.hpp"
#include "parental_health.hpp"
#include "parent_tiles.hpp"
#include "garden_birth_traits.hpp"
#ifdef PG_LAB_PERSONALITY_PARENTHOOD_EXPERIMENT
#include "personality_parenthood.hpp"
#endif
#ifdef PG_MORTAL_APTITUDE_PROBE
#include "pixel_aptitude.hpp"
#endif
#ifdef PG_REPRODUCTIVE_DRIVE_PROBE
#include "reproductive_drive.hpp"
#endif
#ifdef PG_AGE_FERTILITY_LAB_PROBE
#if !defined(PG_DISPOSABLE_SCALE_PROBE) || defined(ARDUINO) || defined(ESP_PLATFORM) || defined(PG_ELECROW_GENESIS_TRIAL)
#error "Age fertility requires an isolated disposable host profile"
#endif
#include "citizen_fertility.hpp"
#endif
#ifdef PG_ANNUAL_FAMILY_PROBE
#include "annual_family.hpp"
#endif
#include <algorithm>
#include <cstdlib>

namespace genesis {
inline bool eligible_parent(const Citizen& c,std::uint64_t tick) noexcept {
 #ifdef PG_LAB_FAMILY_WINDOW_EXPERIMENT
    if(c.id>=3)return life_stage(c,tick)==LifeStage::adult&&
        c.health>=family_rules::minimum_health&&c.hunger<=family_rules::maximum_need&&
        c.thirst<=family_rules::maximum_need;
#endif
    return life_stage(c,tick)==LifeStage::adult&&c.health>=50&&c.hunger<=24&&c.thirst<=24;
}
inline const Citizen& active_at(const World& w,std::size_t i) noexcept {
    return i<2?w.founders[i]:w.descendants[i-2];
}
#ifdef PG_AGE_FERTILITY_LAB_PROBE
inline bool age_allows_conception(const World& w,const Citizen& a,const Citizen& b) noexcept {
    const auto multiplier=age_fertility::pair(
        age_fertility::for_citizen(a,w.tick),age_fertility::for_citizen(b,w.tick));
    return age_fertility::passes(w.seed,w.tick,a.id,b.id,multiplier);
}
#endif
// Default admission preserves legacy replay. New rules can restrict parents.
struct LegacyParentAdmission {
    bool operator()(const Citizen&) const noexcept {return true;}
};
template<class Admission=LegacyParentAdmission>
inline void attempt_conception(World& w,const Admission& admit={}) noexcept {
#ifdef PG_ANNUAL_FAMILY_PROBE
    annual_family::attempt(w,admit,eligible_parent);
#else
    if(w.tick%600) return;
#ifdef PG_REPRODUCTIVE_DRIVE_PROBE
    if(w.tick) reproductive_drive::advance(w);
#endif
    if(w.pregnancy_count>=std::numeric_limits<std::uint64_t>::max()-w.next_citizen_id||
       w.pregnancy_count>=pregnancy_capacity||
       w.descendant_count+w.pregnancy_count>=descendant_capacity||
       w.descendant_count+w.archive_count+w.pregnancy_count>=history_capacity||
       w.tick>std::numeric_limits<std::uint64_t>::max()-gestation_ticks) return;
    // Parents cannot participate in two simultaneous gestations.
    std::array<bool,live_capacity> busy{};
    for(std::size_t i=0;i<w.pregnancy_count;++i) {
        const auto& p=w.pregnancies[i];
        const auto a=live_slot(w,p.parent1),b=live_slot(w,p.parent2);
        if(a==live_capacity||b==live_capacity) return;
        busy[a]=busy[b]=true;
    }
    // Keep exact reservoir order and draws; only skip ineligible/distant slots.
    detail::ParentTiles index{};
    const auto n=w.descendant_count+2;
    for(std::size_t i=0;i<n;++i) {
        const auto& c=active_at(w,i);
        if(!busy[i]&&admit(c)&&eligible_parent(c,w.tick)
#ifdef PG_REPRODUCTIVE_DRIVE_PROBE
           &&reproductive_drive::viable(w,c)
#endif
          ) index.add(c,i);
        else busy[i]=true; // Reuse scratch as an eligibility mask.
    }
    index.sort();
    std::uint32_t count=0,roll{};
    std::size_t first=0,second=0;
    for(std::size_t i=0;i<n;++i) {
        if(busy[i]||i==1) continue;
        index.later_neighbors(active_at(w,i),i,[&](std::size_t j) noexcept {
            ++count;
            if(count==1||(w.streams[reproduction].bounded(count,roll)&&roll==0)) {
                first=i;second=j;
            }
        });
    }
#ifdef PG_REPRODUCTIVE_DRIVE_PROBE
    if(count&&w.streams[reproduction].bounded(100,roll)&&
       roll<reproductive_drive::chance(active_at(w,first),active_at(w,second))
#ifdef PG_AGE_FERTILITY_LAB_PROBE
       &&age_allows_conception(w,active_at(w,first),active_at(w,second))
#endif
       ) {
        auto& a=first<2?w.founders[first]:w.descendants[first-2];
        auto& b=second<2?w.founders[second]:w.descendants[second-2];
        w.pregnancies[w.pregnancy_count++]={a.id,b.id,w.tick+gestation_ticks};
        reproductive_drive::conceived(a);reproductive_drive::conceived(b);
    }
#else
    if(count&&w.streams[reproduction].bounded(4,roll)&&roll==0
#ifdef PG_AGE_FERTILITY_LAB_PROBE
       &&age_allows_conception(w,active_at(w,first),active_at(w,second))
#endif
       )
        w.pregnancies[w.pregnancy_count++]={active_at(w,first).id,active_at(w,second).id,
                                           w.tick+gestation_ticks};
#endif
#endif // PG_ANNUAL_FAMILY_PROBE
}
// Explicit opt-in preserves legacy replay and checkpoint behavior.
inline void deliver(World& w,Citizen& a,Citizen& b,bool garden_birth=false) noexcept {
    const bool independent=garden_birth&&a.id==1&&b.id==2;
    // Parents are read from existing slots; fixed array never reallocates.
    auto& child=w.descendants[w.descendant_count++];
    child=Citizen{};
    child.id=w.next_citizen_id++;
    child.parent1=a.id;child.parent2=b.id;child.birth_tick=w.tick;
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    child.combat_inclination=independent?military::natal(w.seed,child.id):
        military::inherit(w.seed,child.id,a.combat_inclination,b.combat_inclination);
#endif
#ifdef PG_INHERITED_ENDURANCE_PROBE
    child.endurance=capability::inherited_endurance(w.seed,child.id,a.endurance,b.endurance);
#endif
#ifdef PG_INHERITED_PERCEPTION_PROBE
    child.perception=capability::inherited_score(w.seed,child.id,a.perception,b.perception,capability::perception_domain);
#endif
#ifdef PG_INHERITED_CONSTITUTION_PROBE
    child.constitution=capability::inherited_score(w.seed,child.id,a.constitution,b.constitution,capability::constitution_domain);
#endif
#ifdef PG_INHERITED_STRENGTH_PROBE
    child.strength=capability::inherited_score(w.seed,child.id,a.strength,b.strength,capability::strength_domain);
#endif
#ifdef PG_INHERITED_INTELLIGENCE_PROBE
    child.intelligence=capability::inherited_score(w.seed,child.id,a.intelligence,b.intelligence,capability::intelligence_domain);
#endif
#ifdef PG_PARENTAL_DEVELOPMENT_PROBE
    child.parental_aptitude={{
        capability::parental_aptitude(a.endurance,b.endurance),
        capability::parental_aptitude(a.perception,b.perception),
        capability::parental_aptitude(a.constitution,b.constitution),
        capability::parental_aptitude(a.strength,b.strength),
        capability::parental_aptitude(a.intelligence,b.intelligence)}};
#endif
    child.x=a.x;child.y=a.y;
    for(std::size_t i=0;i<child.personality.size();++i) {
        std::uint32_t roll{};
        w.streams[reproduction].bounded(21,roll);
#ifdef PG_LAB_PERSONALITY_DEVELOPMENT_EXPERIMENT
        // Acquired preferences influence behavior, not biological inheritance.
        const auto& natal_a=a.id>=3?a.birth_personality:a.personality;
        const auto& natal_b=b.id>=3?b.birth_personality:b.personality;
        const int mean=(natal_a[i]+natal_b[i])/2;
#else
        const int mean=(a.personality[i]+b.personality[i])/2;
#endif
        child.personality[i]=static_cast<std::uint8_t>(std::clamp(mean+static_cast<int>(roll)-10,0,100));
    }
    if(independent) {
        for(std::size_t i=0;i<child.personality.size();++i)
            child.personality[i]=garden::birth_personality(w.seed,child.id,static_cast<unsigned>(i));
#ifdef PG_INHERITED_ENDURANCE_PROBE
        child.endurance=garden::birth_attribute(w.seed,child.id,capability::endurance_domain);
#endif
#ifdef PG_INHERITED_PERCEPTION_PROBE
        child.perception=garden::birth_attribute(w.seed,child.id,capability::perception_domain);
#endif
#ifdef PG_INHERITED_CONSTITUTION_PROBE
        child.constitution=garden::birth_attribute(w.seed,child.id,capability::constitution_domain);
#endif
#ifdef PG_INHERITED_STRENGTH_PROBE
        child.strength=garden::birth_attribute(w.seed,child.id,capability::strength_domain);
#endif
#ifdef PG_INHERITED_INTELLIGENCE_PROBE
        child.intelligence=garden::birth_attribute(w.seed,child.id,capability::intelligence_domain);
#endif
#ifdef PG_PARENTAL_DEVELOPMENT_PROBE
        child.parental_aptitude={};
#endif
    }
#ifdef PG_LAB_PERSONALITY_DEVELOPMENT_EXPERIMENT
    child.birth_personality=child.personality;
#endif
    std::uint32_t roll{};
    w.streams[reproduction].bounded(21,roll);
    child.lifespan_years=static_cast<std::uint8_t>(60+roll);
    if(independent) {
        // Protected Garden delivery does not use Watcher biology.
        for(std::size_t i=0;i<child.diseases.size();++i)
            child.diseases[i].resistance=garden::birth_personality(
                w.seed,child.id,100u+static_cast<unsigned>(i));
    } else {
        inherit_resistance(w,child,a,b);
        apply_birth_health(w,child,a,b);
        // Child outcome uses pre-injury parental health.
        apply_parental_health(w,a,b);
    }
    if(child.birth_outcome==BirthOutcome::fatal) {
        archive_death(w,child,DeathCause::childbirth);
        child=Citizen{};
        --w.descendant_count;
    }
#ifdef PG_LAB_PERSONALITY_PARENTHOOD_EXPERIMENT
    else personality_development::parenthood::delivery(w,child,a,b);
#endif
}
#ifdef PG_MORTAL_APTITUDE_PROBE
// Initial adult inclination only, not a profession restriction or an
// executed job. Keep the existing purpose vocabulary until real jobs exist.
inline Purpose adult_inclination(const Citizen& c,std::uint64_t seed) noexcept {
    if(c.id<3)return choose_purpose(c);
    aptitude::Weights choices{};
    choices[aptitude::gather]=1u+c.personality[2];
    choices[aptitude::build]=1u+c.personality[1];
    choices[aptitude::research]=1u+c.personality[0];
    const auto scores=aptitude::bias(aptitude::mortal_roll(seed,c.id),choices);
    // Independent deterministic draw avoids perturbing survival RNG.
    Rng rng{seed^c.id^UINT64_C(0x505552504f534531)};
    std::uint32_t n{};
    rng.bounded(unsigned(scores[aptitude::gather])+scores[aptitude::build]+scores[aptitude::research],n);
    if(n<scores[aptitude::gather])return Purpose::gatherer;
    n-=scores[aptitude::gather];
    return n<scores[aptitude::build]?Purpose::builder:Purpose::inventor;
}
#endif
template<class Admission=LegacyParentAdmission>
inline void update_lifecycle(World& w,const Admission& admit={},bool garden_birth=false) noexcept {
    for(std::size_t i=0;i<w.descendant_count;++i) {
        auto& c=w.descendants[i];
        if(c.purpose==Purpose::none&&life_stage(c,w.tick)>=LifeStage::adult)
#ifdef PG_MORTAL_APTITUDE_PROBE
            c.purpose=adult_inclination(c,w.seed);
#else
            c.purpose=choose_purpose(c);
#endif
    }
    // Preserve due-tick order while resolving births/losses after mortality.
    std::size_t write=0;
    bool resolved=false,delivered=false;
    for(std::size_t i=0;i<w.pregnancy_count;++i) {
        const auto p=w.pregnancies[i];
        const auto sa=live_slot(w,p.parent1),sb=live_slot(w,p.parent2);
        if(sa==live_capacity||sb==live_capacity) {
            if(w.lost_gestations<std::numeric_limits<std::uint64_t>::max()) ++w.lost_gestations;
            resolved=true;
        } else if(w.tick==p.due_tick) {
            auto& a=sa<2?w.founders[sa]:w.descendants[sa-2];
            auto& b=sb<2?w.founders[sb]:w.descendants[sb-2];
            deliver(w,a,b,garden_birth);
            delivered=true;resolved=true;
        } else {
            w.pregnancies[write++]=p;
        }
    }
    for(std::size_t i=write;i<w.pregnancy_count;++i) w.pregnancies[i]={};
    w.pregnancy_count=write;
    if(delivered) retire_parental_deaths(w);
#ifdef PG_ANNUAL_FAMILY_PROBE
    // Delivery elsewhere must not erase another adult's annual opportunity.
    if(!resolved||w.tick%600==0)attempt_conception(w,admit);
#else
    // Preserve the legacy world-wide opportunity in existing device profiles.
    if(!resolved) attempt_conception(w,admit);
#endif
}
} // namespace genesis
