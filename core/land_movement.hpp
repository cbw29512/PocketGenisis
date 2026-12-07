#pragma once
#include "founder_policy.hpp"
#include <cstdlib>

namespace genesis {
inline bool land_walkable([[maybe_unused]] const World& world,int x,int y) noexcept {
    if(x<0||x>=width||y<0||y>=height)return false;
#ifdef PG_PHYSICAL_SURFACE_PROBE
    if(world.surface_rules) {
        if(world.surface_rules!=physical_surface_rules_id)return false;
        const auto& tile=world.tiles[std::size_t(y)*width+std::size_t(x)];
        return tile.surface==Surface::land&&tile.water_body_id==0;
    }
#endif
    return true;
}
// Borrow the existing footprint during a tick, restoring the prior context
// on every return. No extra resident history, saved pointer or mutable map.
struct SanctuaryMovementScope {
    World& world;
    const founder_policy::Sanctuary* previous;
    SanctuaryMovementScope(World& w,const founder_policy::Sanctuary* s) noexcept
        :world(w),previous(w.movement_sanctuary) {
        if(s)world.movement_sanctuary=s;
    }
    ~SanctuaryMovementScope(){world.movement_sanctuary=previous;}
    SanctuaryMovementScope(const SanctuaryMovementScope&)=delete;
    SanctuaryMovementScope& operator=(const SanctuaryMovementScope&)=delete;
};
inline bool sanctuary_step_allowed(const World& w,int from_x,int from_y,
                                   int to_x,int to_y) noexcept {
    const auto* s=w.movement_sanctuary;
    if(!s)return true;
    const auto inside=[&](int x,int y) noexcept {
        return x>=0&&x<width&&y>=0&&y<height&&
            founder_policy::contains(*s,static_cast<std::uint16_t>(x),
                                        static_cast<std::uint16_t>(y));
    };
    return !inside(to_x,to_y)||inside(from_x,from_y);
}
// Bounded deterministic land pathfinding. It can detour around rivers and
// lakes without ever occupying water; boat/swim transit remains a separate
// fatigue-aware travel contract. The per-World scratch is not checkpoint data.
inline bool transport_dependent(const World& world,Citizen& dependent,
                                const Citizen& caregiver) noexcept {
    // Care transport is a movement operation too; it must obey the same
    // one-way sanctuary boundary as walking and pathfinding.
    if(!land_walkable(world,caregiver.x,caregiver.y)||
       !sanctuary_step_allowed(world,dependent.x,dependent.y,
                               caregiver.x,caregiver.y))return false;
    dependent.x=caregiver.x;
    dependent.y=caregiver.y;
    dependent.action=Action::move;
    return true;
}
inline bool move_toward(const World& world,Citizen& citizen,int target_x,int target_y) noexcept {
    if(!land_walkable(world,citizen.x,citizen.y)||
       !land_walkable(world,target_x,target_y)||
       !sanctuary_step_allowed(world,citizen.x,citizen.y,target_x,target_y))return false;
    const int start_x=citizen.x,start_y=citizen.y;
    const auto start=static_cast<std::uint16_t>(start_y*width+start_x);
    const auto goal=static_cast<std::uint16_t>(target_y*width+target_x);
    if(start==goal)return false;
#ifdef PG_PHYSICAL_SURFACE_PROBE
    if(world.surface_rules!=0){
    // A legal adjacent destination is the unique length-one shortest path.
    // The admission checks above already verified both endpoints and Eden.
    // Skip BFS and scratch writes without changing any selected step.
    if(std::abs(start_x-target_x)+std::abs(start_y-target_y)==1){
        citizen.x=static_cast<std::uint16_t>(target_x);
        citizen.y=static_cast<std::uint16_t>(target_y);
        citizen.action=Action::move;
        return true;
    }
    constexpr int radius=12;
    constexpr int dx[]={-1,1,0,0},dy[]={0,0,-1,1};
    auto& queue=world.surface_queue;
    auto& visited=world.surface_visited;
    std::size_t head=0,tail=0;
    queue[tail++]=start;
    visited[start]=5; // root marker; values 1..4 encode the parent direction.
    auto distance=[&](int x,int y) noexcept {
        const int ax=x-target_x,ay=y-target_y;
        return (ax<0?-ax:ax)+(ay<0?-ay:ay);
    };
    std::uint16_t best=start;
    int best_distance=distance(start_x,start_y);
    while(head<tail) {
        const auto current=queue[head++];
        if(current==goal){best=goal;best_distance=0;break;}
        const int cx=current%width,cy=current/width;
        if((cx>start_x?cx-start_x:start_x-cx)+
           (cy>start_y?cy-start_y:start_y-cy)>=radius)continue;
        for(unsigned direction=0;direction<4;++direction) {
            const int nx=cx+dx[direction],ny=cy+dy[direction];
            if(!land_walkable(world,nx,ny)||!sanctuary_step_allowed(world,cx,cy,nx,ny))continue;
            const auto next=static_cast<std::uint16_t>(ny*width+nx);
            if(visited[next])continue;
            visited[next]=static_cast<std::uint8_t>((direction^1u)+1u);
            queue[tail++]=next;
            const int remaining=distance(nx,ny);
            if(remaining<best_distance){best=next;best_distance=remaining;}
        }
    }
    bool moved=false;
    if(best!=start) {
        auto cursor=best;
        while(cursor!=start) {
            const auto parent_code=visited[cursor];
            if(parent_code<1||parent_code>4)break;
            const int cx=cursor%width,cy=cursor/width;
            const unsigned parent_direction=parent_code-1;
            const int px=cx+dx[parent_direction],py=cy+dy[parent_direction];
            const auto parent=static_cast<std::uint16_t>(py*width+px);
            if(parent==start) {
                citizen.x=static_cast<std::uint16_t>(cursor%width);
                citizen.y=static_cast<std::uint16_t>(cursor/width);
                citizen.action=Action::move;
                moved=true;
                break;
            }
            cursor=parent;
        }
    }
    // Clear only touched entries; no full 6,000-cell reset per movement.
    for(std::size_t i=0;i<tail;++i)visited[queue[i]]=0;
    return moved;
    }
#endif
    // Compiling the physical profile must not silently alter legacy worlds.
    int next_x=start_x,next_y=start_y;
    if(start_x!=target_x)next_x+=start_x<target_x?1:-1;
    else if(start_y!=target_y)next_y+=start_y<target_y?1:-1;
    else return false;
    if(!land_walkable(world,next_x,next_y)||
       !sanctuary_step_allowed(world,start_x,start_y,next_x,next_y))return false;
    citizen.x=static_cast<std::uint16_t>(next_x);
    citizen.y=static_cast<std::uint16_t>(next_y);
    citizen.action=Action::move;
    return true;
}
}
