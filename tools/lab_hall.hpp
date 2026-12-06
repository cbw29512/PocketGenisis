#pragma once
#include "lab_pixel_identity.hpp"
#include "../core/discovery.hpp"
#include <ostream>
namespace genesis::lab::hall {
inline constexpr const char* header="snapshot_tick,category,pixel_id,name_v1,event_tick,age_ticks,achievement\n";
struct Record {std::uint64_t id{},age{},tick{};};
inline void consider(Record& best,const Citizen& c,std::uint64_t tick) noexcept {
    if(c.id<=2||tick<c.birth_tick)return;
    const auto age=biological_age_ticks(c,tick);
    if(!best.id||age>best.age||(age==best.age&&c.id<best.id))best={c.id,age,tick};
}
inline void snapshot(std::ostream& out,const World& w,const discovery::State& research,
                     const identity::Registry& names,Record completed={}){
    for(unsigned i=0;i<discovery::tech_count;++i){
        const auto& d=research.first[i];
        if(d.founder)out<<w.tick<<",first_discovery,"<<d.founder<<','<<names.display(d.founder)
                        <<','<<d.tick<<",,"<<discovery::rules[i].name<<'\n';
    }
    Record living{};
    for(std::size_t i=0;i<w.descendant_count;++i)
        if(w.descendants[i].health)consider(living,w.descendants[i],w.tick);
    for(std::size_t i=0;i<w.archive_count;++i)
        consider(completed,w.archive[i].citizen,w.archive[i].death_tick);
    const auto write=[&](const Record& r,const char* category,const char* label){
        if(r.id)out<<w.tick<<','<<category<<','<<r.id<<','<<names.display(r.id)<<','
                   <<r.tick<<','<<r.age<<','<<label<<'\n';
    };
    write(living,"oldest_living_mortal","Oldest living mortal");
    write(completed,"longest_completed_lifespan","Longest completed mortal lifespan");
}
}
