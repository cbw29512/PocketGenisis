#pragma once
#include "food_store_state.hpp"
#include "career_role_registry.hpp"
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
#include "land_movement.hpp"
#include "portable_supplies.hpp"
#include "technology_effects.hpp"
#endif
#ifdef PG_LAB_CAREER_EVIDENCE
#include "food_work_evidence.hpp"
#include "technology_effects.hpp"
#endif

#ifdef PG_LAB_STORAGE_PRESERVATION_EXPERIMENT
#if !defined(PG_D1000_RESEARCH_PROBE) || !defined(PG_FOOD_BATCH_PROBE) || defined(ARDUINO) || defined(ESP_PLATFORM) || defined(PG_ELECROW_GENESIS_TRIAL)
#error "Storage preservation experiment requires host retained knowledge and timed batches"
#endif
#include "technology_effects.hpp"
#endif
namespace genesis::storage {
#if defined(PG_STORE_USE_PROBE) && !defined(PG_FOOD_BATCH_PROBE)
#error "Store utilization requires age-aware edible stock"
#endif
// A transaction always operates on one explicitly selected physical store
// and its own ledger. The singleton adapters preserve the old call sites.
inline bool can_deposit_at(const World& w,const construction::Site& site,const LocalState& s,const Citizen& c) noexcept {
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    if(s.deposited==UINT64_MAX)return false;
#endif
    return
#ifdef PG_RESERVE_GOAL_PROBE
        s.refilling&&s.balance+pending(s)<s.target&&
#endif
#ifdef PG_D1000_RESEARCH_PROBE
        founder_policy::may_work(c,w.tick)&&discovery::available(c)&&reachable_at(w,site,c)&&s.balance+pending(s)<capacity&&
#else
        c.id>=1&&c.id<=2&&discovery::available(c)&&reachable_at(w,site,c)&&s.balance+pending(s)<capacity&&
#endif
        w.tiles[construction::location(c)].food>local_surplus;
}
inline bool can_deposit(const World& w,const construction::State& sites,const State& s,const Citizen& c) noexcept {
    for(unsigned i=0;i<construction::store_count;++i)
        if(can_deposit_at(w,sites.sites[construction::store_slot(i)],local_state(s,i),c))return true;
    return false;
}
inline bool deposit_at(World& w,const construction::Site& site,
                    [[maybe_unused]] const construction::Site& fire,LocalState& s,Citizen& c,
                    const discovery::State* knowledge=nullptr) noexcept {
#ifdef PG_FOOD_BATCH_PROBE
    advance_local_batches(w.tick,s);
    if(!batches::room_in_time(w.tick,batches::fresh_life))return false;
#endif
    if(!can_deposit_at(w,site,s,c)) return false;
#ifdef PG_D1000_RESEARCH_PROBE
    if(!knowledge||!discovery::actor_knows(*knowledge,c,discovery::food_storage)) return false;
#endif
#ifdef PG_FOOD_DRYING_PROBE
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    const auto drying_level=technology_effects::retained(*knowledge,c,discovery::heat_drying).level;
    const auto drying_duration=batches::drying_time+batches::unified_dried_life(drying_level);
#else
    constexpr auto drying_duration=batches::drying_time+batches::dried_life;
#endif
    const bool dry=knowledge&&!pending(s)&&
#ifdef PG_D1000_RESEARCH_PROBE
        discovery::actor_knows(*knowledge,c,discovery::heat_drying)&&
#else
        (knowledge->known[c.id-1]&discovery::tech_bit(discovery::heat_drying))&&
#endif
        fire.stage==construction::Stage::complete&&fire.tile<w.tiles.size()&&
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
        farm_distribution::accessible(w,fire.tile)&&
#endif
        std::abs(int(c.x)-int(fire.tile%width))+std::abs(int(c.y)-int(fire.tile/width))<=1&&
        w.tiles[fire.tile].wood&&batches::room_in_time(w.tick,drying_duration);
#else
    constexpr bool dry=false;
#endif
    // One selected production method determines the career, retained
    // technology and evidence attribution. Keep the real material/stock
    // owner below; research alone creates neither output nor employment.
    [[maybe_unused]] const auto role=dry?career::registry::Role::food_preserver:
                                       career::registry::Role::storekeeper;
#ifdef PG_D1000_RESEARCH_PROBE
    [[maybe_unused]] const auto operation_technology=
#ifdef PG_FOOD_DRYING_PROBE
        dry?discovery::heat_drying:
#endif
        discovery::food_storage;
#endif
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    // Actual deadline for this new paid deposit; no extension of old lots.
    const auto duration=batches::unified_fresh_life(
        technology_effects::retained(*knowledge,c,operation_technology).level);
    if(!dry&&!batches::room_in_time(w.tick,duration))return false;
    const auto deadline=dry?0:w.tick+duration;
    const auto dried_deadline=dry?w.tick+drying_duration:0;
#endif
    const auto apply=[&]() noexcept {
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
        if(dry&&s.drying_fuel==UINT64_MAX)return false;
#endif
#ifdef PG_LAB_CAREER_EVIDENCE
        const auto source=construction::location(c);
        const auto workplace=dry?fire.tile:site.tile;
        const auto stocks=[&]() noexcept -> food_work::Stocks {
            return {w.tiles[source].food,s.balance,pending(s),dry?w.tiles[workplace].wood:0u,0};
        };
        const auto before=stocks();
#endif
#ifdef PG_FOOD_DRYING_PROBE
        if(dry){
            --w.tiles[fire.tile].wood;++s.drying_fuel;
            s.drying_ready=w.tick+batches::drying_time;
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
            s.drying_expiry=dried_deadline;
#endif
        }else
#endif
        {
#ifdef PG_FOOD_BATCH_PROBE
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
            if(!batches::add(s.lots,deadline))return false;
#else
            auto duration=batches::fresh_life;
#ifdef PG_LAB_STORAGE_PRESERVATION_EXPERIMENT
            duration=batches::improved_fresh_life(
                technology_effects::retained(*knowledge,c,discovery::food_storage).level);
            if(!batches::room_in_time(w.tick,duration))return false;
#endif
            if(!batches::add(s.lots,w.tick+duration))return false;
#endif
#endif
            ++s.balance;
        }
        --w.tiles[construction::location(c)].food;++s.deposited;
#ifdef PG_RESERVE_GOAL_PROBE
        s.refilling=goal::refill(s.refilling,s.balance,s.target);
#endif
#ifdef PG_LAB_CAREER_EVIDENCE
#ifdef PG_D1000_RESEARCH_PROBE
        const auto retained=technology_effects::retained(*knowledge,c,operation_technology);
        const auto community=retained.community;
        const auto level=retained.level;
#else
        constexpr unsigned community=0,level=0;
#endif
        food_work::record({w.tick,c.id,0,community,level,source,workplace,
            c.id>=3?unsigned(role):0u,
            dry?food_work::Task::start_drying:food_work::Task::deposit,before,stocks(),
            dry?fire.started:site.started,site.started,site.tile
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
            ,deadline,dried_deadline
#endif
            });
#endif
        return true;
    };
#ifdef PG_D1000_RESEARCH_PROBE
    if(c.id>=3)return career::registry::admit_paid_task(role,c,w.tick,apply);
#else
    (void)dry;(void)knowledge;
#endif
    return apply();
}
inline bool deposit(World& w,const construction::State& sites,State& s,Citizen& c,
                    const discovery::State* knowledge=nullptr) noexcept {
    for(unsigned i=0;i<construction::store_count;++i)
        if(deposit_at(w,sites.sites[construction::store_slot(i)],sites.sites[construction::campfire],
                      local_state(s,i),c,knowledge))return true;
    return false;
}
inline bool withdraw_at(World& w,const construction::Site& site,LocalState& reserve,
                        Citizen& recipient,const Citizen& provider) noexcept {
#ifdef PG_FOOD_BATCH_PROBE
        advance_local_batches(w.tick,reserve);
#endif
        // Shared fallback: caller has already attempted natural food at provider's tile.
        // Caregiver must be local to store and recipient; no remote transfers.
        if(!reserve.balance||recipient.hunger<12||recipient.action!=Action::idle||
           !reachable_at(w,site,provider)||distance_between(recipient,provider)>1
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
           ||recipient.x>=width||recipient.y>=height||
           !farm_distribution::accessible(w,construction::location(recipient))||
           w.tick==UINT64_MAX||reserve.withdrawn==UINT64_MAX||
           (recipient.id!=provider.id&&reserve.assisted==UINT64_MAX)
#endif
#ifdef PG_STORE_USE_PROBE
           ) return false;
#elif defined(PG_RESERVE_GOAL_PROBE)
           ||
           (w.tiles[construction::location(provider)].food&&
            (reserve.refilling||reserve.balance<=reserve.target/2))) return false;
#else
           ||w.tiles[construction::location(provider)].food) return false;
#endif
#ifdef PG_FOOD_BATCH_PROBE
        if(!batches::take(reserve.lots))return false;
#endif
        --reserve.balance;++reserve.withdrawn;
        if(recipient.id!=provider.id) ++reserve.assisted;
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
        food_work::record(food_work::Withdrawal{w.tick+1,site.started,recipient.id,provider.id,
            reserve.withdrawn,site.tile,construction::location(provider),construction::location(recipient),
            reserve.balance+1,reserve.balance});
#endif
        satisfy_need(recipient,false);return true;
}
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
inline bool issue_ration_at(World& w,const construction::Site& site,LocalState& reserve,
        Citizen& c) noexcept {
    if(c.id<3||!c.health||c.health<50||c.hunger>=12||c.thirst>=12||
       c.action!=Action::idle||c.carried.food||!portable::valid(c)||
       !portable::food_capacity(c,w.tick)||!valid_military_service(c,w.tick)||
       c.military_service.status!=military::service::Status::active||
       !military::service::runtime_admitted(c.military_service)||
       c.military_service.organization!=site.started||!site.started||
       !reachable_at(w,site,c)||w.tick==UINT64_MAX||
       w.supplies.gathered_food==UINT64_MAX||w.supplies.community_ration_food==UINT64_MAX||
       w.supplies.community_ration_food>w.supplies.gathered_food||reserve.withdrawn==UINT64_MAX||
       !valid_local(reserve))return false;
    // Stage expiry and the actual withdrawal; refused issues do not alter
    // the store. Keep at least the existing reserve policy's half target.
    auto next=reserve;
    advance_local_batches(w.tick,next);
    if(!next.balance||next.balance<=next.target/2||!next.lots.count||
       next.lots.expiry[0]<=w.tick+1)return false;
    const auto deadline=next.lots.expiry[0];
    if(!batches::take(next.lots))return false;
    --next.balance;++next.withdrawn;
    next.refilling=goal::refill(next.refilling,next.balance,next.target);
    if(!valid_local(next))return false;
    reserve=next;
    ++w.supplies.gathered_food;++w.supplies.community_ration_food;
    c.carried.food=1;c.carried.food_until=deadline;c.action=Action::gather;
    food_work::record(food_work::Withdrawal{w.tick+1,site.started,c.id,c.id,
        reserve.withdrawn,site.tile,construction::location(c),construction::location(c),
        reserve.balance+1,reserve.balance,deadline});
    return true;
}
#endif
struct ReserveFood {
    const construction::State& sites;
    State& reserve;
    bool operator()(World& w,Citizen& recipient,const Citizen& provider) const noexcept {
        for(unsigned i=0;i<construction::store_count;++i)
            if(withdraw_at(w,sites.sites[construction::store_slot(i)],local_state(reserve,i),recipient,provider))return true;
        return false;
    }
    void after_food(World&,Citizen&,const Citizen&) const noexcept {}
    bool operator()(World& w,Citizen& c) const noexcept {
        return (*this)(w,c,c);
    }
};
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
inline bool issue_service_ration(World& w,Citizen& c,const ReserveFood& policy) noexcept {
    for(unsigned i=0;i<construction::store_count;++i)
        if(issue_ration_at(w,policy.sites.sites[construction::store_slot(i)],
                           local_state(policy.reserve,i),c))return true;
    return false;
}
#endif
#ifdef PG_STORE_USE_PROBE
inline bool allow_portable_food_at(const World& w,const Citizen& c,
                      const construction::Site& site,const LocalState& s) noexcept {
    // Read-only check: expired or unfinished stock is not a meal.
    return !reachable_at(w,site,c)||!s.lots.count||s.lots.expiry[s.lots.count-1]<=w.tick;
}
inline bool allow_portable_food(const World& w,const Citizen& c,const ReserveFood& policy) noexcept {
    for(unsigned i=0;i<construction::store_count;++i)
        if(!allow_portable_food_at(w,c,policy.sites.sites[construction::store_slot(i)],
                                   local_state(policy.reserve,i)))return false;
    return true;
}
#endif
struct ReserveWork {
    const discovery::State& research;
    const construction::State& sites;
    const State& reserve;
    std::uint64_t cadence;
    const founder_policy::Sanctuary* sanctuary{};
    bool operator()(const World& w,const Citizen& c) const noexcept {
        if(construction::ReserveWork{research,sites,cadence,sanctuary}(w,c)) return true;
        if(discovery::economy_paused(research,&w,sanctuary)||construction::active(sites)>=0) return false;
        return can_deposit(w,sites,reserve,c)
#ifdef PG_D1000_RESEARCH_PROBE
            &&discovery::actor_knows(research,c,discovery::food_storage)
#endif
            ;
    }
};
template<class Food,class Recovery,class Work,class Renewal=NaturalFoodRenewal,class Validate=decltype(&valid_population),class OldAge=ExistingOldAge>
inline bool step_with_policies(World& w,discovery::State& research,construction::State& sites,State& reserve,
                 Production& p,discovery::Event& re,construction::Event& ce,std::uint64_t cadence,const Food& food,const Recovery& recovery,const Work& work,const Renewal& renewal={},const Validate& validate=valid_population,
                 const OldAge& old_age={}) noexcept {
#ifdef PG_FOOD_BATCH_PROBE
    advance_batches(w.tick,reserve);
#endif
#ifdef PG_RESERVE_GOAL_PROBE
    refresh_goal(w,sites,reserve);
#endif
    const bool busy=discovery::economy_paused(research)||construction::active(sites)>=0;
    if(!construction::step_with_policy(w,research,sites,p,re,ce,cadence,
            work,food,recovery,renewal,validate,old_age)) return false;
    if(!busy&&!discovery::economy_paused(research)&&construction::active(sites)<0&&
        re.kind==discovery::EventKind::none&&ce.kind==construction::EventKind::none) {
        // One discretionary deposit per world tick; no overlapping research/build work.
#ifdef PG_D1000_RESEARCH_PROBE
        for(std::size_t i=0;i<w.descendant_count;++i)
            if(deposit(w,sites,reserve,w.descendants[i],&research)) break;
#else
        for(auto& c:w.founders) if(deposit(w,sites,reserve,c,&research)) break;
#endif
    }
    spoil(w.tick,reserve);
#ifdef PG_RESERVE_GOAL_PROBE
    refresh_goal(w,sites,reserve);
#endif
    return true;
}
template<class Food,class Recovery=NoRecoveryBonus>
inline bool step_with_food(World& w,discovery::State& research,construction::State& sites,State& reserve,
                 Production& p,discovery::Event& re,construction::Event& ce,std::uint64_t cadence,const Food& food,const Recovery& recovery={}) noexcept {
    return step_with_policies(w,research,sites,reserve,p,re,ce,cadence,food,recovery,
                              ReserveWork{research,sites,reserve,cadence});
}
inline bool step(World& w,discovery::State& research,construction::State& sites,State& reserve,
                 Production& p,discovery::Event& re,construction::Event& ce,std::uint64_t cadence) noexcept {
    return step_with_food(w,research,sites,reserve,p,re,ce,cadence,ReserveFood{sites,reserve});
}
}
