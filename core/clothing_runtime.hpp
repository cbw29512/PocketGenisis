#pragma once
#include "cordage_runtime.hpp"
#include "thermal_context.hpp"
namespace genesis::clothing::runtime {
struct Receipt {std::uint64_t tick{},actor{},community{},made{},personal{},recipient{},received{};unsigned tile{},stone_before{},stone_after{},tool_before{},tool_after{};bool craft{},repair{};std::uint64_t market{};};
using Sink=void(*)(void*,const Receipt&) noexcept;
inline Sink sink=nullptr;
inline void* context=nullptr;
struct Inputs {unsigned hide{},binding{};bool ready{};};
inline Inputs plan(const hides::Store& s,unsigned tile,unsigned stone) noexcept {
    if(!material_tools::available(s.tools,tile,stone)||s.fault||s.prepared_count>hides::prepared_slots||s.bindings.count>cordage::slots||
       s.garments_made>UINT64_MAX-s.equipment_made||
       s.garments_made+s.equipment_made==UINT64_MAX)return {};
    const auto lower=[&](const auto& lots,unsigned count) noexcept {
        unsigned first=0;
        while(first<count){
            const auto mid=first+(count-first)/2;
            if(lots[mid].tile<tile)first=mid+1;
            else count=mid;
        }
        return first;
    };
    const auto h=lower(s.prepared,s.prepared_count),b=lower(s.bindings.lots,s.bindings.count);
    return {h,b,h<s.prepared_count&&s.prepared[h].tile==tile&&s.prepared[h].units&&
        b<s.bindings.count&&s.bindings.lots[b].tile==tile&&s.bindings.lots[b].units};
}
inline bool eligible(const World& w,const discovery::State& knowledge,const Citizen& worker,
        const founder_policy::Sanctuary* sanctuary) noexcept {
    return founder_policy::may_work(worker,w.tick)&&discovery::available(worker)&&!is_ill(worker)&&
        !discovery::is_researcher(knowledge,worker.id)&&land_walkable(w,worker.x,worker.y)&&
        !discovery::inside_sanctuary(worker,sanctuary)&&
        worker.garment.made!=UINT64_MAX&&
        discovery::actor_knows(knowledge,worker,discovery::clothing)&&
        discovery::actor_knows(knowledge,worker,discovery::sewing)&&
        technology_effects::retained(knowledge,worker,discovery::clothing).level&&
        technology_effects::retained(knowledge,worker,discovery::sewing).level;
}
inline bool needs(const World& w,const Citizen& c,const founder_policy::Sanctuary* sanctuary) noexcept {
    return c.id>=3&&c.health&&c.birth_tick<=w.tick&&c.garment.received!=UINT64_MAX&&
        !condition(c.garment,w.tick,ticks_per_year)&&
        !discovery::inside_sanctuary(c,sanctuary)&&thermal::at(w,c).cold;
}
inline bool family(const World& w,const Citizen& worker,const Citizen& child) noexcept {
    return life_stage(child,w.tick)<LifeStage::adult&&
        (child.parent1==worker.id||child.parent2==worker.id||child.guardian_id==worker.id);
}
// Build one bounded request index only when a qualified worker actually
// has assembly inputs. Stable IDs survive ordinary population compaction.
struct Requests {
    std::array<std::uint64_t,live_capacity> recipient{};
    bool ready{};
    void build(const World& w,const founder_policy::Sanctuary* sanctuary) noexcept {
        if(ready)return;
        ready=true;
        for(std::size_t i=0;i<w.descendant_count;++i){
            const auto& child=w.descendants[i];
            if(life_stage(child,w.tick)>=LifeStage::adult||!needs(w,child,sanctuary))continue;
            for(auto id:{child.parent1,child.parent2,child.guardian_id}){
                const auto slot=live_slot(w,id);
                if(slot<2||slot>=live_capacity||recipient[slot])continue;
                const auto& parent=w.descendants[slot-2];
                if(parent.health&&parent.x==child.x&&parent.y==child.y)
                    recipient[slot]=child.id;
            }
        }
    }
};
inline bool reserve(const hides::Store& s,const World& w,const discovery::State& k,const Citizen& c,
        const founder_policy::Sanctuary* sanctuary,Requests& requests,
        std::uint64_t& reserved,std::uint64_t& recipient,std::uint64_t market=0) noexcept {
    if(reserved||!eligible(w,k,c,sanctuary))return false;
    const auto tile=unsigned(c.y)*width+c.x;
    if(!plan(s,tile,w.tiles[tile].stone).ready)return false;
    requests.build(w,sanctuary);
    const auto slot=live_slot(w,c.id);
    if(slot>=live_capacity)return false;
    const auto* child=live_citizen(w,requests.recipient[slot]);
    if(child&&family(w,c,*child)&&child->x==c.x&&child->y==c.y&&needs(w,*child,sanctuary))
        recipient=child->id;
    else if(needs(w,c,sanctuary))recipient=c.id;
    else if(market){
        // Existing staffed store is a cooperative supply point. No free
        // production or assumption of a currency or political authority.
        for(std::size_t i=0;i<w.descendant_count;++i){
            const auto& customer=w.descendants[i];
            if(customer.x==c.x&&customer.y==c.y&&needs(w,customer,sanctuary)&&
               (!recipient||customer.id<recipient))recipient=customer.id;
        }
        if(!recipient)return false;
    }else return false;
    reserved=c.id;return true;
}
template<class Lots> inline void take(Lots& lots,std::uint16_t& count,unsigned at) noexcept {
    if(--lots[at].units)return;
    for(unsigned i=at+1;i<count;++i)lots[i-1]=lots[i];
    lots[--count]={};
}
// Shared abstract material assembly, used by civilian and protective outputs.
// The admitted producer increments exactly one output counter after success.
inline bool consume_assembly(hides::Store& s,unsigned tile,const Inputs& p) noexcept {
    if(!p.ready||p.hide>=s.prepared_count||p.binding>=s.bindings.count||
       s.prepared[p.hide].tile!=tile||s.bindings.lots[p.binding].tile!=tile||
       !s.prepared[p.hide].units||!s.bindings.lots[p.binding].units||
       s.bindings.consumed==UINT64_MAX||!material_tools::use(s.tools,tile))return false;
    take(s.prepared,s.prepared_count,p.hide);
    take(s.bindings.lots,s.bindings.count,p.binding);
    ++s.bindings.consumed;return true;
}
inline bool commit(hides::Store& s,World& w,const discovery::State& k,Citizen& c,
        const founder_policy::Sanctuary* sanctuary,std::uint64_t recipient,std::uint64_t market=0) noexcept {
    if(!w.tick||!eligible(w,k,c,sanctuary)||!hides::valid(s,w.tick))return false;
    const auto slot=live_slot(w,recipient);
    if(slot<2||slot>=live_capacity)return false;
    auto& wearer=w.descendants[slot-2];
    if(wearer.x!=c.x||wearer.y!=c.y||!needs(w,wearer,sanctuary)||
       (wearer.id!=c.id&&!family(w,c,wearer)&&!market))return false;
    const auto market_issue=wearer.id!=c.id&&!family(w,c,wearer)?market:0;
    const auto tile=unsigned(c.y)*width+c.x;
    auto& stone=w.tiles[tile].stone;
    const auto p=plan(s,tile,stone);
    const auto known=technology_effects::retained(k,c,discovery::clothing);
    if(!p.ready||!known.community||!known.level||!sink)return false;
    const auto before=stone;
    const auto tool_before=s.tools.remaining[tile];
    // A separate paid craft creates the finite implement; assembly wears it.
    return career::registry::admit_paid_task(career::registry::Role::material_processor,c,w.tick,[&]() noexcept {
        if(!tool_before){
            if(!material_tools::craft(s.tools,tile,stone))return false;
            c.action=Action::process_material;
            sink(context,{w.tick,c.id,known.community,s.garments_made,0,0,0,tile,before,stone,
                tool_before,s.tools.remaining[tile],true});
            return true;
        }
        // Repair at the last remaining usable action, when material exists.
        // Otherwise use the remaining action and replace when worn out.
        if(tool_before==1&&material_tools::can_repair(s.tools,tile,stone)){
            if(!material_tools::repair(s.tools,tile,stone))return false;
            c.action=Action::process_material;
            sink(context,{w.tick,c.id,known.community,s.garments_made,0,0,0,tile,before,stone,
                tool_before,s.tools.remaining[tile],false,true,0});
            return true;
        }
        if(!consume_assembly(s,tile,p))return false;
        ++s.garments_made;
        ++c.garment.made;wearer.garment.issued=w.tick;++wearer.garment.received;
        c.action=Action::process_material;
        sink(context,{w.tick,c.id,known.community,s.garments_made,c.garment.made,
            wearer.id,wearer.garment.received,tile,before,stone,tool_before,s.tools.remaining[tile],false,false,market_issue});
        return true;
    });
}
}
