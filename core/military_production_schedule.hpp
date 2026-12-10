#pragma once
#include "military_production.hpp"
#include "military_population.hpp"

namespace genesis::military::production {
// Conservative laboratory procurement policy: at most one paid output
// across the world per tick and one unissued item of each supported kind per polity.
// An explicit current mandate and a real candidate are necessary, but
// neither is consent or service admission. Civilian work goes first.
inline bool advance(World& w,const discovery::State& knowledge,
        const construction::State& sites,const multi_field::State& farms,
        const housing::State& homes,const infrastructure::Responsibilities& shelters,
        hides::Store& stock,equipment::Book& gear,
        const founder_policy::Sanctuary* sanctuary,Receipt& receipt,
        population::Policy population_policy={}) noexcept {
    receipt={};
    if(!project_labor::active||!work_accident::available()||
       !stock.prepared_count||!stock.bindings.count||gear.count>=gear.assets.size())return false;
    population::RegionalCounts totals{};bool counted=false;
    for(unsigned i=0;i<construction::store_count;++i){
        const auto& office=food_council::at(farms,i);
        if(!office.mandate_since||!office.store||!office.chair)continue;
        const auto* chair=live_citizen(w,office.chair);
        if(!chair)continue;
        const auto term=polity::authority_term(w,knowledge,sites,farms,homes,
            *chair,office.store,sanctuary);
        if(!term.organization||!mandate::for_term(farms,term))continue;
        if(!counted){totals=population::regional_counts(w,sites,farms,homes,sanctuary);counted=true;}
        const bool vacancy=population::vacancy(totals.for_organization(term.organization),population_policy);
        bool basic_supplied=false,protective_supplied=false;
        std::uint64_t replacement=0;
        std::bitset<live_capacity> equipped;
        for(unsigned n=0;n<gear.count;++n){
            const auto& a=gear.assets[n];
            if(a.organization!=term.organization)continue;
            if(!a.holder){
                if(a.kind==equipment::Kind::basic&&a.condition>1)basic_supplied=true;
                if(a.kind==equipment::Kind::protective)protective_supplied=true;
                continue;
            }
            const auto slot=live_slot(w,a.holder);
            if(slot<live_capacity)equipped.set(slot);
            if(a.kind==equipment::Kind::basic&&a.condition==1&&slot>=2&&slot<live_capacity){
                const auto& soldier=w.descendants[slot-2];
                if(soldier.health&&soldier.military_service.status==service::Status::active&&
                   service::current_asset(soldier.military_service)==a.id&&
                   polity::membership(w,sites,farms,homes,soldier).polity==term.organization)
                    replacement=soldier.id;
            }
        }
        if(basic_supplied&&protective_supplied)continue;
        // Existing soldiers need replacement even at the force ceiling.
        const bool replace_only=replacement&&!basic_supplied;
        if(!replace_only&&!vacancy)continue;
        std::uint64_t demand=replace_only?replacement:0;
        for(unsigned n=0;!demand&&n<w.descendant_count;++n){
            const auto& candidate=w.descendants[n];
            if(equipped.test(n+2)||!discovery::available(candidate)||
               !portable::ration_ready(candidate,w.tick))continue;
            if(labor::prepare_enlistment(w,knowledge,sites,farms,homes,shelters,
                    *chair,candidate,term.organization,sanctuary).pixel){
                demand=candidate.id;break;
            }
        }
        if(!demand)continue;
        if(replace_only)protective_supplied=true; // Only basic replacement satisfies this need.
        for(unsigned n=0;n<w.descendant_count;++n){
            auto& worker=w.descendants[n];
            if(worker.id==demand||worker.id==chair->id||!discovery::available(worker)||
               !founder_policy::may_work(worker,w.tick)||project_labor::blocked(w,worker.id)||
               !labor::civilian_release_ready(knowledge,sites,farms,shelters,worker.id)||
               (worker.career_time.occupation&&worker.career_time.occupation!=
                unsigned(career::registry::Role::material_processor))||
               ((basic_supplied||!capability(knowledge,worker,equipment::Kind::basic).level)&&
                (protective_supplied||!capability(knowledge,worker,equipment::Kind::protective).level))||
               worker.x>=width||worker.y>=height)continue;
            const auto tile=unsigned(worker.y)*width+worker.x;
            if(!stock.tools.remaining[tile]||
               !clothing::runtime::plan(stock,tile,w.tiles[tile].stone).ready)continue;
            // All physical, authority, material and labor gates are checked
            // again by the transaction; no speculative inventory reservation.
            // Stable initial procurement preference, not a combat bonus.
            const auto kind=!basic_supplied&&capability(knowledge,worker,equipment::Kind::basic).level?
                equipment::Kind::basic:equipment::Kind::protective;
            if(commit(w,knowledge,sites,farms,homes,stock,gear,*chair,worker,
                      term.organization,sanctuary,receipt,kind))return true;
        }
    }
    return false;
}
}
