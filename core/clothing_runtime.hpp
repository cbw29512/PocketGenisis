#pragma once
#include "cordage_runtime.hpp"
#include "thermal_context.hpp"
namespace genesis::clothing::runtime {
struct Receipt {std::uint64_t tick{},actor{},community{},made{},personal{};unsigned tile{},stone_before{},stone_after{};};
using Sink=void(*)(void*,const Receipt&) noexcept;
inline Sink sink=nullptr;
inline void* context=nullptr;
struct Inputs {unsigned hide{},binding{};bool ready{};};
inline Inputs plan(const hides::Store& s,unsigned tile,unsigned stone) noexcept {
    if(!stone||s.fault||s.prepared_count>hides::slots||s.bindings.count>cordage::slots||
       s.garments_made==UINT64_MAX)return {};
    unsigned h=0,b=0;
    while(h<s.prepared_count&&s.prepared[h].tile<tile)++h;
    while(b<s.bindings.count&&s.bindings.lots[b].tile<tile)++b;
    return {h,b,h<s.prepared_count&&s.prepared[h].tile==tile&&s.prepared[h].units&&
        b<s.bindings.count&&s.bindings.lots[b].tile==tile&&s.bindings.lots[b].units};
}
inline bool eligible(const World& w,const discovery::State& knowledge,const Citizen& worker,
        const founder_policy::Sanctuary* sanctuary) noexcept {
    return founder_policy::may_work(worker,w.tick)&&discovery::available(worker)&&!is_ill(worker)&&
        !discovery::is_researcher(knowledge,worker.id)&&land_walkable(w,worker.x,worker.y)&&
        !discovery::inside_sanctuary(worker,sanctuary)&&
        !condition(worker.garment,w.tick,ticks_per_year)&&worker.garment.made!=UINT64_MAX&&
        discovery::actor_knows(knowledge,worker,discovery::clothing)&&
        discovery::actor_knows(knowledge,worker,discovery::sewing)&&
        technology_effects::retained(knowledge,worker,discovery::clothing).level&&
        technology_effects::retained(knowledge,worker,discovery::sewing).level&&thermal::at(w,worker).cold;
}
inline bool reserve(const hides::Store& s,const World& w,const discovery::State& k,const Citizen& c,
        const founder_policy::Sanctuary* sanctuary,std::uint64_t& reserved) noexcept {
    if(reserved||!eligible(w,k,c,sanctuary))return false;
    const auto tile=unsigned(c.y)*width+c.x;
    if(!plan(s,tile,w.tiles[tile].stone).ready)return false;
    reserved=c.id;return true;
}
template<class Lots> inline void take(Lots& lots,std::uint16_t& count,unsigned at) noexcept {
    if(--lots[at].units)return;
    for(unsigned i=at+1;i<count;++i)lots[i-1]=lots[i];
    lots[--count]={};
}
inline bool commit(hides::Store& s,World& w,const discovery::State& k,Citizen& c,
        const founder_policy::Sanctuary* sanctuary) noexcept {
    if(!w.tick||!eligible(w,k,c,sanctuary)||!hides::valid(s,w.tick))return false;
    const auto tile=unsigned(c.y)*width+c.x;
    auto& stone=w.tiles[tile].stone;
    const auto p=plan(s,tile,stone);
    const auto known=technology_effects::retained(k,c,discovery::clothing);
    if(!p.ready||!known.community||!known.level||!sink)return false;
    const auto before=stone;
    // Abstract assembly consumes prepared hide, binding and disposable
    // tool-material; no free needle inventory.
    return career::registry::admit_paid_task(career::registry::Role::material_processor,c,w.tick,[&]() noexcept {
        take(s.prepared,s.prepared_count,p.hide);
        take(s.bindings.lots,s.bindings.count,p.binding);
        --stone;++s.bindings.consumed;++s.garments_made;
        c.garment.issued=w.tick;++c.garment.made;c.action=Action::process_material;
        sink(context,{w.tick,c.id,known.community,s.garments_made,c.garment.made,tile,before,stone});
        return true;
    });
}
}
