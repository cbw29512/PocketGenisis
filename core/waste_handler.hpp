#pragma once
#include "technology_effects.hpp"
#include "career_role_registry.hpp"
#include "organic_pollution.hpp"
#include "potable_water_access.hpp"
#include "land_movement.hpp"
#include "construction.hpp"

namespace genesis::waste_handler {
inline constexpr unsigned version=1;
struct Offer {unsigned destination_plus_one{},pressure{},level{};};
// The destination must be real unused accessible land with no drinkable
// stock, no building or live occupants. Recheck at commit: later settlement
// or refill may expose it again. No permanent immunity or invented sink.
inline bool disposal_safe(const World& w,const construction::State& sites,
        const pollution::Ledger& waste,unsigned tile,const founder_policy::Sanctuary* sanctuary) noexcept {
    if(tile>=w.tiles.size()||!land_walkable(w,tile%width,tile/width)||w.tiles[tile].water||
       construction::occupied(sites,tile)||waste.burden[tile]>=pollution::disposal_capacity||
       (sanctuary&&founder_policy::contains(*sanctuary,tile%width,tile/width)))return false;
    const auto there=[&](const Citizen& c){return c.health&&construction::location(c)==tile;};
    for(const auto& c:w.founders)if(there(c))return false;
    for(std::size_t i=0;i<w.descendant_count;++i)if(there(w.descendants[i]))return false;
    return true;
}
inline Offer offer(const World& w,const discovery::State& knowledge,const construction::State& sites,
        const pollution::Ledger& waste,const Citizen& worker,const founder_policy::Sanctuary* sanctuary) noexcept {
    if(w.tick==UINT64_MAX||!founder_policy::may_work(worker,w.tick)||!discovery::available(worker)||
       is_ill(worker)||discovery::inside_sanctuary(worker,sanctuary)||!land_walkable(w,worker.x,worker.y)||
       discovery::is_researcher(knowledge,worker.id)||
       !career::work_time::can_credit(worker.career_time,unsigned(career::registry::Role::waste_handler),w.tick+1))return {};
    const auto* holder=discovery::holder_at(knowledge,worker.id);
    if(!holder||!(holder->known&discovery::tech_bit(discovery::waste_separation)))return {};
    const auto level=technology_effects::retained(knowledge,worker,discovery::waste_separation).level;
    if(!level)return {};
    const auto source=construction::location(worker);
    // Only move pollution currently threatening a real water source.
    // Otherwise idle land could produce endless work by moving waste back
    // and forth between equivalent dry tiles.
    if(!waste.burden[source]||!w.tiles[source].water||!drinkable_water_location(w,worker.x,worker.y))return {};
    unsigned chosen=width*height;
    constexpr int dx[]{-1,1,0,0},dy[]{0,0,-1,1};
    for(unsigned i=0;i<4;++i){
        const int x=int(worker.x)+dx[i],y=int(worker.y)+dy[i];
        if(x<0||x>=width||y<0||y>=height)continue;
        const auto tile=unsigned(y)*width+unsigned(x);
        if(disposal_safe(w,sites,waste,tile,sanctuary)&&
           (chosen==width*height||waste.burden[tile]<waste.burden[chosen]||
            (waste.burden[tile]==waste.burden[chosen]&&tile<chosen)))chosen=tile;
    }
    if(chosen==width*height)return {};
    return {chosen+1,unsigned(std::min<std::uint64_t>(100,waste.burden[source]))*100,level};
}
inline bool work(World& w,const discovery::State& knowledge,const construction::State& sites,
        pollution::Ledger& waste,Citizen& worker,const founder_policy::Sanctuary* sanctuary) noexcept {
    const auto chosen=offer(w,knowledge,sites,waste,worker,sanctuary);
    if(!chosen.destination_plus_one)return false;
    return career::registry::admit_paid_task(career::registry::Role::waste_handler,worker,w.tick+1,[&]() noexcept {
        if(!pollution::relocate(waste,construction::location(worker),chosen.destination_plus_one-1,worker.id,chosen.level))return false;
        worker.action=Action::gather;
        return true;
    });
}
}
