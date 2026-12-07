#pragma once
#include "work_accident_exposure.hpp"
#include "mortality.hpp"
#include "population.hpp"

namespace genesis::work_accident {
inline constexpr std::uint64_t domain=UINT64_C(0x574f524b41434331);
inline constexpr unsigned faces=1000,winning_faces=1;
// This is a screening coefficient per completed task, not a calibrated
// annual accident rate. Damage is a separate actual D1000 roll on success.
struct Receipt {
    Exposure work{};
    std::uint64_t event{};
    unsigned roll{},damage_roll{faces},before{},after{},damage{};
};
using Sink=bool(*)(void*,const Receipt&) noexcept;
inline Sink sink=nullptr;
inline void* context=nullptr;
inline Rng event_rng(std::uint64_t seed,std::uint64_t actor,std::uint64_t tick) noexcept {
    Rng a{seed^domain};Rng b{a.next()^actor};return {b.next()^tick};
}
inline Receipt propose(const World& w,const Citizen& worker,Exposure exposure) noexcept {
    Receipt result{exposure,w.tick*descendant_capacity+1,0,faces,
        worker.health,worker.health,0};
    auto rng=event_rng(w.seed,worker.id,w.tick);
    std::uint32_t roll{};rng.bounded(faces,roll);result.roll=roll;
    if(roll<winning_faces){
        rng.bounded(faces,roll);result.damage_roll=roll;
        const auto injury=injury::resolve({injury::Source::accident,worker.health,
            1+roll/10,false,false});
        result.after=injury.health_after;result.damage=injury.damage;
    }
    return result;
}
// Only cancel lost gestations. Do NOT call update_lifecycle again, since
// that would grant another birth or conception opportunity this tick.
inline void cancel_lost_gestations(World& w) noexcept {
    std::size_t write=0;
    for(std::size_t i=0;i<w.pregnancy_count;++i){
        const auto p=w.pregnancies[i];
        if(!live_citizen(w,p.parent1)||!live_citizen(w,p.parent2)){
            if(w.lost_gestations<UINT64_MAX)++w.lost_gestations;
        }else w.pregnancies[write++]=p;
    }
    for(auto i=write;i<w.pregnancy_count;++i)w.pregnancies[i]={};
    w.pregnancy_count=write;
}
inline bool finish(World& w,const Pending& pending,const founder_policy::Sanctuary* sanctuary,
                   bool& fatality) noexcept {
    fatality=false;
    if(pending.fault)return false;
    const auto& e=pending.work;
    if(!e.actor)return true;
    if(e.tick!=w.tick||e.role<4||e.role>8||e.x>=width||e.y>=height||
       w.tick>((UINT64_C(1)<<63)-1)/descendant_capacity||
       w.descendant_count>w.descendants.size()||w.archive_count>w.archive.size()||
       w.descendant_count>w.archive.size()-w.archive_count)return false;
    const auto slot=live_slot(w,e.actor);
    if(slot<2||slot==live_capacity)return false;
    const auto& worker=w.descendants[slot-2];
    if(!worker.health||worker.x!=e.x||worker.y!=e.y||worker.career_time.last_tick!=e.tick||
       !worker.career_time.ticks[e.role-4]||
       (sanctuary&&founder_policy::contains(*sanctuary,e.x,e.y)))return false;
    auto receipt=propose(w,worker,e);
    // Source namespace is separate from the wilderness pilot. In this
    // experimental profile combined scheduling is deliberately prohibited.
    if(!sink||!sink(context,receipt))return false;
    if(!receipt.damage)return true;
    hazard_death::HazardFatalities proof{};
    if(!proof.apply(w,slot-2,receipt.event,injury::Source::accident,
                    receipt.damage,true,sanctuary))return false;
    if(w.descendants[slot-2].health!=receipt.after)return false;
    if(receipt.after)return true;
    if(!update_mortality(w,NoRecoveryBonus{},ExistingOldAge{},true,nullptr,&proof,true))
        return false;
    cancel_lost_gestations(w);fatality=true;return true;
}
}
