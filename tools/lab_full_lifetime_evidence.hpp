#pragma once
#include "lab_hall.hpp"
#include "../storage/history_validation.hpp"

namespace genesis::lab::full_engine {
// A process-local cache only. The verified immutable death prefix and
// resident world are authoritative. Reconstruct in ID order on restart,
// then extend once for each new identity, independent of annual segments.
struct LifetimeEvidence {
    identity::Registry names;
    hall::Record completed{};
    template<class Index> LifetimeEvidence(const World& world,const Index& history,
            const std::string& directory={}):names(world.seed,directory) {
        if(world.seed!=history.seed()||world.next_citizen_id<3||
           history.count()>world.next_citizen_id-3||
           world.next_citizen_id-3-history.count()!=world.descendant_count+world.archive_count)
            throw std::runtime_error("invalid lifetime evidence origin");
        storage::ResidentDeaths resident{};
        if(!resident.build(world))throw std::runtime_error("invalid resident death directory");
        for(const auto& founder:world.founders)names.add(founder);
        for(std::uint64_t id=3;id<world.next_citizen_id;++id){
            const auto person=storage::detail::history_person(world,history,resident,id);
            if(!person.person||person.person->id!=id)
                throw std::runtime_error("missing lifetime evidence identity");
            names.add(*person.person);
            if(person.dead)hall::consider(completed,*person.person,person.death_tick);
        }
        if(!names.covers(world.seed,world.next_citizen_id))
            throw std::runtime_error("incomplete lifetime name registry");
    }
};
}
