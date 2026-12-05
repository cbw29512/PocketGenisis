#pragma once
#include "garden_repopulation.hpp"
#include "land_movement.hpp"

namespace genesis::garden {
inline constexpr std::uint16_t sanctuary_columns=3,sanctuary_rows=3;
// Minimum reproductive future, not a carrying capacity or instant birth grant.
inline constexpr std::size_t observing_descendants=20;
inline constexpr std::uint16_t population_rules_version=3;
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
    if(!founder_policy::valid(sanctuary)||sanctuary.columns!=sanctuary_columns||
       sanctuary.rows!=sanctuary_rows)return false;
    for(unsigned y=0;y<sanctuary.rows;++y)
        for(unsigned x=0;x<sanctuary.columns;++x)
            if(!land_walkable(world,int(sanctuary.x+x),int(sanctuary.y+y)))return false;
    for(unsigned y=0;y<sanctuary.rows;++y)for(unsigned x=0;x<sanctuary.columns;++x) {
        if(x&&x+1<sanctuary.columns&&y&&y+1<sanctuary.rows)continue;
        const int inside_x=int(sanctuary.x+x),inside_y=int(sanctuary.y+y);
        for(unsigned d=0;d<4;++d) {
            const int nx=inside_x+exit_dx[d],ny=inside_y+exit_dy[d];
            if(nx<0||nx>=width||ny<0||ny>=height)continue;
            if(!founder_policy::contains(sanctuary,static_cast<std::uint16_t>(nx),
                                         static_cast<std::uint16_t>(ny))&&
               land_walkable(world,nx,ny))return true;
        }
    }
    return false;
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
}

inline bool initialize_integrated_sanctuary(World& world,State& state) noexcept {
    if(world.tick||!valid_population(world))return false;
    for(int y=0;y<=int(height)-sanctuary_rows;++y) {
        for(int x=0;x<=int(width)-sanctuary_columns;++x) {
            founder_policy::Sanctuary candidate{static_cast<std::uint16_t>(x),
                static_cast<std::uint16_t>(y),sanctuary_columns,sanctuary_rows,
                founder_policy::Phase::founding};
            bool all_land=true;
            for(unsigned dy=0;dy<sanctuary_rows&&all_land;++dy)
                for(unsigned dx=0;dx<sanctuary_columns;++dx)
                    if(!land_walkable(world,x+int(dx),y+int(dy))){all_land=false;break;}
            if(!all_land)continue;
            bool has_exit=false;std::uint16_t founder_x{},founder_y{};
            for(unsigned dy=0;dy<sanctuary_rows&&!has_exit;++dy)
                for(unsigned dx=0;dx<sanctuary_columns&&!has_exit;++dx) {
                    if(dx&&dx+1<sanctuary_columns&&dy&&dy+1<sanctuary_rows)continue;
                    const int inside_x=x+int(dx),inside_y=y+int(dy);
                    for(unsigned d=0;d<4&&!has_exit;++d) {
                        const int nx=inside_x+exit_dx[d],ny=inside_y+exit_dy[d];
                        if(nx<0||nx>=width||ny<0||ny>=height)continue;
                        if(!founder_policy::contains(candidate,static_cast<std::uint16_t>(nx),
                                                     static_cast<std::uint16_t>(ny))&&
                           land_walkable(world,nx,ny)) {
                            founder_x=static_cast<std::uint16_t>(inside_x);
                            founder_y=static_cast<std::uint16_t>(inside_y);
                            has_exit=true;
                        }
                    }
                }
            if(!has_exit)continue;
            state=State{};state.sanctuary=candidate;
            for(auto& founder:world.founders){founder.x=founder_x;founder.y=founder_y;}
            for(unsigned dy=0;dy<sanctuary_rows;++dy)
                for(unsigned dx=0;dx<sanctuary_columns;++dx) {
                    auto& stock=world.tiles[std::size_t(y+int(dy))*width+std::size_t(x+int(dx))];
                    stock.food=stock.water=stock.wood=stock.stone=0;
                }
            state.next_birth_id=world.next_citizen_id;
            state.archive_count_seen=static_cast<std::uint32_t>(world.archive_count);
            return valid_for_world(world,state);
        }
    }
    return false;
}
} // namespace genesis::garden
