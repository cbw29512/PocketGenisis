#pragma once
#include "work_accident_exposure.hpp"
#include "late_hazard_mortality.hpp"
#include "event_magnitude.hpp"

namespace genesis::work_accident {
inline constexpr std::uint64_t domain=UINT64_C(0x574f524b41434331);
inline constexpr unsigned faces=1000,winning_faces=1;
// Global catastrophe now precedes the late occupational assessment in
// the unified profile. A completed task retains its physical debit/time.
inline constexpr bool earlier_death(unsigned cause) noexcept {
    return (cause>=1&&cause<=7)
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
        ||cause==11
#endif
        ;
}
#ifdef PG_LAB_COMBINED_HAZARD_EXPERIMENT
#if !defined(PG_LAB_PREDATOR_RUNTIME_EXPERIMENT) || !defined(PG_LAB_WORK_ACCIDENT_EXPERIMENT)
#error "Combined hazard profile requires both exposure owners"
#endif
// Wilderness reserves the low half. Work is late, after mortality compacts
// slots; the high-half namespace prevents same-tick event ID collisions.
inline constexpr std::uint64_t event_namespace=UINT64_C(1)<<63;
#else
inline constexpr std::uint64_t event_namespace=0;
#endif
#ifdef PG_LAB_COMBINED_CONFLICT_EXPERIMENT
inline constexpr std::uint64_t event_payload_limit=(UINT64_C(1)<<62)-2;
#else
inline constexpr std::uint64_t event_payload_limit=(UINT64_C(1)<<63)-2;
#endif
inline constexpr std::uint64_t event_id(std::uint64_t tick,std::size_t ordinal=1) noexcept {
    return event_namespace | (tick*descendant_capacity+ordinal);
}
// This is a screening coefficient per completed task, not a calibrated
// annual accident rate. Unified damage uses D10 severity plus D100 detail
// only on success, preserving the prior 1,000 equally likely coordinates.
struct Receipt {
    Exposure work{};
    std::uint64_t event{};
    unsigned roll{},damage_roll{faces},before{},after{},damage{};
    unsigned canceled_cause{}; // nonzero only for a verified earlier death
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    unsigned severity_roll{},detail_roll{};
#endif
    unsigned severity() const noexcept {return injury::severity_from_damage(damage_roll,damage);}
};
using Sink=bool(*)(void*,const Receipt&) noexcept;
inline Sink sink=nullptr;
inline void* context=nullptr;
inline Rng event_rng(std::uint64_t seed,std::uint64_t actor,std::uint64_t tick) noexcept {
    Rng a{seed^domain};Rng b{a.next()^actor};return {b.next()^tick};
}
inline Receipt propose(const World& w,const Citizen& worker,Exposure exposure,std::size_t ordinal=1) noexcept {
    Receipt result{exposure,event_id(w.tick,ordinal),0,faces,
        worker.health,worker.health,0};
    auto rng=event_rng(w.seed,worker.id,w.tick);
    std::uint32_t roll{};rng.bounded(faces,roll);result.roll=roll;
    if(roll<winning_faces){
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
        const auto magnitude=event_magnitude::damage(rng,true);
        result.severity_roll=magnitude.severity;result.detail_roll=magnitude.detail;
        result.damage_roll=magnitude.coordinate();
#else
        rng.bounded(faces,roll);result.damage_roll=roll;
#endif
        const auto injury=injury::resolve({injury::Source::accident,worker.health,
            1+result.damage_roll/10,false,false});
        result.after=injury.health_after;result.damage=injury.damage;
    }
    return result;
}
template<class Admit=hazard_death::NoRawWoundAdmission>
inline bool assess(World& w,const Exposure& e,const founder_policy::Sanctuary* sanctuary,
                   hazard_death::HazardFatalities& proof,bool& fatality,std::size_t ordinal,
                   const Admit& admit={}) noexcept {
    if(!e.actor)return false;
    if(e.tick!=w.tick||!career::work_time::tracked(e.role)||e.x>=width||e.y>=height||
       ordinal<1||ordinal>descendant_capacity||
       w.tick>(event_payload_limit-ordinal)/descendant_capacity||
       w.descendant_count>w.descendants.size()||w.archive_count>w.archive.size()||
       w.descendant_count>w.archive.size()-w.archive_count)return false;
    const auto slot=live_slot(w,e.actor);
    if(slot<2)return false;
    if(slot==live_capacity){
        // Actual paid work can precede ordinary mortality in this tick.
        // Only a verified same-tick archived worker permits cancellation.
        // Preserve the task and its resource debit; do not draw a die.
        for(std::size_t i=w.archive_count;i>0;--i){
            const auto& d=w.archive[i-1];
            if(d.death_tick!=w.tick)break;
            const auto& c=d.citizen;
            if(c.id!=e.actor)continue;
            const auto cause=unsigned(d.cause);
            if(!earlier_death(cause)||c.x!=e.x||c.y!=e.y||
               c.career_time.last_tick!=e.tick||!c.career_time.ticks[career::work_time::index(e.role)]||
               (sanctuary&&founder_policy::contains(*sanctuary,e.x,e.y)))return false;
            const Receipt canceled{e,event_id(w.tick,ordinal),faces,faces,0,0,0,cause};
            return sink&&sink(context,canceled);
        }
        return false; // missing worker is not proof of death
    }
    const auto& worker=w.descendants[slot-2];
    if(!worker.health||worker.x!=e.x||worker.y!=e.y||worker.career_time.last_tick!=e.tick||
       !worker.career_time.ticks[career::work_time::index(e.role)]||
       (sanctuary&&founder_policy::contains(*sanctuary,e.x,e.y)))return false;
    auto receipt=propose(w,worker,e,ordinal);
    // Reserve independent work evidence before the late injury transaction.
    if(!sink||!sink(context,receipt))return false;
    if(!receipt.damage)return true;
    if(!proof.apply(w,slot-2,receipt.event,injury::Source::accident,
                    receipt.damage,true,sanctuary,
                    [&](const World& world,const Citizen& patient,std::uint64_t id,
                        const injury::Receipt& hit) noexcept {
                        return admit(world,patient,id,hit,receipt.damage_roll);
                    }))return false;
    if(w.descendants[slot-2].health!=receipt.after)return false;
    if(receipt.after)return true;
    fatality=true;return true;
}
template<class Admit=hazard_death::NoRawWoundAdmission>
inline bool finish(World& w,const Pending& pending,const founder_policy::Sanctuary* sanctuary,
                   bool& fatality,const Admit& admit={}) noexcept {
    fatality=false;
    if(pending.fault)return false;
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    if(pending.work.empty())return true;
    if(pending.work.size()>descendant_capacity)return false;
    std::vector<Exposure> ordered;
    try{ordered=pending.work;}catch(...){return false;}
    std::sort(ordered.begin(),ordered.end(),[](const auto& a,const auto& b){return a.actor<b.actor;});
    for(std::size_t i=0;i<ordered.size();++i)
        if(ordered[i].actor<3||(i&&ordered[i-1].actor==ordered[i].actor)||
           ordered[i].tick!=w.tick)return false;
    hazard_death::HazardFatalities proof{};
    for(std::size_t i=0;i<ordered.size();++i)
        if(!assess(w,ordered[i],sanctuary,proof,fatality,i+1,admit))return false;
#else
    if(!pending.work.actor)return true;
    hazard_death::HazardFatalities proof{};
    if(!assess(w,pending.work,sanctuary,proof,fatality,1,admit))return false;
#endif
    // Preserve the slot map until every exposure has been assessed.
    return !fatality||hazard_death::finalize_late(w,proof);
}
}
