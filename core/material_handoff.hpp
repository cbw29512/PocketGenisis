#pragma once
#include "clothing_runtime.hpp"
#include "farm_distribution.hpp"
#include "resource_search.hpp"
namespace genesis::material_handoff {
inline constexpr unsigned version=2;
enum class Kind : unsigned { none, hide, binding };
struct Plan {Kind kind{};unsigned source{},destination{},goal{};std::uint64_t recipient{};};
struct Receipt {
    std::uint64_t tick{},actor{},community{},recipient{};
    unsigned kind{},source{},destination{},before{},after{},goal{},destination_before{};
};
using Sink=void(*)(void*,const Receipt&) noexcept;
inline Sink sink=nullptr;
inline void* context=nullptr;

template<class Lots> inline unsigned index(const Lots& lots,unsigned count,unsigned tile) noexcept {
    unsigned first=0;
    while(first<count){
        const auto mid=first+(count-first)/2;
        if(lots[mid].tile<tile)first=mid+1;
        else count=mid;
    }
    return first;
}
template<class Lots> inline unsigned units(const Lots& lots,unsigned count,unsigned tile) noexcept {
    if(count>lots.size())return 0;
    const auto at=index(lots,count,tile);
    return at<count&&lots[at].tile==tile?lots[at].units:0;
}
// Exactly one unit of already prepared material, no production or consumption.
// Admission is read-only. All bounds checks precede the two stock mutations.
template<class Lots> inline bool move_one(Lots& lots,std::uint16_t& count,
                                         unsigned source,unsigned dest) noexcept {
    if(count>lots.size()||source>=unsigned(width)*height||dest>=unsigned(width)*height||
       !construction::channel_adjacent(source,dest)||source==dest)return false;
    const auto from=index(lots,count,source);
    const auto previous=units(lots,count,dest);
    if(from>=count||lots[from].tile!=source||!lots[from].units||previous==UINT16_MAX||
       (!previous&&count==lots.size()&&lots[from].units>1))return false;
    clothing::runtime::take(lots,count,from);
    const auto to=index(lots,count,dest);
    if(previous){++lots[to].units;return true;}
    for(unsigned i=count;i>to;--i)lots[i]=lots[i-1];
    lots[to]={static_cast<std::uint16_t>(dest),1};++count;
    return true;
}
inline Plan plan(const hides::Store& stock,const World& w,const Citizen& worker,
                 const founder_policy::Sanctuary* sanctuary) noexcept {
    if(worker.x>=width||worker.y>=height||stock.fault)return {};
    const auto source=unsigned(construction::location(worker));
    if(!farm_distribution::accessible(w,source))return {};
    const auto hide=units(stock.prepared,stock.prepared_count,source);
    const auto binding=units(stock.bindings.lots,stock.bindings.count,source);
    // Preserve local assembly inputs; only resolve an actual split recipe.
    if(bool(hide)==bool(binding))return {};
    const auto kind=hide?Kind::hide:Kind::binding;
    // Index actual unmet clothing demand once for the worker's existing
    // awareness window. Path search reuses the world's bounded land scratch.
    constexpr int side=2*maximum_search_radius+1;
    std::array<std::uint64_t,side*side> requests{};
    const auto radius=std::min(maximum_search_radius,awareness_radius(worker,w.tick));
    const auto offset=[&](unsigned tile) noexcept {
        const int x=int(tile%width)-int(worker.x)+maximum_search_radius;
        const int y=int(tile/width)-int(worker.y)+maximum_search_radius;
        return unsigned(y*side+x);
    };
    bool demand=false;
    for(std::size_t n=0;n<w.descendant_count;++n){
        const auto& wearer=w.descendants[n];
        if(wearer.x>=width||wearer.y>=height||
           std::abs(int(wearer.x)-int(worker.x))+std::abs(int(wearer.y)-int(worker.y))>radius||
           !clothing::runtime::needs(w,wearer,sanctuary))continue;
        const auto dest=unsigned(construction::location(wearer));
        if(dest==source||!farm_distribution::accessible(w,dest)||!material_tools::available(stock.tools,dest,w.tiles[dest].stone))continue;
        const auto h=units(stock.prepared,stock.prepared_count,dest);
        const auto b=units(stock.bindings.lots,stock.bindings.count,dest);
        if(kind==Kind::hide?(h||!b):(!h||b))continue;
        auto& id=requests[offset(dest)];
        if(!id||wearer.id<id)id=wearer.id;
        demand=true;
    }
    if(!demand)return {};
    const auto target=find_local_resource(w,worker.x,worker.y,
        [&](std::size_t tile,const Tile&) noexcept {return requests[offset(unsigned(tile))]!=0;},radius);
    if(!target.found)return {};
    const auto goal=unsigned(target.y*width+target.x);
    Citizen probe=worker;
    if(!move_toward(w,probe,target.x,target.y))return {};
    const auto destination=unsigned(construction::location(probe));
    if(!farm_distribution::accessible(w,destination)||
       !construction::channel_adjacent(source,destination))return {};
    // Do not turn a complementary intermediate stock into an unrequested
    // assembly or take apart a completed local recipe. Replan next tick.
    const auto other=kind==Kind::hide?units(stock.bindings.lots,stock.bindings.count,destination):
        units(stock.prepared,stock.prepared_count,destination);
    if(destination!=goal&&other)return {};
    const auto here=kind==Kind::hide?units(stock.prepared,stock.prepared_count,destination):
        units(stock.bindings.lots,stock.bindings.count,destination);
    if(here==UINT16_MAX)return {};
    return {kind,source,destination,goal,requests[offset(goal)]};
}

inline bool commit(hides::Store& stock,World& w,const discovery::State& knowledge,
                   Citizen& worker,const founder_policy::Sanctuary* sanctuary) noexcept {
    if(!w.tick||!sink||!clothing::runtime::eligible(w,knowledge,worker,sanctuary)||
       !hides::valid(stock,w.tick))return false;
    const auto p=plan(stock,w,worker,sanctuary);
    if(p.kind==Kind::none)return false;
    const auto retained=technology_effects::retained(knowledge,worker,discovery::clothing);
    if(!retained.community||!retained.level)return false;
    const auto before=p.kind==Kind::hide?units(stock.prepared,stock.prepared_count,p.source):
        units(stock.bindings.lots,stock.bindings.count,p.source);
    const auto destination_before=p.kind==Kind::hide?units(stock.prepared,stock.prepared_count,p.destination):
        units(stock.bindings.lots,stock.bindings.count,p.destination);
    return career::registry::admit_paid_task(career::registry::Role::material_processor,
        worker,w.tick,[&]() noexcept {
            const bool moved=p.kind==Kind::hide?move_one(stock.prepared,stock.prepared_count,p.source,p.destination):
                move_one(stock.bindings.lots,stock.bindings.count,p.source,p.destination);
            if(!moved)return false;
            // The worker physically takes the one permitted cardinal
            // step with the unit and deposits it before the tick ends.
            // Death/interruption after this action leaves real local stock,
            // not a vanished or duplicated persistent carried item.
            worker.x=static_cast<std::uint16_t>(p.destination%width);
            worker.y=static_cast<std::uint16_t>(p.destination/width);
            worker.action=Action::process_material;
            sink(context,{w.tick,worker.id,retained.community,p.recipient,unsigned(p.kind),
                          p.source,p.destination,before,before-1,p.goal,destination_before});
            return true;
        });
}
}
