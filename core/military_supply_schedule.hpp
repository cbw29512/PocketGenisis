#pragma once
#include "military_admission.hpp"

namespace genesis::military::supply {
// One paid delivery step per world tick. Move an actual manufactured
// unissued basic item toward an existing soldier needing replacement,
// or a consenting qualified resident. No free
// teleportation, new stock, duplicate ration debit or recruitment credit.
inline bool advance(World& w,const discovery::State& knowledge,
        const construction::State& sites,const multi_field::State& farms,
        const housing::State& homes,const infrastructure::Responsibilities& shelters,
        equipment::Book& stock,const founder_policy::Sanctuary* sanctuary,
        population::Policy policy={}) noexcept {
    if(!project_labor::active||!work_accident::available()||
       !stock.count||stock.count>stock.assets.size())return false;
    population::RegionalCounts totals{};bool counted=false;
    for(unsigned i=0;i<construction::store_count;++i){
        const auto& office=food_council::at(farms,i);
        if(!office.mandate_since||!office.store||!office.chair)continue;
        const auto* chair=live_citizen(w,office.chair);
        if(!chair)continue;
        const auto term=polity::authority_term(w,knowledge,sites,farms,homes,
            *chair,office.store,sanctuary);
        if(!term.organization||!mandate::for_term(farms,term))continue;
        // Procurement bounds ordinary unissued stock. Consider the oldest
        // eligible basic asset only, with stable ID ordering.
        const equipment::Asset* item=nullptr;
        for(unsigned j=0;j<stock.count;++j){
            const auto& a=stock.assets[j];
            if(!a.holder&&a.kind==equipment::Kind::basic&&a.producer&&
               a.production_community&&a.condition>1&&a.organization==term.organization&&
               a.changed_tick<w.tick&&a.tile<w.tiles.size()){
                item=&a;break;
            }
        }
        if(!item)continue;
        const Citizen* target=nullptr;unsigned nearest=width+height;
        // Existing forces receive replacement priority, even when no
        // additional recruitment is permitted. All current service and
        // custody checks remain mandatory at the eventual exchange.
        for(unsigned j=0;j<stock.count;++j){
            const auto& worn=stock.assets[j];
            if(!worn.holder||worn.kind!=equipment::Kind::basic||worn.condition!=1||
               worn.organization!=term.organization||worn.changed_tick>=w.tick)continue;
            const auto* soldier=live_citizen(w,worn.holder);
            if(!soldier||!service::runtime_admitted(soldier->military_service)||
               service::current_asset(soldier->military_service)!=worn.id||
               soldier->military_service.organization!=term.organization||
               !labor::eligible(w,*soldier,sanctuary)||is_ill(*soldier)||
               !land_walkable(w,soldier->x,soldier->y)||
               polity::membership(w,sites,farms,homes,*soldier).polity!=term.organization)continue;
            const auto distance=unsigned(std::abs(int(soldier->x)-int(item->tile%width))+
                                         std::abs(int(soldier->y)-int(item->tile/width)));
            if(distance<nearest){target=soldier;nearest=distance;}
        }
        const bool replacement=target!=nullptr;
        if(!replacement){
            if(!counted){totals=population::regional_counts(w,sites,farms,homes,sanctuary);counted=true;}
            if(!population::vacancy(totals.for_organization(term.organization),policy))continue;
        }
        for(unsigned n=0;!replacement&&n<w.descendant_count;++n){
            const auto& c=w.descendants[n];
            if(c.x>=width||c.y>=height||!discovery::available(c)||
               !portable::ration_ready(c,w.tick)||!land_walkable(w,c.x,c.y))continue;
            const auto distance=unsigned(std::abs(int(c.x)-int(item->tile%width))+
                                         std::abs(int(c.y)-int(item->tile/width)));
            if(distance>=nearest)continue;
            const auto consent=labor::prepare_voluntary_enlistment(w,knowledge,sites,farms,
                homes,shelters,*chair,c,term.organization,sanctuary,
                recruitment::provisional_policy(c.combat_inclination));
            if(!consent.consent.accepted||!consent.consent.effective_strength||
               !consent.consent.inclination)continue;
            target=&c;nearest=distance;
            if(!distance)break;
        }
        // Preserve local stock for direct replacement or admission.
        if(!target||!nearest)continue;
        for(unsigned n=0;n<w.descendant_count;++n){
            auto& worker=w.descendants[n];
            if(worker.id==target->id||worker.id==chair->id||
               worker.x!=item->tile%width||worker.y!=item->tile/width||
               !founder_policy::may_work(worker,w.tick)||!discovery::available(worker)||
               project_labor::blocked(w,worker.id)||
               !labor::civilian_release_ready(knowledge,sites,farms,shelters,worker.id)||
               (worker.career_time.occupation&&worker.career_time.occupation!=
                unsigned(career::registry::Role::material_processor)))continue;
            auto probe=worker;
            if(!move_toward(w,probe,target->x,target->y))continue;
            const auto destination=unsigned(probe.y)*width+probe.x;
            if(labor::deliver_equipment(w,knowledge,sites,farms,homes,stock,*chair,worker,
                   term.organization,item->id,destination,sanctuary))return true;
        }
    }
    return false;
}
}
