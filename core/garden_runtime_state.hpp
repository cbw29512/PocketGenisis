#pragma once
#include "garden_repopulation.hpp"
#include "land_movement.hpp"
#ifdef PG_LAB_GENESIS_ORIGIN_EXPERIMENT
#include "genesis_cohort_transaction.hpp"
#endif

namespace genesis::garden {
inline constexpr std::uint16_t sanctuary_columns=1,sanctuary_rows=1;
// Minimum reproductive future, not a carrying capacity or instant birth grant.
inline constexpr std::size_t observing_descendants=20;
#ifdef PG_LAB_GENESIS_ORIGIN_EXPERIMENT
inline constexpr std::uint16_t population_rules_version=8;
#else
inline constexpr std::uint16_t population_rules_version=5;
#endif
inline constexpr std::uint64_t adulthood_age_ticks=18*ticks_per_year;
inline constexpr std::size_t pending_child_capacity=
    static_cast<std::size_t>((adulthood_age_ticks+gestation_ticks-1)/gestation_ticks+2);
inline constexpr int exit_dx[]={-1,1,0,0};
inline constexpr int exit_dy[]={0,0,-1,1};

struct PendingChild {std::uint64_t id{},adulthood_tick{};};
struct State {
    founder_policy::Sanctuary sanctuary{};
    std::array<PendingChild,pending_child_capacity> pending{};
    std::uint16_t pending_count{};
    std::uint64_t next_birth_id{3};
    std::uint32_t archive_count_seen{};
#ifdef PG_LAB_GENESIS_ORIGIN_EXPERIMENT
    // Receipt for the most recently committed generation. The complete
    // immutable roster is retained in the Citizens and their death archive.
    std::uint64_t last_genesis_id{},last_genesis_tick{},genesis_count{};
#endif
};
static_assert(pending_child_capacity<0xFFFF,"Garden queue count must fit 16 bits");

inline const Citizen* find_mortal(const World& world,std::uint64_t id) noexcept {
    if(world.descendant_count>world.descendants.size())return nullptr;
    std::size_t lo=0,hi=world.descendant_count;
    while(lo<hi) {
        const auto mid=lo+(hi-lo)/2;
        if(world.descendants[mid].id<id)lo=mid+1;
        else hi=mid;
    }
    return lo<world.descendant_count&&world.descendants[lo].id==id?
        &world.descendants[lo]:nullptr;
}
inline Citizen* find_mortal(World& world,std::uint64_t id) noexcept {
    return const_cast<Citizen*>(find_mortal(static_cast<const World&>(world),id));
}
inline std::size_t pending_index(const State& state,std::uint64_t id) noexcept {
    std::size_t lo=0,hi=state.pending_count;
    while(lo<hi) {
        const auto mid=lo+(hi-lo)/2;
        if(state.pending[mid].id<id)lo=mid+1;
        else hi=mid;
    }
    return lo;
}
inline bool valid_geometry(const World& world,const State& state) noexcept {
    const auto& sanctuary=state.sanctuary;
    return founder_policy::valid(sanctuary)&&
        sanctuary.columns==sanctuary_columns&&sanctuary.rows==sanctuary_rows&&
        land_walkable(world,sanctuary.x,sanctuary.y);
}
inline bool valid_before_tick(const World& world,const State& state) noexcept {
    if(!valid_geometry(world,state)||
       world.descendant_count>world.descendants.size()||
       world.archive_count>world.archive.size()||world.next_citizen_id<3||
       state.pending_count>state.pending.size()||
       state.next_birth_id!=world.next_citizen_id||
       state.archive_count_seen!=world.archive_count)return false;
    for(const auto& founder:world.founders)
        if(!founder_policy::contains(state.sanctuary,founder.x,founder.y))return false;
#ifdef PG_LAB_GENESIS_ORIGIN_EXPERIMENT
    if(state.pending_count||!world.descendant_count||!state.genesis_count||
       state.genesis_count>(world.next_citizen_id-3)/genesis_cohort_size||state.last_genesis_id<3||
       state.last_genesis_id>=world.next_citizen_id||
       world.next_citizen_id-state.last_genesis_id<genesis_cohort_size||
       state.last_genesis_tick>world.tick||
       (state.last_genesis_id==3)!=(state.last_genesis_tick==0)||
       state.sanctuary.phase!=founder_policy::Phase::observing)return false;
#endif
    std::uint64_t previous=0;
    for(std::size_t i=0;i<state.pending_count;++i) {
        const auto& pending=state.pending[i];
        const auto* child=find_mortal(world,pending.id);
        if(!pending.id||pending.id<=previous||pending.id>=state.next_birth_id||
           !child||child->parent1!=1||child->parent2!=2||
           child->birth_tick>world.tick||
           child->birth_tick>UINT64_MAX-adulthood_age_ticks||
           pending.adulthood_tick!=child->birth_tick+adulthood_age_ticks||
           pending.adulthood_tick<=world.tick||
           life_stage(*child,world.tick)>=LifeStage::adult||
           !founder_policy::contains(state.sanctuary,child->x,child->y))return false;
        previous=pending.id;
    }
    return true;
}

// Full semantic audit is used at creation, checkpoint and restore boundaries,
// not on every tick. The runtime path uses bounded queues and ID cursors.
inline bool valid_for_world(const World& world,const State& state) noexcept {
    if(!valid_before_tick(world,state))return false;
#ifdef PG_LAB_GENESIS_ORIGIN_EXPERIMENT
    for(std::size_t i=0;i<world.descendant_count;++i){
        const auto& c=world.descendants[i];
        if(!c.health||c.id<state.last_genesis_id||c.birth_tick<state.last_genesis_tick||
           founder_policy::contains(state.sanctuary,c.x,c.y))return false;
        if(founder_created(c)&&(c.genesis_generation_id!=state.last_genesis_id||
                              c.birth_tick!=state.last_genesis_tick))return false;
    }
    for(std::size_t i=0;i<world.pregnancy_count;++i)
        if(world.pregnancies[i].parent1==1)return false;
    // With no retired records, verify the receipt against actual anchors.
    // External checkpoint validation checks the full retired prefix instead.
    if(world.next_citizen_id-3==world.descendant_count+world.archive_count){
        GenesisChronology observed{};
        const auto inspect=[&](const Citizen& c){
            if(founder_created(c)&&c.id==c.genesis_generation_id){
                ++observed.generations;
                if(c.id>observed.last_id){observed.last_id=c.id;observed.last_tick=c.birth_tick;}
            }
        };
        for(std::size_t i=0;i<world.descendant_count;++i)inspect(world.descendants[i]);
        for(std::size_t i=0;i<world.archive_count;++i)inspect(world.archive[i].citizen);
        if(observed.generations!=state.genesis_count||observed.last_id!=state.last_genesis_id||
           observed.last_tick!=state.last_genesis_tick)return false;
    }
    return true;
#else
    std::size_t reproductive_candidates=0;
    for(std::size_t i=0;i<world.descendant_count;++i) {
        const auto& citizen=world.descendants[i];
        if(citizen.health&&citizen.birth_tick<=world.tick&&
           life_stage(citizen,world.tick)<LifeStage::elder&&
           reproductive_candidates<observing_descendants)
            ++reproductive_candidates;
        if(citizen.parent1!=1||citizen.parent2!=2)continue;
        const bool minor=life_stage(citizen,world.tick)<LifeStage::adult;
        const auto at=pending_index(state,citizen.id);
        const bool queued=at<state.pending_count&&state.pending[at].id==citizen.id;
        const bool inside=founder_policy::contains(state.sanctuary,citizen.x,citizen.y);
        if(minor!=queued||minor!=inside)return false;
    }
    switch(state.sanctuary.phase) {
        case founder_policy::Phase::founding:
            if(reproductive_candidates>=observing_descendants)return false;
            break;
        case founder_policy::Phase::observing:
            if(reproductive_candidates<observing_descendants)return false;
            break;
        case founder_policy::Phase::repopulating:
            if(reproductive_candidates>=observing_descendants)return false;
            break;
        default:
            return false;
    }
    for(std::size_t i=0;i<world.archive_count;++i) {
        const auto& death=world.archive[i];
        if(death.citizen.parent1==1&&death.citizen.parent2==2&&
           life_stage(death.citizen,death.death_tick)<LifeStage::adult)return false;
    }
    return true;
#endif
}

#ifdef PG_LAB_GENESIS_ORIGIN_EXPERIMENT
// Reserve the compact receipt locally, then publish it and the roster in
// the same non-failing state transition. No callback performs disk I/O.
template<class Validate> inline bool create_generation(World& w,State& state,
                                                       const Validate& validate) noexcept {
    std::uint64_t id=0,tick=0;
    const auto reserve=[&](const genesis_cohort::Proposal& p) noexcept {
        if(state.genesis_count==UINT64_MAX||p.generation_id<=state.last_genesis_id||
           p.creation_tick<state.last_genesis_tick)return false;
        id=p.generation_id;tick=p.creation_tick;return true;
    };
    const auto result=genesis_cohort::commit(w,state.sanctuary,validate,reserve);
    if(result.status!=genesis_cohort::CommitStatus::committed)return false;
    state.last_genesis_id=id;state.last_genesis_tick=tick;++state.genesis_count;
    state.sanctuary.phase=founder_policy::Phase::observing;
    state.next_birth_id=w.next_citizen_id;
    state.archive_count_seen=static_cast<std::uint32_t>(w.archive_count);
    return true;
}
#endif

inline bool initialize_integrated_sanctuary(World& world,State& state) noexcept {
    if(world.tick||!valid_population(world))return false;
    for(std::size_t tile=0;tile<world.tiles.size();++tile) {
        const int x=static_cast<int>(tile%width),y=static_cast<int>(tile/width);
        if(!land_walkable(world,x,y))continue;
        bool has_exit=false;
        for(unsigned d=0;d<4;++d)
            has_exit=has_exit||land_walkable(world,x+exit_dx[d],y+exit_dy[d]);
        if(!has_exit)continue;
        state=State{};
        state.sanctuary={static_cast<std::uint16_t>(x),static_cast<std::uint16_t>(y),
                         sanctuary_columns,sanctuary_rows,founder_policy::Phase::founding};
        for(auto& founder:world.founders){founder.x=state.sanctuary.x;founder.y=state.sanctuary.y;}
        auto& stock=world.tiles[tile];
        stock.food=stock.water=stock.wood=stock.stone=0;
        state.next_birth_id=world.next_citizen_id;
        state.archive_count_seen=static_cast<std::uint32_t>(world.archive_count);
#ifdef PG_LAB_GENESIS_ORIGIN_EXPERIMENT
        if(!create_generation(world,state,valid_population))return false;
#endif
        return valid_for_world(world,state);
    }
    return false;
}
} // namespace genesis::garden
