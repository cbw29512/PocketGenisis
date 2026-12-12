#pragma once
#ifndef PG_AGRICULTURE_PROBE
#error "Agriculture is an isolated probe profile"
#endif
#include "settlement.hpp"
#include "population.hpp"
#include "career_role_registry.hpp"
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
#include "food_barter.hpp"
#endif
#ifdef PG_D1000_RESEARCH_PROBE
#include "technology_effects.hpp"
#endif
#ifdef PG_LAB_FARM_WORK_EVIDENCE
#include "farm_work_evidence.hpp"
#endif
#ifdef PG_SOIL_FERTILITY_PROBE
#include "soil_fertility.hpp"
#endif
#ifdef PG_LIVESTOCK_PROBE
#include "farm_distribution.hpp"
#ifdef PG_FARM_SEED_SUPPLY_PROBE
#include "farm_seed_supply.hpp"
#endif
#endif
#ifdef PG_IRRIGATION_PROBE
#include "farm_planning.hpp"
#endif

namespace genesis::agriculture {
inline constexpr unsigned seed_cost=2,harvest_yield=8,stock_cap=100;
inline constexpr std::uint64_t work_interval=120;
inline constexpr int tending_radius=3;
struct State {
    std::uint8_t stage{};
#ifdef PG_MORTAL_FARMING_PROBE
    std::uint64_t mortal_tasks{}, observed_lessons{};
#endif
    std::uint64_t last_work{},plants{},tended{},water{},harvests{},food{};
#ifdef PG_FARM_SEED_SUPPLY_PROBE
    std::uint64_t seed_delivered{};
#endif
#ifdef PG_SOIL_FERTILITY_PROBE
    soil::State nutrients{};
#endif
#ifdef PG_CROP_LOSS_PROBE
    std::uint64_t drought_losses{},spoilage_losses{},lost_water{},dry_since{};
#endif
#ifdef PG_LIVESTOCK_PROBE
    std::uint64_t distributed{}; // actual existing food moved; not harvested yield
#endif
};
inline unsigned expected_yield(const State& s) noexcept {
#ifdef PG_SOIL_FERTILITY_PROBE
    return soil::yield(s.nutrients);
#else
    (void)s;return harvest_yield;
#endif
}
inline bool can_plant_soil(const State& s) noexcept {
#ifdef PG_SOIL_FERTILITY_PROBE
    return soil::can_plant(s.nutrients);
#else
    (void)s;return true;
#endif
}
inline bool valid(const State& s) noexcept {
#ifdef PG_CROP_LOSS_PROBE
    const auto losses=s.drought_losses+s.spoilage_losses;
    const auto lost=s.lost_water;
    if(lost<losses||lost>4*losses||
       (s.dry_since&&(!s.stage||s.stage>=4))) return false;
#else
    constexpr std::uint64_t losses=0,lost=0;
#endif
#ifdef PG_MORTAL_FARMING_PROBE
    if(s.mortal_tasks>s.plants+s.tended+s.harvests+s.distributed||
       s.observed_lessons>s.plants+s.tended+s.harvests)return false;
#endif
    return s.stage<=4&&s.plants==s.harvests+(s.stage!=0)+losses&&
        s.water==s.harvests*4+s.stage+lost&&s.tended==s.harvests*3+(s.stage?s.stage-1:0)+lost-losses&&
#ifdef PG_SOIL_FERTILITY_PROBE
        soil::valid(s.nutrients)&&s.nutrients.spent==s.plants*soil::plant_cost&&
        s.food>=s.harvests*2&&s.food<=s.harvests*harvest_yield;
#else
        s.food==s.harvests*harvest_yield;
#endif
}
enum class Task : std::uint8_t { none,plant,tend,harvest
#ifdef PG_LIVESTOCK_PROBE
    ,distribute
#endif
#ifdef PG_FARM_SEED_SUPPLY_PROBE
    ,supply_seed
#endif
};
inline Task task(const World& w,const construction::State& sites,const State& s,
                 std::uint64_t tick,unsigned slot=construction::field) noexcept {
    if(slot>=construction::site_count||construction::kind_at(slot)!=construction::field) return Task::none;
    const auto& plot=sites.sites[slot];
    if(plot.stage!=construction::Stage::complete||plot.tile>=w.tiles.size()||s.stage>4) return Task::none;
    const auto& stock=w.tiles[plot.tile];
    const bool winter=calendar::simulation_season(tick,plot.tile/width,height)==3;
#ifdef PG_FARM_SEED_SUPPLY_PROBE
    if(!s.stage&&!winter&&can_plant_soil(s)&&stock.water&&stock.food<12+seed_cost&&
       farm_seed_supply::source(w,sites,plot.tile)>=0)return Task::supply_seed;
#endif
#ifdef PG_LIVESTOCK_PROBE
    // A seed debit creates space rather than consuming storage capacity.
    // Planting at high stock is legitimate. Prefer distribution if a
    // real neighbor needs food, but do not require room for future output.
    if(((!s.stage&&!winter)||(s.stage==4&&tick>=s.last_work&&tick-s.last_work>=work_interval))&&
       stock.food>stock_cap-expected_yield(s)&&farm_distribution::destination(w,sites,plot.tile)>=0)
        return Task::distribute;
    if(!s.stage)
        return !winter&&can_plant_soil(s)&&stock.food>=12+seed_cost&&stock.water?Task::plant:Task::none;
#else
    if(!s.stage)
        return !winter&&can_plant_soil(s)&&stock.food>=12+seed_cost&&stock.food<=stock_cap-expected_yield(s)&&stock.water?
            Task::plant:Task::none;
#endif
    if(tick<s.last_work||tick-s.last_work<work_interval) return Task::none;
    if(s.stage==4) return stock.food<=stock_cap-expected_yield(s)?Task::harvest:Task::none;
    return !winter&&stock.water?Task::tend:Task::none;
}
inline bool farmer(const discovery::State& knowledge,const Citizen& c,std::uint64_t tick=0) noexcept {
#ifdef PG_D1000_RESEARCH_PROBE
    return founder_policy::may_work(c,tick)&&discovery::available(c)&&
           discovery::actor_knows(knowledge,c,discovery::farming);
#else
    (void)tick;
    return is_founder(c)&&discovery::available(c)&&
           (knowledge.known[c.id-1]&discovery::tech_bit(discovery::farming));
#endif
}
#ifdef PG_MORTAL_FARMING_PROBE
inline bool trained_mortal(const World& w,const Citizen& c) noexcept {
    return c.id>=3&&life_stage(c,w.tick)>=LifeStage::adult&&
        c.farming_lessons==7&&discovery::available(c);
}
inline bool eligible_worker(const World& w,const discovery::State& knowledge,const Citizen& c) noexcept {
    return farmer(knowledge,c,w.tick)||trained_mortal(w,c);
}
// One nearby available adult observes one completed operation. Learning is
// tied to actual local work; neither a global tech unlock nor inherited skill.
inline std::uint64_t observe_lesson(World& w,State& crop,const Citizen& teacher,Task task) noexcept {
    if(task<Task::plant||task>Task::harvest)return 0;
    const auto bit=std::uint8_t(1u<<(unsigned(task)-1));
    for(std::size_t i=0;i<w.descendant_count;++i){
        auto& learner=w.descendants[i];
        if(learner.id==teacher.id||life_stage(learner,w.tick)<LifeStage::adult||
           !discovery::available(learner)||distance_between(teacher,learner)>1||
           (learner.farming_lessons&bit))continue;
        learner.farming_lessons|=bit;++crop.observed_lessons;return learner.id;
    }
    return 0;
}
#else
inline bool eligible_worker(const World& w,const discovery::State& knowledge,const Citizen& c) noexcept {
    return farmer(knowledge,c,w.tick);
}
#endif
// A crop action and a food transfer are different work categories.
inline career::registry::Role role_for_task(Task action) noexcept {
#ifdef PG_LIVESTOCK_PROBE
    if(action==Task::distribute)return career::registry::Role::farm_logistics;
#endif
#ifdef PG_FARM_SEED_SUPPLY_PROBE
    if(action==Task::supply_seed)return career::registry::Role::farm_logistics;
#endif
    (void)action;
    return career::registry::Role::farmer;
}
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
inline constexpr unsigned logistics_demand_version=1;
// The paid field transaction already selects these exact adjacent
// physical endpoints. Advertise the actual destination shortfall, not
// another full-time farmer vacancy or a hypothetical crop yield.
inline unsigned logistics_pressure(const World& w,const construction::State& sites,
        unsigned slot,Task action) noexcept {
    if(slot>=construction::site_count||construction::kind_at(slot)!=construction::field)return 0;
    const auto& plot=sites.sites[slot];
    if(plot.stage!=construction::Stage::complete||!farm_distribution::accessible(w,plot.tile))return 0;
    if(action==Task::supply_seed&&farm_seed_supply::source(w,sites,plot.tile)>=0)
        return career::shortage_bps(12+seed_cost,w.tiles[plot.tile].food);
    if(action==Task::distribute&&w.tiles[plot.tile].food>farm_distribution::reserve){
        const auto target=farm_distribution::destination(w,sites,plot.tile);
        if(target>=0)return career::shortage_bps(farm_distribution::target,w.tiles[unsigned(target)].food);
    }
    return 0;
}
#endif
namespace detail {
inline Task commit_work(World& w,[[maybe_unused]] const discovery::State& knowledge,
        const construction::State& sites,State& s,[[maybe_unused]] Citizen& c,unsigned slot,Task action
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
        ,food_barter::State* market=nullptr,const food_barter::Receipt& offer={}
#endif
        ) noexcept {
    auto& stock=w.tiles[sites.sites[slot].tile];
#ifdef PG_LAB_FARM_WORK_EVIDENCE
    const unsigned before_food=stock.food,before_water=stock.water,before_stage=s.stage;
#ifdef PG_D1000_RESEARCH_PROBE
    const auto retained=technology_effects::retained(knowledge,c,discovery::farming);
    const bool known=discovery::actor_knows(knowledge,c,discovery::farming);
#else
    const bool known=farmer(knowledge,c,w.tick);
#endif
    // Called only after successful mutation. No RNG, admission, or new work.
    const auto report=[&](std::uint64_t learner=0) noexcept {
        farm_work::record({w.tick,c.id,learner,slot,sites.sites[slot].tile,
            unsigned(action),before_stage,s.stage,before_food,stock.food,
            before_water,stock.water,
#ifdef PG_D1000_RESEARCH_PROBE
            retained.community,retained.level,
#else
            0,0,
#endif
            known,
#ifdef PG_MORTAL_FARMING_PROBE
            c.farming_lessons,
#else
            0,
#endif
            c.id>=3?static_cast<unsigned>(role_for_task(action)):0u
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
            ,offer
#endif
            });
    };
#endif
#ifdef PG_FARM_SEED_SUPPLY_PROBE
    if(action==Task::supply_seed){
        const auto moved=farm_seed_supply::deliver(w,sites,sites.sites[slot].tile,12+seed_cost);
        if(!moved)return Task::none;
        s.seed_delivered+=moved;
#ifdef PG_LAB_FARM_WORK_EVIDENCE
        report();
#endif
        return action; // Transport is not new production or a crop lesson.
    }
#endif
#ifdef PG_LIVESTOCK_PROBE
    if(action==Task::distribute) {
 #ifdef PG_LAB_MVP_WIRING_EXPERIMENT
        if(offer.units&&(!market||s.distributed>UINT64_MAX-offer.units||
                         s.mortal_tasks==UINT64_MAX))return Task::none;
        const auto moved=offer.units?food_barter::exchange(w,*market,sites.sites[slot].tile,offer):
            farm_distribution::deliver(w,sites,sites.sites[slot].tile);
#else
        const auto moved=farm_distribution::deliver(w,sites,sites.sites[slot].tile);
#endif
        if(!moved) return Task::none;
        s.distributed+=moved;
#ifdef PG_MORTAL_FARMING_PROBE
        if(c.id>=3)++s.mortal_tasks;
#endif
        // Distribution does not water, grow, reset drought or advance the crop timer.
#ifdef PG_LAB_FARM_WORK_EVIDENCE
        report();
#endif
        return action;
    }
#endif
    if(action==Task::plant) {
#ifdef PG_SOIL_FERTILITY_PROBE
        if(!soil::plant(s.nutrients)) return Task::none;
#endif
        stock.food-=seed_cost;--stock.water;s.stage=1;++s.plants;++s.water;
    } else if(action==Task::tend) {
        --stock.water;++s.stage;++s.tended;++s.water;
    } else {
        const auto yield=expected_yield(s);
        stock.food+=yield;s.stage=0;++s.harvests;s.food+=yield;
    }
#ifdef PG_CROP_LOSS_PROBE
    // Successful work consumes actual water or harvests the crop; drought
    // tracking must not leak from a previous growth stage into a new crop.
    s.dry_since=0;
#endif
    s.last_work=w.tick;
#ifdef PG_MORTAL_FARMING_PROBE
    if(c.id>=3)++s.mortal_tasks;
#ifdef PG_LAB_FARM_WORK_EVIDENCE
    const auto learner=observe_lesson(w,s,c,action);
    report(learner);
#else
    observe_lesson(w,s,c,action);
#endif
#elif defined(PG_LAB_FARM_WORK_EVIDENCE)
    report();
#endif
    return action;
}
}
inline Task work(World& w,const discovery::State& knowledge,const construction::State& sites,
                 State& s,Citizen& c,unsigned slot=construction::field
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
                 ,food_barter::State* market=nullptr,const food_barter::Receipt& offer={}
#endif
                 ) noexcept {
    if(slot>=construction::site_count||construction::kind_at(slot)!=construction::field||
       !eligible_worker(w,knowledge,c)||construction::location(c)!=sites.sites[slot].tile)
        return Task::none;
    const auto action=task(w,sites,s,w.tick,slot);
    if(action==Task::none) return action;
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    if(offer.units&&(action!=Task::distribute||!market||c.id<3))return Task::none;
#endif
    // Admission uses real local field, stocks, worker qualification and
    // a concrete task, not the discovery flag alone. No extra die.
#ifdef PG_D1000_RESEARCH_PROBE
    if(c.id>=3){
        Task completed=Task::none;
        const auto apply=[&]() noexcept {
            completed=detail::commit_work(w,knowledge,sites,s,c,slot,action
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
                ,market,offer
#endif
                );
            return completed!=Task::none;
        };
        return career::registry::admit_paid_task(role_for_task(action),c,w.tick,apply)?
            completed:Task::none;
    }
#endif
    return detail::commit_work(w,knowledge,sites,s,c,slot,action);
}
inline void recover_soil(const World& w,const construction::State& sites,State& crop,unsigned slot) noexcept {
#ifdef PG_SOIL_FERTILITY_PROBE
    if(slot>=construction::site_count||construction::kind_at(slot)!=construction::field) return;
    const auto& plot=sites.sites[slot];
    if(plot.stage!=construction::Stage::complete||plot.tile>=w.tiles.size()) return;
    soil::recover(crop.nutrients,w.tick,crop.last_work,!crop.stage,w.tiles[plot.tile].water);
#else
    (void)w;(void)sites;(void)crop;(void)slot;
#endif
}
// A prepared field replaces wild food growth on exactly its own tile.
struct Renewal {
    const construction::State& sites;
    bool operator()(std::size_t tile) const noexcept {
        for(unsigned i=0;i<construction::field_count;++i) {
            const auto& plot=sites.sites[construction::field_slot(i)];
            if(plot.stage==construction::Stage::complete&&plot.tile==tile) return false;
        }
        return true;
    }
};
inline bool viable_tending(const World& w,const construction::State& sites,const State& farm,
                           std::uint64_t tick,unsigned slot=construction::field) noexcept {
    if(slot>=construction::site_count||construction::kind_at(slot)!=construction::field) return false;
    const auto& plot=sites.sites[slot];
    if(!farm.stage||farm.stage>4||plot.stage!=construction::Stage::complete||plot.tile>=w.tiles.size()) return false;
    const auto& stock=w.tiles[plot.tile];
    if(farm.stage==4) {
#ifdef PG_LIVESTOCK_PROBE
        // A full ripe plot remains a viable workplace when the farmer can
        // distribute surplus or consume its actual stock during normal needs.
        return stock.food>=12&&stock.water>=12;
#else
        return stock.food<=stock_cap-harvest_yield;
#endif
    }
    return calendar::simulation_season(tick,plot.tile/width,height)!=3&&stock.food>=12&&stock.water>=12;
}
struct Work {
    const discovery::State& research;
    const construction::State& sites;
    const storage::State& reserve;
    const State& farm;
    settlement::State& home;
    std::uint64_t cadence;
    mutable std::uint64_t chosen{};
    bool operator()(const World& w,Citizen& c) const noexcept {
        if(storage::ReserveWork{research,sites,reserve,cadence}(w,c)) return true;
        if(discovery::economy_paused(research)||construction::active(sites)>=0) {
#ifdef PG_IRRIGATION_PROBE
            return farm_planning::seek(w,research,sites,c);
#else
            return false;
#endif
        }
#ifdef PG_IRRIGATION_PROBE
        if(farm_planning::seek(w,research,sites,c)) return true;
#endif
        if(!chosen&&farmer(research,c,w.tick+1)&&task(w,sites,farm,w.tick+1)!=Task::none) {
            const auto& plot=sites.sites[construction::field];
            const int x=plot.tile%width,y=plot.tile/width;
            const int distance=std::abs(int(c.x)-x)+std::abs(int(c.y)-y);
            if(!distance) {chosen=c.id;return true;}
            if(distance<=settlement::home_radius&&c.hunger<=8&&c.thirst<=8) {
                move_toward(w,c,x,y);return true;
            }
        }
        // During a viable unfinished crop, nearby farmers tend to stay in
        // its vicinity between work opportunities, but never override needs.
        if(farmer(research,c,w.tick+1)&&c.hunger<=8&&c.thirst<=8&&
           viable_tending(w,sites,farm,w.tick+1)) {
            const auto tile=sites.sites[construction::field].tile;
            const int x=tile%width,y=tile/width;
            const int distance=std::abs(int(c.x)-x)+std::abs(int(c.y)-y);
            if(distance>=tending_radius&&distance<=settlement::home_radius) {
                move_toward(w,c,x,y);return true;
            }
        }
        return settlement::return_home(w,sites,c,home);
    }
};
inline bool step(World& w,discovery::State& research,construction::State& sites,
                 storage::State& reserve,cooking::State& cooked,shelter::State& sheltered,
                 settlement::State& home,State& farm,Production& p,
                 discovery::Event& re,construction::Event& ce,std::uint64_t cadence) noexcept {
    const bool busy=discovery::economy_paused(research)||construction::active(sites)>=0;
    const auto deposits=reserve.deposited;
    const Work policy{research,sites,reserve,farm,home,cadence};
    if(!storage::step_with_policies(w,research,sites,reserve,p,re,ce,cadence,
        cooking::MealPolicy{research,sites,reserve,cooked},shelter::Recovery{sites,sheltered},policy,Renewal{sites})) return false;
    if(policy.chosen&&!busy&&!discovery::economy_paused(research)&&construction::active(sites)<0&&
        re.kind==discovery::EventKind::none&&ce.kind==construction::EventKind::none&&deposits==reserve.deposited) {
        const auto before=farm.food;
        const auto slot=live_slot(w,policy.chosen);
        if(slot<live_capacity) {
            auto& worker=slot<2?w.founders[slot]:w.descendants[slot-2];
            if(work(w,research,sites,farm,worker)==Task::harvest) p.food+=farm.food-before;
        }
    }
    recover_soil(w,sites,farm,construction::field);
    return true;
}
}
