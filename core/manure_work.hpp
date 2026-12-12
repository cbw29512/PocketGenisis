#pragma once
#include "livestock.hpp"
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
#include "population.hpp"
#include "farm_distribution.hpp"
#include "technology_effects.hpp"
#endif
namespace genesis::manure {
inline constexpr unsigned amendment_threshold=40;
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
inline constexpr unsigned cargo_lifecycle_version=6,demand_version=1;
// Record the actual transfer to the local pollution ledger, not an
// inferred death loss. The observer drains only successful ticks.
struct CargoDrop {std::uint64_t tick{},actor{},burden_before{},burden_after{},lost_before{},lost_after{};unsigned tile{},units{};};
using DropSink=void(*)(void*,const CargoDrop&) noexcept;
inline DropSink drop_sink=nullptr;
inline void* drop_context=nullptr;
inline bool valid_carrier(const World& w,const Store& s) noexcept {
    if(!cargo::valid(s.cargoes,carry_capacity)||s.carrier||s.mortal_carried)return false;
    for(unsigned i=0;i<s.cargoes.count;++i){
        const auto* worker=live_citizen(w,s.cargoes.loads[i].actor);
        if(!worker||!worker->health)return false;
    }
    return true;
}
// Drop each deceased worker's own load exactly once at the actual death
// tile. Keep surviving cargo ownership; no new production is credited.
inline bool reconcile_carrier(const World& w,Store& s) noexcept {
    if(!valid_inventory(s))return false;
    // Validate the entire bounded batch before changing stock or emitting
    // receipts. A later invalid death must not commit earlier drops.
    struct PlannedDrop {std::uint64_t actor;unsigned tile,units;};
    std::array<PlannedDrop,cargo::slots> planned{};
    unsigned count=0;
    std::uint64_t total_loss=0;
    if(!s.cargoes.count)return true;
    // Scratch is bounded by the physical map, not the number of carrier pairs.
    std::array<std::uint64_t,std::size_t(width)*height> tile_loss{};
    for(unsigned i=0;i<s.cargoes.count;++i){
        const auto load=s.cargoes.loads[i];
        const auto* worker=live_citizen(w,load.actor);
        if(worker&&worker->health)continue;
        std::size_t death_tile=w.tiles.size();
        for(std::size_t j=w.archive_count;j>0;--j){
            const auto& d=w.archive[j-1];
            if(d.death_tick!=w.tick)break;
            if(d.citizen.id==load.actor){
                if(d.citizen.x>=width||d.citizen.y>=height)return false;
                death_tile=construction::location(d.citizen);break;
            }
        }
        if(death_tile>=w.tiles.size())return false;
        total_loss+=load.units;
        if(total_loss>UINT64_MAX-s.lost)return false;
        // Multiple deaths may deposit at the same tile in one tick.
        // Check the combined planned amount, not just each isolated load.
        auto& local_loss=tile_loss[death_tile];
        local_loss+=load.units;
        if(!pollution::can_deposit(s.pollution,death_tile,local_loss))return false;
        planned[count++]={load.actor,unsigned(death_tile),load.units};
    }
    for(unsigned i=0;i<count;++i){
        const auto& drop=planned[i];
        const auto burden_before=s.pollution.burden[drop.tile],lost_before=s.lost;
        pollution::deposit_reserved(s.pollution,drop.tile,drop.units);
        s.lost+=drop.units;
        if(drop_sink)drop_sink(drop_context,{w.tick,drop.actor,burden_before,
            s.pollution.burden[drop.tile],lost_before,s.lost,drop.tile,drop.units});
    }
    // Both lists are in actor order. Compact once, rather than shifting
    // the entire sorted cargo book separately for each death.
    unsigned retained=0,dropped=0;
    const auto original=s.cargoes.count;
    for(unsigned i=0;i<original;++i){
        const auto load=s.cargoes.loads[i];
        if(dropped<count&&planned[dropped].actor==load.actor){++dropped;continue;}
        s.cargoes.loads[retained++]=load;
    }
    for(unsigned i=retained;i<original;++i)s.cargoes.loads[i]={};
    s.cargoes.count=static_cast<std::uint16_t>(retained);
    return valid_inventory(s);
}
#endif
inline bool qualified(const World& w,const discovery::State& knowledge,const Citizen& c) noexcept {
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    if(c.x>=width||c.y>=height||is_ill(c)||discovery::is_researcher(knowledge,c.id)||
       !farm_distribution::accessible(w,construction::location(c)))return false;
#endif
#ifdef PG_D1000_RESEARCH_PROBE
    return founder_policy::may_work(c,w.tick)&&discovery::available(c)&&
           discovery::actor_knows(knowledge,c,discovery::soil_amendment);
#else
    (void)w;
    return is_founder(c)&&discovery::available(c)&&
           (knowledge.known[c.id-1]&discovery::tech_bit(discovery::soil_amendment));
#endif
}
inline int target_field(const World& w,const construction::State& sites,
                        const multi_field::State& farms,const Citizen& c) noexcept {
    int selected=-1,best=width+height;
    for(unsigned i=0;i<construction::field_count;++i) {
        const auto& site=sites.sites[construction::field_slot(i)];
        const auto& crop=farms.crops[i];
        if(site.stage!=construction::Stage::complete||site.tile>=w.tiles.size()||
           crop.stage||crop.nutrients.fertility>=amendment_threshold||
           w.tiles[site.tile].water<12) continue;
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
        if(!farm_distribution::accessible(w,site.tile))continue;
#endif
        const int d=std::abs(int(c.x)-int(site.tile%width))+std::abs(int(c.y)-int(site.tile/width));
        if(d<best) {best=d;selected=static_cast<int>(i);}
    }
    return selected;
}
// Selection is read-only except for ordinary movement. Reserve one
// local transaction for the authoritative post-survival labor phase.
enum class Task : std::uint8_t {none,collect,apply
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    ,recover_pollution
#endif
};
inline bool seek(const World& w,const discovery::State& knowledge,
                 const construction::State& sites,const multi_field::State& farms,
                 const Store& s,Citizen& c,Task& task
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
                 ,int* selected_field=nullptr
#endif
                 ) noexcept {
    if(!qualified(w,knowledge,c)) return false;
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    if(c.id<3||s.pollution_fault||w.tick==UINT64_MAX||
       !technology_effects::retained(knowledge,c,discovery::soil_amendment).level||
       !career::work_time::can_credit(c.career_time,unsigned(career::registry::Role::farm_logistics),w.tick+1))return false;
#endif
    const auto field=target_field(w,sites,farms,c);
    if(field<0) return false;
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    if(selected_field)*selected_field=field;
#endif
    std::size_t destination{};
    Task intended{};
#if defined(PG_LAB_MVP_WIRING_EXPERIMENT)
    const auto held=cargo::held(s.cargoes,c.id);
#elif defined(PG_D1000_RESEARCH_PROBE)
    const auto held=c.id>=3?(s.carrier==c.id?s.mortal_carried:std::uint8_t{0}):
        (c.id>=1&&c.id<=2?s.carried[unsigned(c.id-1)]:std::uint8_t{0});
#else
    const auto held=s.carried[unsigned(c.id-1)];
#endif
    if(held) {
        destination=sites.sites[construction::field_slot(unsigned(field))].tile;
        intended=Task::apply;
    } else {
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
        // Only this worker's load and the finite cargo table matter.
        if(c.id<3||s.cargoes.count>=cargo::slots)return false;
        const auto here=construction::location(c);
        if(c.id>=3&&here<w.tiles.size()&&s.pollution.burden[here]){
            destination=here;intended=Task::recover_pollution;
        }else {
            int best=width+height;
            for(unsigned i=0;i<construction::enclosure_count;++i){
                if(!livestock::ready_pen(w,sites,i))continue;
                const auto tile=sites.sites[construction::enclosure_slot(i)].tile;
                const auto task_here=local_balance(s,i)?Task::collect:
                    s.pollution.burden[tile]?Task::recover_pollution:Task::none;
                if(task_here==Task::none)continue;
                const int d=std::abs(int(c.x)-int(tile%width))+std::abs(int(c.y)-int(tile/width));
                if(d<best){best=d;destination=tile;intended=task_here;}
            }
            if(intended==Task::none)return false;
        }
#else
        if(!s.balance||!livestock::ready_pen(w,sites)) return false;
        destination=sites.sites[construction::enclosure].tile;intended=Task::collect;
#endif
    }
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    if(!farm_distribution::accessible(w,destination))return false;
#endif
    if(construction::location(c)==destination) {task=intended;return true;}
    if(c.hunger>8||c.thirst>8) return false;
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    return move_toward(w,c,destination%width,destination/width);
#else
    move_toward(w,c,destination%width,destination/width);return true;
#endif
}
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
struct Offer {Task task{};unsigned pressure{},x{},y{};};
inline Offer offer(const World& w,const discovery::State& knowledge,
                   const construction::State& sites,const multi_field::State& farms,
                   const Store& s,const Citizen& c) noexcept {
    Citizen probe=c;Task task{};int field=-1;
    if(!seek(w,knowledge,sites,farms,s,probe,task,&field)||field<0)return {};
    const auto& nutrients=farms.crops[unsigned(field)].nutrients;
    return {task,career::shortage_bps(amendment_threshold,nutrients.fertility),probe.x,probe.y};
}
#endif
inline bool work(const World& w,const discovery::State& knowledge,
                 const construction::State& sites,multi_field::State& farms,
                 Store& s,const Citizen& c,Task task) noexcept {
    if(!qualified(w,knowledge,c)) return false;
    const auto field=target_field(w,sites,farms,c);
    if(field<0) return false;
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    if(task==Task::recover_pollution){
        if(c.id<3||cargo::held(s.cargoes,c.id)||s.cargoes.count>=cargo::slots||s.pollution_fault)return false;
        const auto tile=construction::location(c);
        const auto deficit=amendment_threshold-farms.crops[unsigned(field)].nutrients.fertility;
        const auto needed=(deficit+nutrient_value-1)/nutrient_value;
        const auto n=std::min<std::uint64_t>(s.pollution.burden[tile],std::min(carry_capacity,needed));
        if(!n||n>UINT64_MAX-s.pollution.recovered||
           !cargo::add(s.cargoes,c.id,unsigned(n),carry_capacity))return false;
        // Exact preflight above means the shared recovery cannot reject.
        return pollution::recover(s.pollution,tile,n)==n;
    }
#endif
    if(task==Task::collect) {
#if defined(PG_LAB_MVP_WIRING_EXPERIMENT)
        const auto pen=livestock::pen_at(w,sites,construction::location(c));
        if(pen<0)return false;
        auto& balance=local_balance(s,unsigned(pen));
        const auto deficit=amendment_threshold-farms.crops[unsigned(field)].nutrients.fertility;
        const auto needed=(deficit+nutrient_value-1)/nutrient_value;
        const auto n=std::min<unsigned>(std::min(carry_capacity,needed),balance);
        if(!cargo::add(s.cargoes,c.id,n,carry_capacity))return false;
        balance=static_cast<std::uint16_t>(balance-n);return true;
#else
        if(!livestock::ready_pen(w,sites)||
           construction::location(c)!=sites.sites[construction::enclosure].tile) return false;
#ifdef PG_D1000_RESEARCH_PROBE
        if(c.id>=3) {
            if((s.carrier&&s.carrier!=c.id)||s.mortal_carried||!s.balance) return false;
            const auto n=std::min<unsigned>(carry_capacity,s.balance);
            s.balance=static_cast<std::uint16_t>(s.balance-n);
            s.mortal_carried=static_cast<std::uint8_t>(n);s.carrier=c.id;return true;
        }
#endif
        return collect(s,unsigned(c.id-1));
#endif
    }
#if defined(PG_LAB_MVP_WIRING_EXPERIMENT)
    const auto held=cargo::held(s.cargoes,c.id);
#elif defined(PG_D1000_RESEARCH_PROBE)
    const auto held=c.id>=3?(s.carrier==c.id?s.mortal_carried:std::uint8_t{0}):
        (c.id>=1&&c.id<=2?s.carried[unsigned(c.id-1)]:std::uint8_t{0});
#else
    const auto held=c.id>=1&&c.id<=2?s.carried[unsigned(c.id-1)]:std::uint8_t{0};
#endif
    if(task!=Task::apply||!held) return false;
    const auto i=unsigned(field);
    if(construction::location(c)!=sites.sites[construction::field_slot(i)].tile) return false;
    auto& nutrients=farms.crops[i].nutrients;
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    if(s.applied==UINT64_MAX||nutrients.amended>UINT64_MAX-nutrient_value||
       nutrients.fertility>soil::capacity-nutrient_value)return false;
#endif
    // A low-fertility target always has room for a full nutrient unit.
#if defined(PG_LAB_MVP_WIRING_EXPERIMENT)
    if(!cargo::spend(s.cargoes,c.id))return false;
#elif defined(PG_D1000_RESEARCH_PROBE)
    if(c.id>=3) {
        --s.mortal_carried;
        if(!s.mortal_carried) s.carrier=0;
    } else
#endif
#ifndef PG_LAB_MVP_WIRING_EXPERIMENT
    --s.carried[unsigned(c.id-1)];
#endif
    ++s.applied;
    nutrients.fertility+=nutrient_value;nutrients.amended+=nutrient_value;
    return true;
}
}
