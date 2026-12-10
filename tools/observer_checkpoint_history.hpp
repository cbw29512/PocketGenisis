#pragma once
#include "../storage/history_validation.hpp"
#include "../storage/world_identity.hpp"
#include "../core/integrated_world.hpp"
#include "lab_pixel_identity.hpp"
#include <iomanip>
#include <ostream>

namespace genesis::observer::checkpoint_history {
// Host-side projection only. The caller must supply an already admitted
// checkpoint and its exact committed index (empty for a resident-only save).
// No gameplay, migration, official creation, or device write is performed.
inline std::string uuid_text(const storage::world_identity::Identity& identity){
    std::string result;
    constexpr char hex[]="0123456789abcdef";
    for(auto byte:identity.uuid){result+=hex[byte>>4];result+=hex[byte&15];}
    return result;
}

inline void pixel(std::ostream& out,const Citizen& c,const DeathRecord* dead,
                  const lab::identity::Registry& names,std::uint64_t tick){
    // Names and technology labels come from the existing ASCII catalogs.
    out<<"{\"pixel_id\":\""<<c.id<<"\",\"name\":"<<std::quoted(names.display(c.id))
       <<",\"namesake_parent_id\":\""<<names.get(c.id).namesake
       <<"\",\"parent1\":\""<<c.parent1<<"\",\"parent2\":\""<<c.parent2
       <<"\",\"birth_tick\":\""<<c.birth_tick<<"\",\"observed_tick\":\""
       <<(dead?dead->death_tick:tick)<<"\",\"death_tick\":";
    if(dead)out<<'"'<<dead->death_tick<<'"';else out<<"null";
    out<<",\"death_cause_code\":";
    if(dead)out<<unsigned(dead->cause);else out<<"null";
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    out<<",\"death_event_id\":";
    if(dead&&dead->event_id)out<<'"'<<dead->event_id<<'"';else out<<"null";
    out<<",\"death_event_kind\":";
    if(dead&&dead->event_id){
        const char* kind=dead->event_kind==DeathEventKind::asteroid?"asteroid":
            dead->event_kind==DeathEventKind::nuclear_warfare?"nuclear_warfare":"hazard";
        out<<std::quoted(kind);
    }else out<<"null";
#endif
    out<<",\"x\":"<<unsigned(c.x)<<",\"y\":"<<unsigned(c.y)
       <<",\"health\":"<<unsigned(c.health)<<",\"founder\":"<<(c.id<=2?"true":"false")<<'}';
}

// Stream in ID order, resolving retired records through the existing index.
// Disk-backed names are required for external history to avoid lifetime RAM.
// This is final observed state and immutable first discoveries, NOT a claim
// that every event between birth and death was retained by the device.
template<class Index>
inline void write(std::ostream& out,const integrated::State& state,
                  const storage::world_identity::Identity& identity,
                  std::uint64_t generation,unsigned rules,const Index& history,
                  const std::string& scratch={}){
    const auto& w=state.world;
    if(!storage::world_identity::valid(identity)||!generation||!rules||
       (history.count()&&scratch.empty())||!storage::valid_history_view(w,history))
        throw std::runtime_error("invalid checkpoint history projection");
    storage::ResidentDeaths resident;
    if(!resident.build(w))throw std::runtime_error("invalid resident archive");
    lab::identity::Registry names(w.seed,scratch);
    out<<"{\"schema_version\":1,\"world_id\":\""<<uuid_text(identity)
       <<"\",\"official\":"<<(identity.official?"true":"false")
       <<",\"checkpoint_generation\":\""<<generation<<"\",\"tick\":\""<<w.tick
       <<"\",\"rules_version\":"<<rules
       <<",\"scope\":\"checkpoint_identity_and_last_observation_not_event_chronicle\","
         "\"external_deaths\":\""<<history.count()<<"\",\"pixels\":[";
    for(std::uint64_t id=1;id<w.next_citizen_id;++id){
        const Citizen* c=live_citizen(w,id);
        const DeathRecord* dead=nullptr;
        if(!c){
            dead=resident.find(w,id);
            if(!dead)dead=history.find(id);
            if(dead)c=&dead->citizen;
        }
        if(!c||c->id!=id)throw std::runtime_error("missing projected Pixel identity");
        names.add(*c);
        if(id!=1)out<<',';
        pixel(out,*c,dead,names,w.tick);
        if(!out)throw std::runtime_error("checkpoint history output failed");
    }
    if(!names.covers(w.seed,w.next_citizen_id))
        throw std::runtime_error("incomplete checkpoint name history");
    out<<"],\"first_discoveries\":[";
    bool first=true;
    for(unsigned tech=0;tech<discovery::tech_count;++tech){
        const auto& d=state.knowledge.first[tech];
        if(!d.founder)continue;
        if(!names.find(d.founder)||d.tick>w.tick)
            throw std::runtime_error("invalid discovery provenance");
        if(!first)out<<',';
        first=false;
        out<<"{\"technology_id\":"<<tech<<",\"technology_name\":"
           <<std::quoted(discovery::rules[tech].name)<<",\"pixel_id\":\""<<d.founder
           <<"\",\"tick\":\""<<d.tick<<"\"}";
    }
    out<<"]}\n";
    if(!out)throw std::runtime_error("checkpoint history output failed");
}
}
