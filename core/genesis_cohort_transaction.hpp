#pragma once
#include "genesis_cohort.hpp"
#include "population.hpp"
#include <type_traits>

#ifndef PG_LAB_GENESIS_ORIGIN_EXPERIMENT
#error "Genesis creation requires the versioned origin profile"
#endif

namespace genesis::genesis_cohort {
enum class CommitStatus : std::uint8_t { refused, invalid_history, evidence_refused, committed };
struct CommitResult {
    CommitStatus status{CommitStatus::refused};
    Status admission_status{Status::invalid};
    std::uint64_t generation_id{};
};

// The trusted caller owns a closed lifecycle boundary. Validation may
// consult external history, but must report errors without throwing.
// Reserve must accept the ENTIRE batch or leave its own state unchanged.
// No observer, disk I/O or fallible operation is allowed after reservation.
// This commits in-memory biology only; the segment/checkpoint owner must
// durably publish evidence together with state before exposing the result.
template<class Validate,class Reserve>
inline CommitResult commit(World& w,const founder_policy::Sanctuary& eden,
                           const Validate& validate,const Reserve& reserve) noexcept {
    static_assert(std::is_nothrow_invocable_r_v<bool,const Validate&,const World&>);
    static_assert(std::is_nothrow_invocable_r_v<bool,const Reserve&,const Proposal&>);
    static_assert(std::is_nothrow_copy_assignable_v<Citizen>);
    const auto batch=propose(w,eden);
    if(batch.status!=Status::ready)return {CommitStatus::refused,batch.status,0};
    if(!validate(w))return {CommitStatus::invalid_history,batch.status,0};
    // Validate generated identities before invoking the evidence owner.
    for(unsigned i=0;i<size;++i){
        const auto& c=batch.arrivals[i].citizen;
        if(c.id!=w.next_citizen_id+i||!valid_agent(c)||!valid_arrival(c,w.tick)||
           !founder_created(c)||life_stage(c,w.tick)!=LifeStage::adult||
           !c.health||!land_walkable(w,c.x,c.y)||
           founder_policy::contains(eden,c.x,c.y))
            return {CommitStatus::invalid_history,batch.status,0};
    }
    if(!reserve(batch))return {CommitStatus::evidence_refused,batch.status,0};
    // Fixed arrays and scalar assignments cannot fail. Publish the complete
    // population only after writing all slots; do not change old archives,
    // founders, resource stocks, time or any existing RNG stream.
    for(unsigned i=0;i<size;++i)w.descendants[i]=batch.arrivals[i].citizen;
    w.next_citizen_id+=size;
    w.descendant_count=size;
    return {CommitStatus::committed,batch.status,batch.generation_id};
}
}
