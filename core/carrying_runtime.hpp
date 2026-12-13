#pragma once
#include "forager.hpp"
#include "material_handoff.hpp"
#include "carrying_assets.hpp"
namespace genesis::carrying {
enum class Kind:unsigned {none,make,deliver,return_empty};
struct Offer {
    Kind kind{};
    std::uint64_t recipient{},community{};
    unsigned source{},destination{},pressure{},level{};
};
struct Receipt {
    std::uint64_t tick{},actor{},recipient{},community{},made{},trips{},gathered{};
    unsigned kind{},source{},destination{},level{},wear_before{},wear_after{},binding_before{},wood_before{},
        food_before{},food_after{},binding_after{},wood_after{};
};
using Sink=void(*)(void*,const Receipt&) noexcept;
inline Sink sink=nullptr;inline void* context=nullptr;
inline bool receiver(const World& w,const construction::State& sites,const storage::State& stores,
        const wildlife::Wildlife& wild,const Citizen& c,const founder_policy::Sanctuary* sanctuary) noexcept {
    return c.health&&life_stage(c,w.tick)>=LifeStage::adolescent&&c.hunger>=24&&!c.carried.food&&
        portable::valid(c)&&portable::food_capacity(c,w.tick)>=2&&land_walkable(w,c.x,c.y)&&
        !discovery::inside_sanctuary(c,sanctuary)&&forager::food_shortage(w,sites,stores,wild,c);
}
inline Offer offer(const World& w,const discovery::State& k,const construction::State& sites,
        const storage::State& stores,const wildlife::Wildlife& wild,const Citizen& c,
        const founder_policy::Sanctuary* sanctuary) noexcept {
    if(w.tick>UINT64_MAX-portable::perish_ticks||w.supplies.gathered_food>UINT64_MAX-2||
       !founder_policy::may_work(c,w.tick)||!discovery::available(c)||is_ill(c)||
       !land_walkable(w,c.x,c.y)||discovery::inside_sanctuary(c,sanctuary)||discovery::is_researcher(k,c.id)||
       !career::work_time::can_credit(c.career_time,unsigned(career::registry::Role::carrier),w.tick+1))return {};
    if(!discovery::actor_knows(k,c,discovery::carrying))return {};
    const auto known=technology_effects::retained(k,c,discovery::carrying);
    if(!known.level)return {};
    const auto source=construction::location(c);const auto& stock=wild.raw_hides;
    const auto& assets=stock.baskets;
    if(stock.fault)return {};
    const auto wear=assets.remaining[source];
    if(wear>durability)return {};
    Offer best{};
    for(unsigned i=0;i<w.descendant_count;++i){
        const auto& r=w.descendants[i];
        if(r.id==c.id||distance_between(c,r)>1||!receiver(w,sites,stores,wild,r,sanctuary))continue;
        const auto dest=construction::location(r);const auto pressure=unsigned(r.hunger)*100;
        if(pressure<best.pressure||(pressure==best.pressure&&best.recipient<=r.id))continue;
        if(dest!=source&&w.tiles[source].food>=portable::local_surplus+2&&!assets.remaining[dest]&&
            sanctuary_step_allowed(w,c.x,c.y,r.x,r.y)){
            if(wear)best={Kind::deliver,r.id,known.community,source,dest,pressure,known.level};
            else if(w.tiles[source].wood&&assets.made<UINT64_MAX/durability&&
                material_handoff::units(stock.bindings.lots,stock.bindings.count,source))
                best={Kind::make,r.id,known.community,source,dest,pressure,known.level};
        }else if(dest==source&&wear){
            constexpr int dx[]={-1,1,0,0},dy[]={0,0,-1,1};
            for(unsigned j=0;j<4;++j){
                const int x=int(c.x)+dx[j],y=int(c.y)+dy[j];
                if(!land_walkable(w,x,y)||!sanctuary_step_allowed(w,c.x,c.y,x,y)||
                   (sanctuary&&founder_policy::contains(*sanctuary,x,y)))continue;
                const unsigned at=unsigned(y)*width+unsigned(x);
                if(!assets.remaining[at]&&w.tiles[at].food>=portable::local_surplus+2){
                    best={Kind::return_empty,r.id,known.community,source,at,pressure,known.level};break;
                }
            }
        }
    }
    return best;
}
inline bool work(World& w,const discovery::State& k,const construction::State& sites,
        const storage::State& stores,wildlife::Wildlife& wild,Citizen& c,
        const founder_policy::Sanctuary* sanctuary) noexcept {
    const auto p=offer(w,k,sites,stores,wild,c,sanctuary);
    if(p.kind==Kind::none||!hides::valid(wild.raw_hides,w.tick))return false;
    const auto slot=live_slot(w,p.recipient);if(slot<2||slot>=live_capacity)return false;
    auto& r=w.descendants[slot-2];auto& stock=wild.raw_hides;auto& assets=stock.baskets;
    auto& tile=w.tiles[p.source];
    const auto binding=material_handoff::units(stock.bindings.lots,stock.bindings.count,p.source);
    const unsigned wood=tile.wood,food=tile.food,wear=assets.remaining[p.source];
    return career::registry::admit_paid_task(career::registry::Role::carrier,c,w.tick+1,[&]() noexcept {
        unsigned after=wear;
        if(p.kind==Kind::make){
            const auto at=material_handoff::index(stock.bindings.lots,stock.bindings.count,p.source);
            if(!binding||!wood||stock.bindings.consumed==UINT64_MAX)return false;
            clothing::runtime::take(stock.bindings.lots,stock.bindings.count,at);
            ++stock.bindings.consumed;--tile.wood;++assets.made;
            after=assets.remaining[p.source]=durability;c.action=Action::process_material;
        }else{
            if(!wear||assets.remaining[p.destination])return false;
            if(p.kind==Kind::deliver){
                // Reserve both portions before any mutation. The established
                // portable debit owner then commits two actual portions,
                // one deadline and the same cumulative inventory account.
                if(!receiver(w,sites,stores,wild,r,sanctuary)||tile.food<portable::local_surplus+2||
                    w.supplies.gathered_food>UINT64_MAX-2)return false;
                if(!portable::collect_food_portions(w,r,p.source,2))return false;
                --after;++assets.trips;
            }
            assets.remaining[p.source]=0;assets.remaining[p.destination]=after;
            c.x=p.destination%width;c.y=p.destination/width;c.action=Action::process_material;
        }
        if(sink)sink(context,{w.tick+1,c.id,r.id,p.community,assets.made,assets.trips,w.supplies.gathered_food,
            unsigned(p.kind),p.source,p.destination,p.level,wear,after,binding,wood,food,tile.food,material_handoff::units(stock.bindings.lots,stock.bindings.count,p.source),tile.wood});
        return true;
    });
}
}
