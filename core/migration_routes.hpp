#pragma once
#include "forager.hpp"
#include "resource_memory.hpp"

namespace genesis::migration_routes {
inline constexpr unsigned version=1;
struct Receipt {
    std::uint64_t tick{},actor{},recipient{},community{};
    unsigned guide_tile{},recipient_tile{},destination{},level{},water{},need{};
};
using Sink=void(*)(void*,const Receipt&) noexcept;
inline Sink sink=nullptr;inline void* context=nullptr;
struct Offer {std::uint64_t recipient{},community{};unsigned pressure{},level{},destination{};bool water{};};
// Share a route from existing local observations, not a remote stock query.
// Local survival remains authoritative; the receiving Pixel follows the
// existing recall and land-movement owner, never teleports or gains stock.
inline Offer offer(const World& w,const discovery::State& k,const construction::State& sites,
        const storage::State& stores,const wildlife::Wildlife& wild,const Citizen& guide,
        const founder_policy::Sanctuary* sanctuary,const freshwater::State* fish=nullptr) noexcept {
    if(w.tick==UINT64_MAX||!founder_policy::may_work(guide,w.tick)||!discovery::available(guide)||
       is_ill(guide)||discovery::inside_sanctuary(guide,sanctuary)||
       !land_walkable(w,guide.x,guide.y)||discovery::is_researcher(k,guide.id)||
       !career::work_time::can_credit(guide.career_time,unsigned(career::registry::Role::route_scout),w.tick+1))return {};
    const auto* holder=discovery::holder_at(k,guide.id);
    if(!holder||!(holder->known&discovery::tech_bit(discovery::migration_routes)))return {};
    const auto retained=technology_effects::retained(k,guide,discovery::migration_routes);
    if(!retained.level)return {};
    Offer best{};
    for(bool water:{true,false}){
        const auto key=water?guide.remembered.water:guide.remembered.food;
        if(!key||key>w.tiles.size())continue;
        const unsigned dest=key-1;
        if(dest==construction::location(guide)||!land_walkable(w,dest%width,dest/width)||
           (water&&!drinkable_water_location(w,dest%width,dest/width))||
           (sanctuary&&founder_policy::contains(*sanctuary,dest%width,dest/width)))continue;
        for(std::size_t i=0;i<w.descendant_count;++i){
            const auto& c=w.descendants[i];
            const unsigned need=water?c.thirst:c.hunger;
            if(c.id==guide.id||!c.health||life_stage(c,w.tick)<LifeStage::adolescent||need<12||
               distance_between(guide,c)>1||!land_walkable(w,c.x,c.y)||
               discovery::inside_sanctuary(c,sanctuary)||
               (water?c.carried.water||c.remembered.water:c.carried.food||c.remembered.food))continue;
            const auto tile=construction::location(c);
            // The ordinary search handles currently visible supplies first.
            const auto visible_food=[&](std::size_t i,const Tile& t) noexcept {
                return t.food||wild.tiles[i].meat||
                    (wildlife::hunter(c,w.tick)&&((fish&&freshwater::available_from_shore(w,*fish,i))||
                    (!wild.developed[i]&&wildlife::prey_available(wild.tiles[i]))));
            };
            if((water?w.tiles[tile].water!=0:(!forager::food_shortage(w,sites,stores,wild,c)||visible_food(tile,w.tiles[tile])))||
               (water?find_resource(w,c,true).found:
                (c.remembered.prey_until>w.tick||find_local_resource(w,c.x,c.y,visible_food,awareness_radius(c,w.tick)).found))||
               std::abs(int(c.x)-int(dest%width))+std::abs(int(c.y)-int(dest/width))<=1)continue;
            auto probe=c;
            if(!move_toward(w,probe,dest%width,dest/width))continue;
            const unsigned pressure=need*100;
            if(pressure>best.pressure||(pressure==best.pressure&&c.id<best.recipient))
                best={c.id,retained.community,pressure,retained.level,dest,water};
        }
    }
    return best;
}
inline bool work(World& w,const discovery::State& k,const construction::State& sites,
        const storage::State& stores,const wildlife::Wildlife& wild,Citizen& guide,
        const founder_policy::Sanctuary* sanctuary,const freshwater::State* fish=nullptr) noexcept {
    const auto chosen=offer(w,k,sites,stores,wild,guide,sanctuary,fish);
    const auto at=live_slot(w,chosen.recipient);
    if(!chosen.recipient||at<2||at>=live_capacity)return false;
    auto& c=w.descendants[at-2];
    return career::registry::admit_paid_task(career::registry::Role::route_scout,guide,w.tick+1,[&]() noexcept {
        auto& memory=chosen.water?c.remembered.water:c.remembered.food;
        if(memory)return false;
        memory=static_cast<std::uint16_t>(chosen.destination+1);
        guide.action=Action::prospect;
        if(sink)sink(context,{w.tick+1,guide.id,c.id,chosen.community,construction::location(guide),
            construction::location(c),chosen.destination,chosen.level,unsigned(chosen.water),chosen.water?c.thirst:c.hunger});
        return true;
    });
}
}
