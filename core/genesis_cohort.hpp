#pragma once
#include "admission_headroom.hpp"
#include "garden_birth_traits.hpp"
#include "land_movement.hpp"
#include <utility>

namespace genesis::genesis_cohort {
// Pure creation proposal. No writes to World, RNG streams or archives.
// A generation is identified by its first allocated mortal ID within the
// permanent world, not by a counter that can be reset after extinction.
inline constexpr unsigned version=1, size=genesis_cohort_size, starting_age=genesis_initial_age;
enum class Origin : std::uint8_t { biological_birth, founder_creation };
enum class Reason : std::uint8_t {
    none, initial_genesis, extinction_recovery
};
enum class Status : std::uint8_t {
    invalid, mortal_survives, pending_gestation, capacity, no_exit, ready
};
struct Arrival {
    Citizen citizen{};
    Origin origin{Origin::founder_creation};
    std::uint64_t generation_id{},creation_tick{};
    unsigned initial_age_years{starting_age};
};
struct Proposal {
    Status status{Status::invalid};
    Reason reason{Reason::none};
    std::uint64_t generation_id{},creation_tick{};
    std::array<Arrival,size> arrivals{};
};

// Count actual living mortals, not the number eligible to reproduce.
// Dead residents must be archived/compacted by the existing lifecycle owner
// before a proposal can be made; a zero-health slot is not free capacity.
inline Status admission(const World& w) noexcept {
    if(w.descendant_count>w.descendants.size()||
       w.archive_count>w.archive.size()||w.next_citizen_id<3||
       w.pregnancy_count>w.pregnancies.size())return Status::invalid;
    for(std::size_t i=0;i<w.descendant_count;++i)
        if(w.descendants[i].id<3)return Status::invalid;
        else if(w.descendants[i].health)return Status::mortal_survives;
    if(w.descendant_count)return Status::invalid;
    if(w.pregnancy_count)return Status::pending_gestation;
    if(!w.tick&&w.next_citizen_id!=3)return Status::invalid;
    if(w.tick&&w.next_citizen_id==3)return Status::invalid;
    const auto room=admission_headroom(w);
    if(!room.valid)return Status::invalid;
    if(room.active_remaining<size||room.history_remaining<size||
       w.next_citizen_id>UINT64_MAX-size)return Status::capacity;
    return Status::ready;
}
inline Proposal propose(const World& w,const founder_policy::Sanctuary& eden) noexcept {
    Proposal result{};
    result.status=admission(w);
    if(result.status!=Status::ready)return result;
    if(!founder_policy::valid(eden)||eden.columns!=1||eden.rows!=1||
       !land_walkable(w,eden.x,eden.y)||
       w.founders[0].id!=1||w.founders[1].id!=2||
       !w.founders[0].health||!w.founders[1].health||
       !founder_policy::contains(eden,w.founders[0].x,w.founders[0].y)||
       !founder_policy::contains(eden,w.founders[1].x,w.founders[1].y)){
        result.status=Status::invalid;return result;
    }
    constexpr int dx[]={-1,1,0,0},dy[]={0,0,-1,1};
    std::array<std::pair<std::uint16_t,std::uint16_t>,4> exits{};
    unsigned count=0;
    for(unsigned i=0;i<4;++i){
        const int x=int(eden.x)+dx[i],y=int(eden.y)+dy[i];
        if(land_walkable(w,x,y))
            exits[count++]={static_cast<std::uint16_t>(x),static_cast<std::uint16_t>(y)};
    }
    if(!count){result.status=Status::no_exit;return result;}
    result.reason=w.tick?Reason::extinction_recovery:Reason::initial_genesis;
    result.generation_id=w.next_citizen_id;result.creation_tick=w.tick;
    for(unsigned i=0;i<size;++i){
        auto& a=result.arrivals[i];auto& c=a.citizen;
        c.id=w.next_citizen_id+i;c.parent1=1;c.parent2=2;c.birth_tick=w.tick;
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
        c.combat_inclination=military::natal(w.seed,c.id);
#endif
        a.generation_id=result.generation_id;a.creation_tick=w.tick;
#ifdef PG_LAB_GENESIS_ORIGIN_EXPERIMENT
        c.genesis_generation_id=result.generation_id;c.initial_age_years=starting_age;
#endif
        auto rng=capability::individual(w.seed,c.id,UINT64_C(0x47454e4558495431));
        std::uint32_t index{};rng.bounded(count,index);
        c.x=exits[index].first;c.y=exits[index].second;
        for(unsigned k=0;k<c.personality.size();++k)
            c.personality[k]=garden::birth_personality(w.seed,c.id,k);
#ifdef PG_LAB_PERSONALITY_DEVELOPMENT_EXPERIMENT
        c.birth_personality=c.personality;
#endif
#ifdef PG_INHERITED_ENDURANCE_PROBE
        c.endurance=garden::birth_attribute(w.seed,c.id,capability::endurance_domain);
#endif
#ifdef PG_INHERITED_PERCEPTION_PROBE
        c.perception=garden::birth_attribute(w.seed,c.id,capability::perception_domain);
#endif
#ifdef PG_INHERITED_CONSTITUTION_PROBE
        c.constitution=garden::birth_attribute(w.seed,c.id,capability::constitution_domain);
#endif
#ifdef PG_INHERITED_STRENGTH_PROBE
        c.strength=garden::birth_attribute(w.seed,c.id,capability::strength_domain);
#endif
#ifdef PG_INHERITED_INTELLIGENCE_PROBE
        c.intelligence=garden::birth_attribute(w.seed,c.id,capability::intelligence_domain);
#endif
        for(unsigned k=0;k<c.diseases.size();++k)
            c.diseases[k].resistance=garden::birth_personality(w.seed,c.id,100u+k);
        std::uint32_t lifespan{};rng.bounded(21,lifespan);
        c.lifespan_years=static_cast<std::uint8_t>(60+lifespan);
        // Origin-enabled Citizens carry the actual arrival tick and biological
        // age offset; a legacy proposal alone is never installable.
    }
    return result;
}
} // namespace genesis::genesis_cohort
