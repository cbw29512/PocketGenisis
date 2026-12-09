#pragma once
#if !defined(PG_LAB_WILDLIFE_FATALITY_EXPERIMENT) || !defined(PG_GARDEN_SANCTUARY_PROBE)
#error "Predator pilot requires the isolated fatality and Garden host profile"
#endif
#include "human_wildlife_encounter.hpp"
#include "predator_encounter.hpp"
#include "wildlife_fatality_owner.hpp"
#include "personality_policy.hpp"
#include "event_magnitude.hpp"
#ifdef PG_LAB_RECOVERY_RUNTIME_EXPERIMENT
#include "injury_runtime.hpp"
#endif

namespace genesis::hazards::runtime {
namespace encounter=wildlife::human_encounter;
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
inline constexpr unsigned version=2;
#else
inline constexpr unsigned version=1;
#endif
inline constexpr unsigned interval=600,slots=ticks_per_year/interval;
static_assert(slots&&ticks_per_year%interval==0);
inline constexpr unsigned no_roll=1000, no_ticket=65535, no_category=100;
inline constexpr unsigned attack_bp=5000,escape_base_bp=2500,escape_per_affinity_bp=50;
inline constexpr std::uint64_t domain=UINT64_C(0x5052454452554e31);
struct Receipt {
    std::uint64_t tick{},pixel{},event{};
    unsigned x{},y{},health_before{},health_after{},risk{};
    std::array<std::uint16_t,wildlife::species_count> animals{};
    unsigned gate{},winning{},ticket{no_ticket},category{no_category};
    unsigned species{wildlife::species_count},encounter_kind{};
    unsigned attack{no_roll},escape{no_roll},damage{no_roll};
    unsigned attack_threshold_bp{},escape_threshold_bp{},applied_damage{},outcome{};
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    unsigned severity_roll{},detail_roll{};
#endif
    unsigned severity() const noexcept {return injury::severity_from_damage(damage,applied_damage);}
};
using Sink=bool(*)(void*,const Receipt&) noexcept;
inline Sink sink=nullptr;
inline void* context=nullptr;
inline bool due(std::uint64_t tick) noexcept {return tick&&tick%interval==0;}
inline bool scheduled(std::uint64_t seed,std::uint64_t id,std::uint64_t tick) noexcept {
    if(id<3||!due(tick))return false;
    const auto year=(tick-1)/ticks_per_year;
    // Separate deterministic schedule; no shared simulation stream is touched.
    return (tick-1)%ticks_per_year/interval==(seed%slots+id%slots+year%slots+17)%slots;
}
inline Rng event_rng(std::uint64_t seed,std::uint64_t id,std::uint64_t tick) noexcept {
    Rng a{seed^domain};Rng b{a.next()^id};return {b.next()^tick};
}
inline unsigned draw(Rng& rng,unsigned faces) noexcept {
    std::uint32_t value{};rng.bounded(faces,value);return value;
}
inline Policy policy(wildlife::Species species,unsigned risk) noexcept {
    // Provisional fictional conditional threat response, not a historical rate.
    // Risk tolerance influences escape once, through the existing retreat affinity.
    return {attack_bp,escape_base_bp+escape_per_affinity_bp*(100-risk),
        species==wildlife::bear?20u:10u,species==wildlife::bear?100u:60u};
}
inline Receipt resolve(const Citizen& c,const wildlife::WildlifeTile& tile,
                       std::uint64_t tick,std::uint64_t event,Rng& rng) noexcept {
    Receipt r{};r.tick=tick;r.pixel=c.id;r.event=event;r.x=c.x;r.y=c.y;
    r.health_before=r.health_after=c.health;r.risk=c.personality[personality_policy::risk_tolerance];
    r.animals=tile.count;
    const encounter::Exposure e{encounter::Scope::wilderness,tile.count,true};
    const auto p=encounter::opportunity(e);r.winning=p.winning_faces;
    if(!p.valid||!p.winning_faces)return r;
    r.gate=draw(rng,1000);
    if(r.gate>=r.winning){r.encounter_kind=unsigned(encounter::Outcome::none);return r;}
    r.ticket=draw(rng,p.total_animals);r.category=draw(rng,100);
    const auto seen=encounter::resolve(e,r.gate,r.ticket,r.category);
    r.species=unsigned(seen.species);r.encounter_kind=unsigned(seen.outcome);
    if(seen.outcome!=encounter::Outcome::threat||
       (seen.species!=wildlife::wolf&&seen.species!=wildlife::bear))return r;
    // The old shared predator resolver accepts a 10,000-face coordinate.
    // Map actual D1000 faces onto it without adding any finer randomness.
    r.attack=draw(rng,1000);r.escape=draw(rng,1000);
    const auto rules=policy(seen.species,r.risk);
    const Exposure target{seen.species==wildlife::bear?Predator::bear:Predator::wolf,
        tile.count[seen.species],true,false,false,c.health,100,100};
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    // Pure preflight: resolve the same attack/escape without committing
    // damage or consuming a magnitude die. Only a landed hit gets D10+D100.
    const auto preflight=hazards::resolve(target,rules,{r.attack*10,r.escape*10,0});
    const auto magnitude=event_magnitude::damage(rng,
        preflight.outcome==Outcome::injured||preflight.outcome==Outcome::fatal);
    r.severity_roll=magnitude.severity;r.detail_roll=magnitude.detail;
    r.damage=magnitude.coordinate();
    const auto result=magnitude.valid()?hazards::resolve(target,rules,
        {r.attack*10,r.escape*10,r.damage*10}):preflight;
#else
    r.damage=draw(rng,1000);
    const auto result=hazards::resolve(target,rules,{r.attack*10,r.escape*10,r.damage*10});
#endif
    r.attack_threshold_bp=result.attack_bp;r.escape_threshold_bp=rules.escape_bp;
    r.applied_damage=result.damage;r.health_after=result.health_after;r.outcome=unsigned(result.outcome);
    return r;
}
struct Wilderness {
    const wildlife::Wildlife& wild;
    const founder_policy::Sanctuary* sanctuary{};
#ifdef PG_LAB_RECOVERY_RUNTIME_EXPERIMENT
    injury::runtime::Registry* wounds{};
#endif
    bool due(const World& w) const noexcept {return runtime::due(w.tick);}
    template<class Admit=hazard_death::NoRawWoundAdmission>
    bool operator()(World& w,hazard_death::WildlifeFatalities& fatalities,
                    bool protect_watchers,const Admit& admit={}) const noexcept {
        if(!due(w))return true;
        if(w.descendant_count>w.descendants.size())return false;
        // Low-half event IDs are unique by tick and stable pre-compaction slot.
        if(w.tick>((UINT64_C(1)<<63)-1-descendant_capacity)/descendant_capacity)return false;
        for(std::size_t i=0;i<w.descendant_count;++i){
            const auto& c=w.descendants[i];
            if(!c.health||!scheduled(w.seed,c.id,w.tick)||c.x>=width||c.y>=height||
               founder_policy::protected_citizen(c,w.tick,protect_watchers)||
               (sanctuary&&founder_policy::contains(*sanctuary,c.x,c.y)))continue;
            const auto index=std::size_t(c.y)*width+c.x;
            // Developed land is excluded, not presumed to have a qualified
            // protected-settlement incursion mechanic.
            if(wild.developed[index])continue;
            const auto& tile=wild.tiles[index];
            const auto p=encounter::opportunity({encounter::Scope::wilderness,tile.count,true});
            if(!p.valid)return false;
            if(!p.winning_faces)continue;
            if(!personality_policy::valid(c.personality))return false;
            const auto event=w.tick*descendant_capacity+i+1;
            auto rng=event_rng(w.seed,c.id,w.tick);
            const auto r=resolve(c,tile,w.tick,event,rng);
            if(!sink||!sink(context,r))return false; // Reserve evidence before mutation.
            if(r.applied_damage&&!fatalities.apply(w,i,event,injury::Source::wildlife,
                r.applied_damage,protect_watchers,sanctuary,
                [&](const World& world,const Citizen& patient,std::uint64_t id,
                    const injury::Receipt& hit) noexcept {
                    #ifdef PG_LAB_RECOVERY_RUNTIME_EXPERIMENT
                    if(wounds)return injury::runtime::Admit{*wounds}(world,patient,id,hit,r.damage);
                    #endif
                    return admit(world,patient,id,hit,r.damage);
                }))
                return false;
            if(w.descendants[i].health!=r.health_after)return false;
        }
        return true;
    }
};
}
