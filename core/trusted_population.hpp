#pragma once
#include "population.hpp"

namespace genesis::detail {
// Only for a privately owned Simulation that cannot be externally edited.
// The normal validator remains mandatory at admission and sample boundaries.
// Cache topology, not biological state. Archive changes force a full audit.
class TrustedPopulation {
    PopulationIndex index_{};
    std::uint64_t next_id_{};
    std::size_t live_{},dead_{};
public:
    bool operator()(const World& w) noexcept {
        if(w.next_citizen_id!=next_id_||w.descendant_count!=live_||w.archive_count!=dead_){
            next_id_=0;
            if(!valid_population_indexed(w,index_))return false;
            next_id_=w.next_citizen_id;live_=w.descendant_count;dead_=w.archive_count;
            return true;
        }
        if(!valid_founders(w))return false;
        // Within unchanged identity topology the immutable archive is already
        // verified. Revalidate every living record and current genealogy.
        auto lookup=[&](std::uint64_t id) noexcept -> PersonRecord {
            if(id<3||id>=next_id_)return {};
            const auto entry=index_[static_cast<std::size_t>(id-3)];
            if(!entry)return {};
            const auto pos=static_cast<std::size_t>((entry&~archived_identity)-1);
            if(entry&archived_identity)return {&w.archive[pos].citizen,true,w.archive[pos].death_tick};
            return {&w.descendants[pos],false,0};
        };
        std::uint64_t previous=2;
        for(std::size_t i=0;i<live_;++i){
            const auto& c=w.descendants[i];
            if(c.id<3||c.id>=next_id_||c.id<=previous||
               index_[static_cast<std::size_t>(c.id-3)]!=i+1||
               !valid_pair(c.parent1,c.parent2)||c.parent2>=c.id||
               !c.birth_tick||c.birth_tick>w.tick||c.lifespan_years<60||
               c.lifespan_years>80||!valid_agent(c)||!c.health||
               c.birth_outcome==BirthOutcome::fatal||
               (life_stage(c,w.tick)<LifeStage::adult&&c.purpose!=Purpose::none)||
               !valid_genealogy(c,w.tick,next_id_,lookup))return false;
            previous=c.id;
        }
        return valid_gestations(w);
    }
};
}
