#pragma once
#include "../core/local_conflict_peace_preflight.hpp"
#include <array>
#include <stdexcept>

namespace genesis::local_conflict::test {
// Uses the existing physically staged source, real eligible adults, and
// source-derived receipt. Does not invent a chance or a second encounter.
inline void verify_precommit(World& w,const EncounterReceipt& valid_row) {
    const auto check=[](bool value,const char* reason){
        if(!value)throw std::runtime_error(reason);
    };
    const auto* mover=live_citizen(w,valid_row.peace.mover);
    const auto source=std::size_t(valid_row.pair.y)*width+valid_row.pair.x;
    check(mover&&valid_row.peace.food_recipient&&
          peaceful_precommit_ready(w,&valid_row,1,valid_row.policy),
          "real negotiated food handoff rejected by precommit");
    auto corrupted=valid_row;
    corrupted.peace.kind=Peace::none;
    check(!peaceful_precommit_ready(w,&corrupted,1,valid_row.policy),
          "a forged no-action receipt suppressed a real peaceful move");
    corrupted=valid_row;
    --corrupted.tick;
    check(!peaceful_precommit_ready(w,&corrupted,1,valid_row.policy),
          "a stale encounter tick authorized a physical handoff");
    corrupted=valid_row;
    corrupted.event^=1;
    check(!peaceful_precommit_ready(w,&corrupted,1,valid_row.policy),
          "a forged encounter event authorized a physical handoff");
    corrupted=valid_row;
    corrupted.damage_roll^=1;
    check(!peaceful_precommit_ready(w,&corrupted,1,valid_row.policy),
          "forged encounter damage-roll evidence survived seeded replay");
    corrupted=valid_row;
    corrupted.actor_traits[0]^=1;
    check(!peaceful_precommit_ready(w,&corrupted,1,valid_row.policy),
          "forged personality snapshot survived encounter replay");
    corrupted=valid_row;
    corrupted.actor.exposure.inputs.baseline[0]^=1;
    check(!peaceful_precommit_ready(w,&corrupted,1,valid_row.policy),
          "forged personality decision weights survived encounter replay");
    corrupted=valid_row;
    ++corrupted.other.distribution.count[0];
    check(!peaceful_precommit_ready(w,&corrupted,1,valid_row.policy),
          "forged counterparty choice distribution survived encounter replay");
    corrupted=valid_row;
    ++corrupted.policy.decisions.winning_faces;
    check(!peaceful_precommit_ready(w,&corrupted,1,valid_row.policy),
          "forged probabilities bypassed the actual conflict policy");
    const auto old_seed=w.seed;
    bool changed_seed_found=false;
    // Find a REAL seeded different decision, not an assumed lucky draw.
    for(std::uint64_t n=1;n<=10000&&!changed_seed_found;++n){
        w.seed=old_seed+n;
        EncounterReceipt other{};
        if(plan_encounter(w,valid_row.pair,valid_row.policy,
                          valid_row.actor_available,valid_row.other_available,
                          nullptr,other)&&
           (other.disposition!=valid_row.disposition||
            other.peace.kind!=valid_row.peace.kind||
            other.peace.mover!=valid_row.peace.mover)){
            changed_seed_found=true;
            check(!peaceful_precommit_ready(w,&valid_row,1,valid_row.policy),
                  "a different seeded outcome accepted a stale peaceful receipt");
        }
    }
    w.seed=old_seed;
    check(changed_seed_found,"failed to find a different actual seeded outcome");
    corrupted=valid_row;
    ++corrupted.peace.food_before;
    check(!peaceful_precommit_ready(w,&corrupted,1,valid_row.policy),
          "changed physical food stock was accepted");
    corrupted=valid_row;
    corrupted.peace.destination_plus_one=static_cast<unsigned>(source+1);
    check(!peaceful_precommit_ready(w,&corrupted,1,valid_row.policy),
          "a non-movement consumed a retreat action");
    corrupted=valid_row;
    corrupted.peace.hunger_after=corrupted.peace.hunger_before;
    check(!peaceful_precommit_ready(w,&corrupted,1,valid_row.policy),
          "forged nutrition credit was accepted");
    corrupted=valid_row;
    corrupted.peace.food_recipient=valid_row.peace.mover;
    check(!peaceful_precommit_ready(w,&corrupted,1,valid_row.policy),
          "yielding party was also credited the portion");
    corrupted=valid_row;
    corrupted.peace.water_recipient=valid_row.peace.food_recipient;
    check(!peaceful_precommit_ready(w,&corrupted,1,valid_row.policy),
          "one food negotiation also minted a water claim");
    std::array<EncounterReceipt,2> batch{{valid_row,valid_row}};
    check(!peaceful_precommit_ready(w,batch.data(),batch.size(),valid_row.policy)&&
          mover->action==Action::idle&&w.tiles[source].food==1,
          "duplicate claimant pair could spend one Pixel's action twice");
    batch[1]=corrupted;
    check(!peaceful_precommit_ready(w,batch.data(),batch.size(),valid_row.policy)&&
          mover->action==Action::idle&&w.tiles[source].food==1,
          "failed later handoff partially mutated an earlier encounter");
}
} // namespace genesis::local_conflict::test
