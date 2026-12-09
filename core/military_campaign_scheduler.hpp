#pragma once
#ifndef PG_LAB_MVP_WIRING_EXPERIMENT
#error "Strategic scheduling requires the unified laboratory profile"
#endif
#include "military_political.hpp"

namespace genesis::military::campaign {
// Controlled abstract civilization event policy. A missing or invalid
// policy cannot silently introduce a new world-event probability.
struct Policy {
    std::uint64_t interval{};
    probability::BasisPoints baseline{};
    std::int64_t modifier{};
    deployment::Policy deployment{};
    consequences::Policy consequences{};
    political::Policy peace{};
};
inline bool valid(const Policy& p) noexcept {
    return p.interval&&p.baseline>=10&&p.baseline<probability::full&&
        deployment::valid(p.deployment)&&consequences::valid(p.consequences)&&
        p.peace.duration&&p.peace.initiator>=10&&p.peace.initiator<probability::full&&
        p.peace.defender>=10&&p.peace.defender<probability::full;
}
struct Phase {
    std::uint64_t tick{};
    std::vector<std::uint64_t> eligible;
};
inline bool due(const Policy* p,std::uint64_t tick) noexcept {
    return p&&valid(*p)&&tick&&tick%p->interval==0;
}
// Capture stable eligible IDs while the real shared claims are still
// valid. No slot number survives the subsequent mortality compaction.
inline bool capture(Phase& phase,const equipment::Stock& stock,const World& w,
        const Policy* policy,const founder_policy::Sanctuary* eden) noexcept {
    phase.tick=0;phase.eligible.clear();
    if(!due(policy,w.tick)||!stock.count)return true;
    if(!project_labor::active||!eden||!founder_policy::valid(*eden)||
       stock.count>equipment::capacity)return false;
    try {
        phase.eligible.reserve(stock.count);
        for(unsigned i=0;i<stock.count;++i){
            const auto& asset=stock.assets[i];
            if(asset.kind!=equipment::Kind::primitive||!asset.holder)continue;
            const auto* c=live_citizen(w,asset.holder);service::Book staged{};
            if(c&&command::ready(w,*c,*eden)&&labor::prepare(w,*c,false,eden,staged))
                phase.eligible.push_back(c->id);
        }
        std::sort(phase.eligible.begin(),phase.eligible.end());
        if(std::adjacent_find(phase.eligible.begin(),phase.eligible.end())!=phase.eligible.end())
            return false;
        phase.tick=w.tick;return true;
    }catch(...){return false;}
}
// Use an existing physical reserve and surface food stock. This is a
// provisional opportunity predicate, not a calibrated cause of war.
// A stocked source or nonlocal counterpart never passes this gate.
template<class Farms>
inline bool pressure(const World& w,const construction::State& sites,
        const storage::State& reserve,const Farms& farms,unsigned source,unsigned target) noexcept {
    if(source>=strategic::offices||target>=strategic::offices||source==target)return false;
    const auto& a=sites.sites[construction::store_slot(source)];
    const auto& b=sites.sites[construction::store_slot(target)];
    if(a.stage!=construction::Stage::complete||b.stage!=construction::Stage::complete||
       a.tile>=w.tiles.size()||b.tile>=w.tiles.size()||a.started==b.started||
       a.started!=food_council::at(farms,source).store||
       b.started!=food_council::at(farms,target).store||
       !farm_distribution::accessible(w,a.tile)||!farm_distribution::accessible(w,b.tile))return false;
    const auto distance=static_cast<unsigned>(std::abs(int(a.tile%width)-int(b.tile%width))+
                        std::abs(int(a.tile/width)-int(b.tile/width)));
    return distance<=workplace_responsibility::local_radius&&
        !storage::local_state(reserve,source).balance&&
        w.tiles[a.tile].food<farm_distribution::reserve&&
        w.tiles[b.tile].food>farm_distribution::reserve;
}
// Hold only real eligible members on a due tick with a physical
// opportunity. Ordinary duty cannot spend those actions before capture
// is used. No opportunity means no reservation or deferred routine work.
template<class Farms>
inline bool reserve_opportunity(Phase& phase,const equipment::Stock& stock,const World& w,
        const construction::State& sites,const storage::State& reserve,const Farms& farms,
        const Policy* policy,const founder_policy::Sanctuary* eden,
        project_labor::Scope& claims) noexcept {
    phase.tick=0;phase.eligible.clear();
    if(!due(policy,w.tick)||!stock.count)return true;
    std::array<bool,strategic::offices> involved{};
    for(unsigned a=0;a<strategic::offices;++a)
        for(unsigned b=0;b<strategic::offices;++b)
            if(pressure(w,sites,reserve,farms,a,b)){involved[a]=involved[b]=true;}
    if(std::none_of(involved.begin(),involved.end(),[](bool x){return x;}))return true;
    if(!capture(phase,stock,w,policy,eden))return false;
    phase.eligible.erase(std::remove_if(phase.eligible.begin(),phase.eligible.end(),
        [&](std::uint64_t id) noexcept {
            const auto* c=live_citizen(w,id);
            if(!c)return true;
            for(unsigned i=0;i<strategic::offices;++i)
                if(involved[i]&&food_council::at(farms,i).store==c->military_service.organization)
                    return false;
            return true;
        }),phase.eligible.end());
    for(const auto id:phase.eligible)claims.reserve(w,id);
    return true;
}
// Close the old slot claims before calling. Rebuild exclusion claims
// using surviving IDs, recheck actual authority, then run at most one
// proposal per due tick. A committed deployment must receive its actual
// effects in this tick or the enclosing engine fails closed.
template<class Farms>
inline bool finish(const Phase& phase,const Policy* policy,strategic::Book& decisions,
        deployment::Book& paid,consequences::Book& effects,equipment::Stock& stock,
        World& w,discovery::State& knowledge,const construction::State& sites,
        const storage::State& reserve,Farms& farms,const housing::State& homes,
        injury::runtime::Registry& wounds,const founder_policy::Sanctuary* eden) noexcept {
    if(!phase.tick)return true;
    if(project_labor::active||phase.tick!=w.tick||!due(policy,w.tick)||
       !eden||!founder_policy::valid(*eden)||!std::is_sorted(phase.eligible.begin(),phase.eligible.end())||
       paid.records.size()!=effects.records.size()||policy->peace.duration>UINT64_MAX-w.tick)return false;
    if(phase.eligible.empty())return true;
    if(!equipment::reconcile_deaths(stock,w,eden)||
       !food_council::reconcile(w,knowledge,sites,farms,eden))return false;
    std::size_t index=paid.records.size();
    bool proposed=false;
    {
        project_labor::Scope claims;
        std::array<bool,strategic::offices> available{};
        for(unsigned i=0;i<stock.count;++i){
            const auto& asset=stock.assets[i];
            if(asset.kind!=equipment::Kind::primitive||!asset.holder)continue;
            const auto* c=live_citizen(w,asset.holder);
            service::Book staged{};
            if(!c||!std::binary_search(phase.eligible.begin(),phase.eligible.end(),asset.holder)||
               !command::ready(w,*c,*eden)||!labor::prepare(w,*c,false,eden,staged)){
                claims.reserve(w,asset.holder);continue;
            }
            for(unsigned office=0;office<strategic::offices;++office)
                if(food_council::at(farms,office).store==asset.organization)available[office]=true;
        }
        for(unsigned source=0;source<strategic::offices&&!proposed;++source){
            if(!available[source])continue;
            for(unsigned target=0;target<strategic::offices;++target){
                if(!pressure(w,sites,reserve,farms,source,target))continue;
                if(!strategic::decide(decisions,stock,w,knowledge,sites,farms,homes,
                    source,target,policy->baseline,policy->modifier,eden))continue;
                proposed=true;
                if(strategic::approved(decisions.history.back().decision)&&
                   !deployment::commit(paid,decisions,stock,w,knowledge,sites,farms,homes,
                       source,target,policy->deployment,eden))return false;
                break;
            }
        }
    }
    if(paid.records.size()==index)return true; // no proposal or recorded refusal
    if(paid.records.size()!=index+1||
       !consequences::apply(effects,paid,decisions,w,stock,wounds,policy->consequences,eden)||
       !economy::reconciles_current(w,paid,effects))return false;
    // Shared mortality can invalidate a chair or knowledge holder.
    discovery::reconcile_holders(w,knowledge);
    discovery::mirror_experiment(knowledge);
    if(!food_council::reconcile(w,knowledge,sites,farms,eden))return false;
    const auto* entry=strategic::entry(decisions,paid.records[index].decision);
    if(!entry)return false;
    const auto& a=food_council::at(farms,entry->pair/strategic::offices);
    const auto& b=food_council::at(farms,entry->pair%strategic::offices);
    // Loss of an institution is not fabricated consent.
    if(!a.chair||!b.chair||a.store!=entry->decision.initiator||
       b.store!=entry->decision.defender)return true;
    return political::review(decisions,paid,effects,w,knowledge,sites,farms,homes,index,policy->peace,eden);
}
}
