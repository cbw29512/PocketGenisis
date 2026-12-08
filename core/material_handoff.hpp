#pragma once
#include "clothing_runtime.hpp"
#include "farm_distribution.hpp"
namespace genesis::material_handoff {
inline constexpr unsigned version=1;
enum class Kind : unsigned { none, hide, binding };
struct Plan {Kind kind{};unsigned source{},destination{};std::uint64_t recipient{};};
struct Receipt {
    std::uint64_t tick{},actor{},community{},recipient{};
    unsigned kind{},source{},destination{},before{},after{};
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
    if(from>=count||lots[from].tile!=source||!lots[from].units||units(lots,count,dest)||
       (count==lots.size()&&lots[from].units>1))return false;
    clothing::runtime::take(lots,count,from);
    const auto to=index(lots,count,dest);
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
    constexpr int dx[]={-1,1,0,0},dy[]={0,0,-1,1};
    Plan best{};
    for(unsigned i=0;i<4;++i){
        const int x=int(worker.x)+dx[i],y=int(worker.y)+dy[i];
        if(x<0||x>=width||y<0||y>=height)continue;
        const auto dest=unsigned(y*width+x);
        if(!farm_distribution::accessible(w,dest)||!w.tiles[dest].stone)continue;
        const auto h=units(stock.prepared,stock.prepared_count,dest);
        const auto b=units(stock.bindings.lots,stock.bindings.count,dest);
        if(kind==Kind::hide?(h||!b):(!h||b))continue;
        // Demand must be real: a living local Pixel needing clothing.
        for(std::size_t n=0;n<w.descendant_count;++n){
            const auto& wearer=w.descendants[n];
            if(wearer.x!=unsigned(x)||wearer.y!=unsigned(y)||
               !clothing::runtime::needs(w,wearer,sanctuary))continue;
            if(best.kind==Kind::none||dest<best.destination||
               (dest==best.destination&&wearer.id<best.recipient))
                best={kind,source,dest,wearer.id};
        }
    }
    return best;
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
    return career::registry::admit_paid_task(career::registry::Role::material_processor,
        worker,w.tick,[&]() noexcept {
            const bool moved=p.kind==Kind::hide?move_one(stock.prepared,stock.prepared_count,p.source,p.destination):
                move_one(stock.bindings.lots,stock.bindings.count,p.source,p.destination);
            if(!moved)return false;
            worker.action=Action::process_material;
            sink(context,{w.tick,worker.id,retained.community,p.recipient,unsigned(p.kind),
                          p.source,p.destination,before,before-1});
            return true;
        });
}
}
