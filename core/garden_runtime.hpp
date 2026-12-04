#pragma once
#include "garden_repopulation.hpp"
#include "land_movement.hpp"

namespace genesis::garden {
inline constexpr std::uint16_t sanctuary_columns=1,sanctuary_rows=1;
inline constexpr std::size_t observing_descendants=2;
inline constexpr int exit_dx[]={-1,1,0,0};
inline constexpr int exit_dy[]={0,0,-1,1};

inline bool initialize_integrated_sanctuary(
        World& world,founder_policy::Sanctuary& sanctuary) noexcept {
    if(world.tick||!valid_population(world))return false;
    for(std::size_t tile=0;tile<world.tiles.size();++tile) {
        const auto x=static_cast<int>(tile%width),y=static_cast<int>(tile/width);
        if(!land_walkable(world,x,y))continue;
        bool has_exit=false;
        for(unsigned d=0;d<4;++d)
            has_exit=has_exit||land_walkable(world,x+exit_dx[d],y+exit_dy[d]);
        if(!has_exit)continue;
        sanctuary={static_cast<std::uint16_t>(x),static_cast<std::uint16_t>(y),
                   sanctuary_columns,sanctuary_rows,founder_policy::Phase::founding};
        for(auto& founder:world.founders){founder.x=sanctuary.x;founder.y=sanctuary.y;}
        auto& tile_stock=world.tiles[tile];
        tile_stock.food=tile_stock.water=tile_stock.wood=tile_stock.stone=0;
        return valid_before_tick(world,sanctuary);
    }
    return false;
}

inline bool valid_geometry(const World& world,
        const founder_policy::Sanctuary& sanctuary) noexcept {
    return founder_policy::valid(sanctuary)&&sanctuary.columns==sanctuary_columns&&
        sanctuary.rows==sanctuary_rows&&land_walkable(world,sanctuary.x,sanctuary.y);
}

inline bool valid_before_tick(const World& world,
        const founder_policy::Sanctuary& sanctuary) noexcept {
    if(!valid_geometry(world,sanctuary)||world.descendant_count>world.descendants.size())
        return false;
    for(const auto& founder:world.founders)
        if(!founder_policy::contains(sanctuary,founder.x,founder.y))return false;
    for(std::size_t i=0;i<world.descendant_count;++i) {
        const auto& citizen=world.descendants[i];
        if(founder_policy::protected_child(citizen,world.tick)&&
           !founder_policy::contains(sanctuary,citizen.x,citizen.y))return false;
    }
    return true;
}

inline bool valid_for_world(const World& world,
        const founder_policy::Sanctuary& sanctuary) noexcept {
    if(!valid_before_tick(world,sanctuary))return false;
    for(std::size_t i=0;i<world.descendant_count;++i) {
        const auto& citizen=world.descendants[i];
        if(citizen.parent1==1&&citizen.parent2==2&&
           life_stage(citizen,world.tick)>=LifeStage::adult&&
           founder_policy::contains(sanctuary,citizen.x,citizen.y))return false;
    }
    return true;
}

// An adult Garden-born Pixel leaves by one real, legal land step. The
// creation rule guarantees at least one adjacent land exit; no teleport.
inline bool depart_adult_children(World& world,
        const founder_policy::Sanctuary& sanctuary) noexcept {
    for(std::size_t i=0;i<world.descendant_count;++i) {
        auto& citizen=world.descendants[i];
        if(citizen.parent1!=1||citizen.parent2!=2||
           life_stage(citizen,world.tick)<LifeStage::adult||
           !founder_policy::contains(sanctuary,citizen.x,citizen.y))continue;
        bool moved=false;
        for(unsigned d=0;d<4&&!moved;++d) {
            const int x=int(citizen.x)+exit_dx[d],y=int(citizen.y)+exit_dy[d];
            if(!land_walkable(world,x,y))continue;
            if(founder_policy::contains(sanctuary,static_cast<std::uint16_t>(x),
                                        static_cast<std::uint16_t>(y)))continue;
            moved=move_toward(world,citizen,x,y);
        }
        if(!moved)return false;
    }
    return true;
}

inline bool complete_integrated_tick(World& world,
        founder_policy::Sanctuary& sanctuary) noexcept {
    if(!valid_before_tick(world,sanctuary)||
       !depart_adult_children(world,sanctuary)||!valid_for_world(world,sanctuary))
        return false;
    const auto candidates=founder_policy::reproductive_candidates(
        world,observing_descendants);
    if(sanctuary.phase==founder_policy::Phase::observing&&
       candidates<observing_descendants)
        sanctuary.phase=founder_policy::Phase::repopulating;
    if(sanctuary.phase!=founder_policy::Phase::observing&&
       candidates>=observing_descendants)
        sanctuary.phase=founder_policy::Phase::observing;
    if(sanctuary.phase!=founder_policy::Phase::observing&&world.tick%600==0) {
        const auto result=schedule_founder_gestation(world,sanctuary);
        if(result!=ScheduleResult::scheduled&&result!=ScheduleResult::busy)return false;
    }
    return valid_for_world(world,sanctuary);
}
} // namespace genesis::garden
