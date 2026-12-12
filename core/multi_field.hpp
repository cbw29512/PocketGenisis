#pragma once
#ifndef PG_MULTI_FIELD_PROBE
#error "Multi-field farming requires its isolated profile"
#endif
#include "irrigation.hpp"
#ifdef PG_LAB_FARM_POSITION_EXPERIMENT
#include "farm_responsibility.hpp"
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
#include "food_council.hpp"
#include "career_equal_choice.hpp"
#include "polity_hostility_state.hpp"
#endif
#endif
#ifdef PG_FARM_APPRENTICE_PROBE
#ifndef PG_MORTAL_FARMING_PROBE
#error "Apprenticeship requires existing mortal farming"
#endif
#include "farm_apprenticeship.hpp"
#endif

namespace genesis::multi_field {
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
inline constexpr unsigned scheduling_version=19;
// Continuous observed support from an existing staffed food store.
struct SupportWindow {std::uint64_t site{},manager{},since{},withdrawn_at_start{};};
#endif
struct State {
    std::array<agriculture::State,construction::field_count> crops{};
#ifdef PG_LAB_FARM_POSITION_EXPERIMENT
    farm_responsibility::Positions roles{};
    workplace_responsibility::Position storekeeper{},herder{};
    std::array<workplace_responsibility::Position,construction::extra_stores> extra_storekeepers{};
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    std::array<workplace_responsibility::Position,construction::extra_enclosures> extra_herders{};
#endif
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    food_council::State council{};
    std::array<food_council::State,construction::extra_stores> extra_councils{};
    food_barter::State market{};
    polity_hostility::State hostility{};
    std::array<SupportWindow,construction::store_count> support_windows{};
#endif
#endif
};
#ifdef PG_LAB_FARM_POSITION_EXPERIMENT
template<class S> inline auto& store_position(S& s,unsigned i) noexcept {
    return i?s.extra_storekeepers[i-1]:s.storekeeper;
}
template<class S> inline auto& herder_position(S& s,unsigned i) noexcept {
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    return i?s.extra_herders[i-1]:s.herder;
#else
    (void)i;return s.herder;
#endif
}
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
// Actual existing storekeeper, working at the completed physical site.
inline std::uint64_t material_market(const World& w,const discovery::State& knowledge,
        const construction::State& sites,const State& s,const Citizen& worker) noexcept {
    if(worker.x>=width||worker.y>=height)return 0;
    for(unsigned i=0;i<construction::store_count;++i){
        const auto slot=construction::store_slot(i);
        const auto& site=sites.sites[slot];const auto& p=store_position(s,i);
        if(p.manager==worker.id&&site.stage==construction::Stage::complete&&site.started&&
           site.tile==construction::location(worker)&&
           workplace_responsibility::valid(w,knowledge,site,p,career::registry::Role::storekeeper))
            return site.started;
    }
    return 0;
}
#endif
inline bool has_primary(const State& s,std::uint64_t id) noexcept {
    if(!id)return false;
    for(unsigned i=0;i<construction::enclosure_count;++i)if(herder_position(s,i).manager==id)return true;
    for(unsigned i=0;i<construction::store_count;++i)if(store_position(s,i).manager==id)return true;
    for(const auto& r:s.roles)if(r.manager==id)return true;
    return false;
}
inline bool unique_primary(const State& s) noexcept {
    for(unsigned i=0;i<construction::store_count;++i){
        const auto id=store_position(s,i).manager;
        if(!id)continue;
        for(unsigned j=0;j<construction::enclosure_count;++j)if(id==herder_position(s,j).manager)return false;
        for(unsigned j=0;j<i;++j)if(store_position(s,j).manager==id)return false;
        for(const auto& r:s.roles)if(r.manager==id)return false;
    }
    for(unsigned i=0;i<construction::enclosure_count;++i){
        const auto id=herder_position(s,i).manager;
        if(!id)continue;
        for(unsigned j=0;j<i;++j)if(id==herder_position(s,j).manager)return false;
        for(const auto& r:s.roles)if(id==r.manager)return false;
    }
    return true;
}
#endif
inline bool valid(const State& s) noexcept {
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    for(const auto& window:s.support_windows){
        if(bool(window.site)!=bool(window.manager)||bool(window.site)!=bool(window.since)||
           (!window.site&&window.withdrawn_at_start)||
           (window.site&&(window.manager<3||window.site>window.since)))return false;
    }
#endif
    for(const auto& c:s.crops) if(!agriculture::valid(c)) return false;
    return true;
}
inline std::uint64_t harvests(const State& s) noexcept {
    std::uint64_t n=0;for(const auto& c:s.crops) n+=c.harvests;return n;
}
inline unsigned completed(const construction::State& sites) noexcept {
    unsigned n=0;
    for(unsigned i=0;i<construction::field_count;++i)
        n+=sites.sites[construction::field_slot(i)].stage==construction::Stage::complete;
    return n;
}
struct Work {
    const discovery::State& research;
    const construction::State& sites;
    const storage::State& reserve;
    const State& farms;
    settlement::State& home;
    std::uint64_t cadence;
    mutable std::uint64_t chosen{};
    mutable unsigned selected{};
#ifdef PG_FARM_APPRENTICE_PROBE
    mutable std::uint64_t apprentice{};
#endif
    const founder_policy::Sanctuary* sanctuary{};
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    mutable bool council_selected{};
    // One exclusive reservation per physical field, not per world.
    mutable std::array<std::uint64_t,construction::field_count> field_workers{};
    mutable std::array<bool,construction::field_count> field_council{};
    // Reserve the same existing field claim for either scheduler path.
    bool claim_field(const Citizen& c,unsigned field,bool coordinated) const noexcept {
        if(field>=field_workers.size()||field_workers[field])return false;
        field_workers[field]=c.id;field_council[field]=coordinated;
        if(!chosen){chosen=c.id;selected=field;council_selected=coordinated;}
        return true;
    }
    // A local, immediately executable vacant farm is a competing work
    // offer. Do not advertise remote travel, another worker's job or
    // hypothetical production as an available paid action.
    unsigned local_farm_offer(const World& w,const Citizen& c,unsigned& pressure) const noexcept {
        pressure=0;
        if(c.id<3||has_primary(farms,c.id)||discovery::is_researcher(research,c.id)||
           !agriculture::eligible_worker(w,research,c))return construction::field_count;
        career::EqualChoices<construction::field_count> ties{};
        for(unsigned i=0;i<construction::field_count;++i){
            const auto slot=construction::field_slot(i);
            if(field_workers[i]||sites.sites[slot].tile!=construction::location(c))continue;
            const auto task=agriculture::task(w,sites,farms.crops[i],w.tick+1,slot);
            const auto need=agriculture::role_for_task(task)==career::registry::Role::farm_logistics?
                agriculture::logistics_pressure(w,sites,slot,task):
                food_council::vacancy_pressure(w,sites,reserve,farms,i,task);
            if(!need||need<pressure)continue;
            if(need>pressure){pressure=need;ties.clear();}
            ties.add(i);
        }
        return ties.select(w.seed,c.id,w.tick+1,UINT64_C(0x4641524d4f464652),construction::field_count);
    }
#endif
    bool productive(const World& w,Citizen& c) const noexcept {
#ifndef PG_LAB_MVP_WIRING_EXPERIMENT
        if(storage::ReserveWork{research,sites,reserve,cadence,sanctuary}(w,c)) return true;
        if(discovery::economy_paused(research,&w,sanctuary)||construction::active(sites)>=0) {
#ifdef PG_IRRIGATION_PROBE
            return farm_planning::seek(w,research,sites,c);
#else
            return false;
#endif
        }
#endif
#ifdef PG_IRRIGATION_PROBE
        if(farm_planning::seek(w,research,sites,c)) return true;
#endif
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
        if(!discovery::is_researcher(research,c.id)&&agriculture::eligible_worker(w,research,c)) {
#else
        if(!chosen&&agriculture::eligible_worker(w,research,c)) {
#endif
#ifdef PG_LIVESTOCK_PROBE
            // A known completed workplace is a bounded catalog lookup,
            // not a local exploration search. Walk back even from far away.
            int best=width+height,ready=-1;
#else
            int best=settlement::home_radius+1,ready=-1;
#endif
 #ifdef PG_LAB_MVP_WIRING_EXPERIMENT
            bool preferred=false;
            unsigned best_pressure=0;
            bool best_incumbent=false;
            career::EqualChoices<construction::field_count> ties{};
            const bool free_worker=!has_primary(farms,c.id);
#endif
            for(unsigned i=0;i<construction::field_count;++i) {
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
                if(field_workers[i])continue;
#endif
                const auto slot=construction::field_slot(i);
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
                if(!farm_distribution::accessible(w,sites.sites[slot].tile))continue;
#endif
                const auto task=agriculture::task(w,sites,farms.crops[i],w.tick+1,slot);
                if(task==agriculture::Task::none) continue;
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
                const bool priority=food_council::priority(w,sites,reserve,farms,c,i,task);
                // Council work remains highest priority. A free worker
                // favors a real vacant farm serving a depleted reserve.
                // No new job, paid tick or council credit is invented.
                const auto vacancy=free_worker?
                    food_council::vacancy_demand(w,sites,reserve,farms,i):food_council::VacancyDemand{};
                // The fallback must not recruit into an otherwise vacant plot
                // when its local reserve already has enough edible food.
                if(vacancy.stocked&&agriculture::role_for_task(task)==career::registry::Role::farmer)
                    continue;
                const unsigned pressure=priority?career::scale+1:
                    (agriculture::role_for_task(task)==career::registry::Role::farm_logistics&&free_worker?
                     agriculture::logistics_pressure(w,sites,slot,task):
                     (task==agriculture::Task::plant||task==agriculture::Task::tend||
                      task==agriculture::Task::harvest?vacancy.pressure:0u));
                if(pressure<best_pressure)continue;
                if(pressure>best_pressure){best=width+height;best_pressure=pressure;preferred=priority;ties.clear();best_incumbent=false;}
#endif
                const auto tile=sites.sites[slot].tile;
                const int d=std::abs(int(c.x)-int(tile%width))+std::abs(int(c.y)-int(tile/width));
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
                const bool incumbent=farms.roles[i].manager==c.id;
                if(d<best||(d==best&&incumbent&&!best_incumbent)){
                    best=d;best_incumbent=incumbent;ties.clear();
                }
                if(d==best&&incumbent==best_incumbent)ties.add(i);
#else
                if(d<best
#ifdef PG_LAB_FARM_POSITION_EXPERIMENT
                   ||(d==best&&farms.roles[i].manager==c.id)
#endif
                   ) {best=d;ready=int(i);}
#endif
            }
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
            const auto selected_field=ties.select(w.seed,c.id,w.tick+1,
                UINT64_C(0x4641524d54494531),construction::field_count);
            if(selected_field<construction::field_count)ready=int(selected_field);
#endif
            if(ready>=0) {
                if(!best) {
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
                    return claim_field(c,unsigned(ready),preferred);
#else
                    chosen=c.id;selected=unsigned(ready);
#endif
                    return true;}
                if(c.hunger<=8&&c.thirst<=8) {
                    const auto tile=sites.sites[construction::field_slot(unsigned(ready))].tile;
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
                    return move_toward(w,c,tile%width,tile/width);
#else
                    move_toward(w,c,tile%width,tile/width);return true;
#endif
                }
            }
        }
        return false;
    }
    // Separate work from idle locality so other actual economic tasks
    // can precede optional wandering/return-home without copying crop logic.
    bool locality(const World& w,Citizen& c) const noexcept {
#ifdef PG_FARM_APPRENTICE_PROBE
        if(!apprentice&&apprenticeship::seek(w,c,research,sites,farms,chosen,selected)){
            apprentice=c.id;return true;
        }
#endif
        if(agriculture::eligible_worker(w,research,c)&&c.hunger<=8&&c.thirst<=8) {
#ifdef PG_LIVESTOCK_PROBE
            int best=width+height,near=-1;
#else
            int best=settlement::home_radius+1,near=-1;
#endif
            for(unsigned i=0;i<construction::field_count;++i) {
                const auto slot=construction::field_slot(i);
                if(!agriculture::viable_tending(w,sites,farms.crops[i],w.tick+1,slot)) continue;
                const auto tile=sites.sites[slot].tile;
                const int d=std::abs(int(c.x)-int(tile%width))+std::abs(int(c.y)-int(tile/width));
                if(d<best) {best=d;near=int(i);}
            }
            if(near>=0&&best>=agriculture::tending_radius) {
                const auto tile=sites.sites[construction::field_slot(unsigned(near))].tile;
                move_toward(w,c,tile%width,tile/width);return true;
            }
        }
        return settlement::return_home(w,sites,c,home);
    }
    bool operator()(const World& w,Citizen& c) const noexcept {
        if(productive(w,c)) return true;
        if(discovery::economy_paused(research,&w,sanctuary)||construction::active(sites)>=0) return false;
        return locality(w,c);
    }
};
// Extended work policies retain the existing selected crop transaction.
template<class Policy,class Food,class Renewal,class Validate=decltype(&valid_population),class OldAge=ExistingOldAge>
inline bool step_with_renewal(World& w,discovery::State& research,construction::State& sites,
                 storage::State& reserve,shelter::State& sheltered,
                 State& farms,irrigation::State& water,
                 Production& p,discovery::Event& re,construction::Event& ce,std::uint64_t cadence,
                 const Policy& policy,const Food& food,const Renewal& renewal,
                 const shelter::ServiceSlots* shelter_slots=nullptr,const Validate& validate=valid_population,
                  const OldAge& old_age={}) noexcept {
    const bool busy=discovery::economy_paused(research)||construction::active(sites)>=0;
    const auto deposits=reserve.deposited;
    if(!storage::step_with_policies(w,research,sites,reserve,p,re,ce,cadence,
        food,shelter::Recovery{sites,sheltered,{},shelter_slots},
        policy,renewal,validate,old_age)) return false;
    if(policy.chosen&&!busy&&!discovery::economy_paused(research)&&construction::active(sites)<0&&
       re.kind==discovery::EventKind::none&&ce.kind==construction::EventKind::none&&deposits==reserve.deposited) {
        const auto i=policy.selected;
        const auto before=farms.crops[i].food;
        // Resolve stable identity again after mortality and birth compaction.
        const auto slot=live_slot(w,policy.chosen);
        if(slot<live_capacity){
            auto& worker=slot<2?w.founders[slot]:w.descendants[slot-2];
            if(agriculture::work(w,research,sites,farms.crops[i],worker,
               construction::field_slot(i))==agriculture::Task::harvest) p.food+=farms.crops[i].food-before;
        }
    }
    irrigation::transfer(w,sites,water);
    for(unsigned i=0;i<construction::field_count;++i)
        agriculture::recover_soil(w,sites,farms.crops[i],construction::field_slot(i));
    return true;
}
template<class Policy,class Food>
inline bool step_with_food_policy(World& w,discovery::State& research,construction::State& sites,
                 storage::State& reserve,shelter::State& sheltered,
                 State& farms,irrigation::State& water,
                 Production& p,discovery::Event& re,construction::Event& ce,std::uint64_t cadence,
                 const Policy& policy,const Food& food) noexcept {
    return step_with_renewal(w,research,sites,reserve,sheltered,farms,water,p,re,ce,cadence,
                            policy,food,agriculture::Renewal{sites});
}
template<class Policy>
inline bool step_with_policy(World& w,discovery::State& research,construction::State& sites,
                 storage::State& reserve,cooking::State& cooked,shelter::State& sheltered,
                 State& farms,irrigation::State& water,
                 Production& p,discovery::Event& re,construction::Event& ce,std::uint64_t cadence,
                 const Policy& policy) noexcept {
    return step_with_food_policy(w,research,sites,reserve,sheltered,farms,water,p,re,ce,cadence,
                                 policy,cooking::MealPolicy{research,sites,reserve,cooked});
}
inline bool step(World& w,discovery::State& research,construction::State& sites,
                 storage::State& reserve,cooking::State& cooked,shelter::State& sheltered,
                 settlement::State& home,State& farms,irrigation::State& water,
                 Production& p,discovery::Event& re,construction::Event& ce,std::uint64_t cadence) noexcept {
    return step_with_policy(w,research,sites,reserve,cooked,sheltered,farms,water,p,re,ce,cadence,
                            Work{research,sites,reserve,farms,home,cadence});
}
}
