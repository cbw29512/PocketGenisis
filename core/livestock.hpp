#pragma once
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
#include "land_movement.hpp"
#endif
#if defined(PG_WORLD_EVENT_SPECTRUM_PROBE) && !defined(PG_ANNUAL_WORLD_EVENT_PROBE)
#error "Spectrum fixture requires annual world rate contract"
#endif
#ifndef PG_LIVESTOCK_PROBE
#error "Livestock requires its isolated probe profile"
#endif
#include "crop_loss.hpp"
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
#include "farm_distribution.hpp"
#endif
#include "wildlife.hpp"
#include "livestock_fodder.hpp"
#include <type_traits>
#ifdef PG_LAB_CAREER_EVIDENCE
#include "livestock_work_evidence.hpp"
#include "technology_effects.hpp"
#endif
#ifdef PG_MANURE_PROBE
#if !defined(PG_SOIL_FERTILITY_PROBE)
#error "Manure requires the soil fertility profile"
#endif
#include "manure_store.hpp"
#endif

namespace genesis::livestock {
inline constexpr unsigned capacity=8,breeding_floor=3;
inline constexpr std::array<wildlife::Species,2> species{{wildlife::cattle,wildlife::chicken}};
struct Group {std::uint16_t count{};std::uint64_t captured{},births{},deaths{},harvested{};};
struct LocalState {
    std::array<Group,species.size()> groups{};
    wildlife::Totals resources{}; // reuse grazing counters; no wild population changes here
    std::uint64_t meat_produced{},last_pulse{};
    std::uint64_t supplied_food{},supplied_water{};
    Fodder fodder{};
};
struct State : LocalState {
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    std::array<LocalState,construction::extra_enclosures> extra{};
#endif
#ifdef PG_MANURE_PROBE
    manure::Store organic{};
#endif
};
template<class S> inline auto& local_state(S& s,unsigned index) noexcept {
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    using Local=std::conditional_t<std::is_const_v<S>,const LocalState,LocalState>;
    return index?s.extra[index-1]:static_cast<Local&>(s);
#else
    (void)index;
    return s;
#endif
}
inline bool valid(const LocalState& s) noexcept {
    std::uint64_t meat=0;
    for(unsigned i=0;i<species.size();++i) {
        const auto& g=s.groups[i];
        if(g.count>capacity||g.captured+g.births!=g.count+g.deaths+g.harvested) return false;
        meat+=g.harvested*wildlife::yield[species[i]];
    }
    return meat==s.meat_produced&&s.resources.food==s.resources.water&&valid(s.fodder);
}
inline unsigned population(const LocalState& s) noexcept {
    unsigned n=0;for(const auto& g:s.groups)n+=g.count;return n;
}
inline std::uint64_t captures(const LocalState& s) noexcept {
    std::uint64_t n=0;for(const auto& g:s.groups)n+=g.captured;return n;
}
inline bool valid(const State& s) noexcept {
    std::uint64_t feed=0;
    for(unsigned i=0;i<construction::enclosure_count;++i){
        const LocalState& local=local_state(s,i);
        if(!valid(local)||local.resources.food>UINT64_MAX-feed)return false;
        feed+=local.resources.food;
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
        if(manure::local_feed(s.organic,i)>local.resources.food)return false;
#endif
    }
#ifdef PG_MANURE_PROBE
    return manure::valid(s.organic)&&s.organic.feed<=feed;
#else
    return true;
#endif
}
inline unsigned population(const State& s) noexcept {
    unsigned n=0;for(unsigned i=0;i<construction::enclosure_count;++i)
        n+=population(static_cast<const LocalState&>(local_state(s,i)));
    return n;
}
inline std::uint64_t captures(const State& s) noexcept {
    std::uint64_t n=0;for(unsigned i=0;i<construction::enclosure_count;++i)
        n+=captures(static_cast<const LocalState&>(local_state(s,i)));
    return n;
}
inline std::uint64_t meat_produced(const State& s) noexcept {
    std::uint64_t n=0;for(unsigned i=0;i<construction::enclosure_count;++i)n+=local_state(s,i).meat_produced;
    return n;
}
inline unsigned fodder_balance(const State& s) noexcept {
    unsigned n=0;for(unsigned i=0;i<construction::enclosure_count;++i)n+=local_state(s,i).fodder.balance;
    return n;
}
// All benefits and ongoing operating costs require a completed physical
// enclosure. The same access gate applies to planning, work and feeding.
inline bool ready_pen_at(const World& w,const construction::Site& pen) noexcept {
    return pen.stage==construction::Stage::complete&&pen.tile<w.tiles.size()
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
        &&farm_distribution::accessible(w,pen.tile)
#endif
        ;
}
inline bool ready_pen(const World& w,const construction::State& sites,unsigned index=0) noexcept {
    return index<construction::enclosure_count&&ready_pen_at(w,sites.sites[construction::enclosure_slot(index)]);
}
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
inline int pen_at(const World& w,const construction::State& sites,unsigned tile) noexcept {
    for(unsigned i=0;i<construction::enclosure_count;++i)
        if(ready_pen(w,sites,i)&&sites.sites[construction::enclosure_slot(i)].tile==tile)return int(i);
    return -1;
}
inline bool valid_sites(const World& w,const construction::State& sites,const State& s) noexcept {
    for(unsigned i=0;i<construction::enclosure_count;++i){
        const auto& local=local_state(s,i);
        if(local.last_pulse>w.tick)return false;
        if(sites.sites[construction::enclosure_slot(i)].stage==construction::Stage::complete)continue;
        if(captures(static_cast<const LocalState&>(local))||local.last_pulse||local.fodder.deposited||
           local.supplied_food||local.supplied_water||local.resources.food||
           manure::local_feed(s.organic,i)||manure::local_balance(s.organic,i))return false;
    }
    return true;
}
#endif
inline void mark_development(const World& w,const construction::State& sites,wildlife::Wildlife& wild) noexcept {
    // No crowd-based development; only actual completed physical structures.
    for(const auto& site:sites.sites)
        if(site.stage==construction::Stage::complete&&site.tile<w.tiles.size())
            wild.developed[site.tile]=1;
}
inline constexpr unsigned supply_target=80,supply_batch=4,supply_reserve=24;
inline constexpr unsigned capture_target=2,harvest_food_limit=48;
enum class Task : std::uint8_t {none,capture,harvest,supply_food,supply_water,store_fodder};
struct Choice {Task task{};unsigned group{};};
inline Choice choose(const World& w,const discovery::State& knowledge,const construction::State& sites,
                     const wildlife::Wildlife& wild,const LocalState& s,const Citizen& c,bool winter_reserve=false,
                     unsigned index=0) noexcept {
#ifdef PG_D1000_RESEARCH_PROBE
    if(!ready_pen(w,sites,index)||!founder_policy::may_work(c,w.tick)||!discovery::available(c)||
       !discovery::actor_knows(knowledge,c,discovery::husbandry)) return {};
#else
    if(!ready_pen(w,sites,index)||!is_founder(c)||!discovery::available(c)||
       !(knowledge.known[c.id-1]&discovery::tech_bit(discovery::husbandry))) return {};
#endif
    const auto pen=sites.sites[construction::enclosure_slot(index)].tile;
    const auto tile=construction::location(c);
    if(tile>=w.tiles.size()) return {};
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    // Source and destination must be accessible, with no Eden transfers.
    if(c.x>=width||c.y>=height||!farm_distribution::accessible(w,tile)||
       discovery::is_researcher(knowledge,c.id)||is_ill(c))return {};
#endif
    // Capture is a local transfer from an adjacent wild tile; no magic spawning.
    if(!wild.developed[tile]&&construction::channel_adjacent(tile,pen))
        for(unsigned i=0;i<species.size();++i)
            if(s.groups[i].count<capture_target&&wild.tiles[tile].count[species[i]]) return {Task::capture,i};
    if(tile==pen&&w.tiles[pen].food<=harvest_food_limit)
        for(unsigned i=0;i<species.size();++i)
            if(s.groups[i].count>breeding_floor&&wild.tiles[pen].meat+wildlife::yield[species[i]]<=wildlife::meat_limit)
                return {Task::harvest,i};
    // A handler at an undeveloped adjacent source can deliver a small
    // amount into the pen; never withdraw from an existing field or reserve.
    if(population(s)&&!wild.developed[tile]&&construction::channel_adjacent(tile,pen)) {
        const auto& from=w.tiles[tile];const auto& to=w.tiles[pen];
        if(to.food<supply_target&&from.food>supply_reserve) return {Task::supply_food,0};
        if(to.water<supply_target&&from.water>supply_reserve) return {Task::supply_water,0};
    }
    // Stockpile before winter, including a small initial reserve at a
    // completed but empty pen. Winter deliveries require living animals.
    if(winter_reserve&&(population(s)||season(w)==1||season(w)==2)&&
       !wild.developed[tile]&&construction::channel_adjacent(tile,pen)&&
       s.fodder.balance<fodder_target(population(s))&&w.tiles[tile].food>supply_reserve)
        return {Task::store_fodder,0};
    return {};
}
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
// Read only an already admissible task. Existing operating targets define
// the shortage, not newly invented demand, animal stock or output.
inline unsigned task_pressure(const World& w,const construction::State& sites,
        const LocalState& s,unsigned index,Choice choice) noexcept {
    if(!ready_pen(w,sites,index))return 0;
    const auto& stock=w.tiles[sites.sites[construction::enclosure_slot(index)].tile];
    switch(choice.task){
    case Task::capture:
        return choice.group<s.groups.size()?career::shortage_bps(capture_target,s.groups[choice.group].count):0;
    case Task::harvest:return career::shortage_bps(harvest_food_limit+1,stock.food);
    case Task::supply_food:return career::shortage_bps(supply_target,stock.food);
    case Task::supply_water:return career::shortage_bps(supply_target,stock.water);
    case Task::store_fodder:return career::shortage_bps(fodder_target(population(s)),s.fodder.balance);
    default:return 0;
    }
}
#endif
namespace work_detail {
inline Task commit_work(World& w,const construction::State& sites,
                        wildlife::Wildlife& wild,LocalState& s,Citizen& c,Choice choice,unsigned index) noexcept {
    if(choice.task==Task::store_fodder) {
        if(!deposit_fodder(s.fodder,w.tiles[construction::location(c)],population(s),
                           supply_reserve,supply_batch)) return Task::none;
        return choice.task;
    }
    if(choice.task==Task::supply_food||choice.task==Task::supply_water) {
        auto& from=w.tiles[construction::location(c)];
        auto& to=w.tiles[sites.sites[construction::enclosure_slot(index)].tile];
        const bool food=choice.task==Task::supply_food;
        auto& source=food?from.food:from.water;auto& dest=food?to.food:to.water;
        const auto moved=resource_transfer::move(source,dest,supply_reserve,supply_target,supply_batch);
        if(!moved) return Task::none;
        (food?s.supplied_food:s.supplied_water)+=moved;
        return choice.task;
    }
    auto& g=s.groups[choice.group];const auto k=species[choice.group];
    if(choice.task==Task::capture) {
#ifdef PG_WILDLIFE_CONDITION_PROBE
        wildlife::condition::remove(wild.tiles[construction::location(c)],k,1);
#else
        --wild.tiles[construction::location(c)].count[k];
#endif
        ++g.count;++g.captured;
    } else {
        --g.count;++g.harvested;
        wild.tiles[sites.sites[construction::enclosure_slot(index)].tile].meat+=wildlife::yield[k];
        s.meat_produced+=wildlife::yield[k];
#ifdef PG_LAB_HARVEST_EVIDENCE
        harvest::record({w.tick,c.id,sites.sites[construction::enclosure_slot(index)].tile,k,
            harvest::Source::managed,unsigned(g.count)+1,g.count,wildlife::yield[k]});
#endif
#ifdef PG_LAB_RAW_HIDE_EXPERIMENT
        hides::record(wild.raw_hides,sites.sites[construction::enclosure_slot(index)].tile,k,w.tick);
#endif
    }
    return choice.task;
}
}
#ifdef PG_LAB_CAREER_EVIDENCE
inline livestock_work::Stocks work_stocks(const World& w,const wildlife::Wildlife& wild,
        const LocalState& s,unsigned source,unsigned pen,unsigned group) noexcept {
    return {s.groups[group].count,wild.tiles[source].count[species[group]],wild.tiles[pen].meat,
            w.tiles[source].food,w.tiles[source].water,w.tiles[pen].food,w.tiles[pen].water,s.fodder.balance};
}
#endif
inline Task work(World& w,const discovery::State& knowledge,const construction::State& sites,
                 wildlife::Wildlife& wild,State& animals,Citizen& c,bool winter_reserve=false,
                 unsigned index=0) noexcept {
    if(index>=construction::enclosure_count)return Task::none;
    LocalState& s=local_state(animals,index);
    const auto choice=choose(w,knowledge,sites,wild,s,c,winter_reserve,index);
    if(choice.task==Task::none) return Task::none;
    Task completed=Task::none;
    const auto apply=[&]() noexcept {
#ifdef PG_LAB_CAREER_EVIDENCE
        const auto source=construction::location(c);
        const auto pen=sites.sites[construction::enclosure_slot(index)].tile;
        const auto before=work_stocks(w,wild,s,source,pen,choice.group);
#endif
        completed=work_detail::commit_work(w,sites,wild,s,c,choice,index);
#ifdef PG_LAB_CAREER_EVIDENCE
        if(completed!=Task::none){
#ifdef PG_D1000_RESEARCH_PROBE
            const auto retained=technology_effects::retained(knowledge,c,discovery::husbandry);
            const auto community=retained.community;
            const auto level=retained.level;
#else
            constexpr unsigned community=0,level=0;
#endif
            livestock_work::record({w.tick,c.id,community,level,source,pen,unsigned(completed),
                unsigned(species[choice.group]),c.id>=3?unsigned(career::registry::Role::livestock_handler):0u,
                before,work_stocks(w,wild,s,source,pen,choice.group)});
        }
#endif
        return completed!=Task::none;
    };
#ifdef PG_D1000_RESEARCH_PROBE
    if(c.id>=3)return career::registry::admit_paid_task(career::registry::Role::livestock_handler,c,w.tick,apply)?
        completed:Task::none;
#endif
    return apply()?completed:Task::none;
}
inline void pulse_at(World& w,const construction::State& sites,State& animals,unsigned index,
                  wildlife::Cadence cadence=wildlife::original_cadence,bool winter_reserve=false
#ifdef PG_WORLD_EVENT_SPECTRUM_PROBE
                  ,const annual_world::Rates* spectrum_rates=nullptr
#endif
                  ) noexcept {
    LocalState& s=local_state(animals,index);
    if(!wildlife::valid_cadence(cadence)||!w.tick||w.tick%cadence.feeding||
       w.tick<=s.last_pulse||!ready_pen(w,sites,index)) return;
    auto& stock=w.tiles[sites.sites[construction::enclosure_slot(index)].tile];
    s.last_pulse=w.tick;
    const auto feed=[&](unsigned n) noexcept {
        return winter_reserve?feed_with_fodder(stock,n,s.fodder,s.resources):
                              wildlife::graze(stock,n,s.resources);
    };
    const bool breeding=w.tick%cadence.breeding==0;
#ifdef PG_ANNUAL_WORLD_EVENT_PROBE
    // Only look up annual rates at real breeding opportunities with a herd.
    const auto birth_percent=breeding&&population(s)?
#ifdef PG_WORLD_EVENT_SPECTRUM_PROBE
        (spectrum_rates?spectrum_rates->livestock_births:annual_policy::rates_at(w.seed,w.tick).livestock_births):100u;
#else
        annual_policy::rates_at(w.seed,w.tick).livestock_births:100u;
#endif
#endif
    for(auto& g:s.groups) {
        // Existing wildlife graze debits food and water, no new resource system.
        const auto surviving=feed(g.count);
#ifdef PG_MANURE_PROBE
        // Only actually fed existing animals contribute. Births and
        // capture do not create manure independently of consumption.
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
        if(!manure::record_local_feed(animals.organic,surviving,sites.sites[construction::enclosure_slot(index)].tile,index)){
            animals.organic.pollution_fault=true;return;
        }
#else
        manure::record_feed(animals.organic,surviving);
#endif
#endif
        g.deaths+=g.count-surviving;g.count=static_cast<std::uint16_t>(surviving);
        if(breeding) {
            // Do not spend winter reserves on extra births while ordinary
            // food is scarce; preserve the breeding population first.
            const auto requested=wildlife::offspring_request(surviving,capacity);
#ifdef PG_ANNUAL_WORLD_EVENT_PROBE
            // Aggregate health pressure: lower potential recruitment, not a
            // fabricated infected animal or an unconditional death. Use the
            // same deterministic fractional helper as wild and aquatic births.
            const auto wanted=std::min(capacity-surviving,annual_world::recruitment(
                requested,birth_percent,w.tick,sites.sites[construction::enclosure_slot(index)].tile,
                wildlife::species_count+1+std::size_t(&g-s.groups.data())));
#else
            const auto wanted=requested;
#endif
            const auto born=wildlife::graze(stock,wanted,s.resources);
            g.count+=born;g.births+=born;
        }
    }
}
inline void pulse(World& w,const construction::State& sites,State& s,
                  wildlife::Cadence cadence=wildlife::original_cadence,bool winter_reserve=false
#ifdef PG_WORLD_EVENT_SPECTRUM_PROBE
                  ,const annual_world::Rates* spectrum_rates=nullptr
#endif
                  ) noexcept {
    for(unsigned i=0;i<construction::enclosure_count;++i)
        pulse_at(w,sites,s,i,cadence,winter_reserve
#ifdef PG_WORLD_EVENT_SPECTRUM_PROBE
            ,spectrum_rates
#endif
        );
}
}
