#pragma once
#include "ore_demand.hpp"
#ifdef PG_ADVANCED_GEOLOGY_LAB_PROBE
namespace genesis::copper_work {
// One paid processing facility co-located with its dedicated warehouse.
// Abstract mass-accounting fixture, NOT a calibrated metallurgical recipe.
// The heat input is a local wood-fuel proxy; charcoal/furnace temperatures,
// emissions, actual grades and industrial qualifications remain open.
inline constexpr unsigned wood_cost=6,stone_cost=8,build_ticks=8,
    ore_per_batch=2,fuel_per_batch=2,process_ticks=4,metal_capacity=16,residue_capacity=16;
enum class Result : std::uint8_t {denied,started,built,building,charged,working,finished};
struct State {
    construction::Stage stage{};
    std::uint16_t tile{},metal{},residue{},charge{},target{};
    unsigned progress{};
    std::uint64_t last_tick{},last_worker{},labor{},fuel_used{};
};
inline bool valid(const State& s,const ore_logistics::State& l) noexcept {
    return s.target<=metal_capacity&&s.metal<=metal_capacity&&s.residue<=residue_capacity&&
        s.metal==s.residue&&(s.charge==0||s.charge==ore_per_batch)&&
        l.consumed==std::uint64_t(s.metal)+s.residue+s.charge;
}
inline bool ready(const World& w,const mining::Site& mine,const ore_logistics::State& l,
        const State& s) noexcept {
    return l.store.stage==construction::Stage::complete&&l.store.kind==terrain_resources::Mineral::copper&&
        mine.kind==l.store.kind&&l.store.tile<w.tiles.size()&&ore_logistics::conserved(mine,l)&&
        valid(s,l)&&(s.stage==construction::Stage::empty||s.tile==l.store.tile);
}
inline Result work(World& w,const mining::Site& mine,ore_logistics::State& l,State& s,
                   std::uint64_t id,bool trained) noexcept {
    auto* c=mining::worker_at(w,id);
    if(!trained||!c||!mining::available(*c,w.tick)||!w.tick||w.tick<=s.last_tick||
       s.labor==UINT64_MAX||!ready(w,mine,l,s)||c->x>=width||c->y>=height||
       construction::location(*c)!=l.store.tile||
       (mine.last_tick==w.tick&&mine.last_worker==id)||(l.last_tick==w.tick&&l.last_worker==id))
        return Result::denied;
    auto& ground=w.tiles[l.store.tile];
    const auto record=[&](Result r) noexcept {
        c->last_industrial_tick=w.tick;
        s.last_tick=w.tick;s.last_worker=id;++s.labor;return r;
    };
    if(s.stage==construction::Stage::empty){
        if(!s.target||ground.wood<wood_cost||ground.stone<stone_cost)return Result::denied;
        ground.wood-=wood_cost;ground.stone-=stone_cost;s.tile=l.store.tile;
        s.stage=construction::Stage::building;return record(Result::started);
    }
    if(s.stage==construction::Stage::building){
        if(s.progress>=build_ticks)return Result::denied;
        if(++s.progress==build_ticks){
            s.stage=construction::Stage::complete;s.progress=0;return record(Result::built);
        }
        return record(Result::building);
    }
    if(s.stage!=construction::Stage::complete)return Result::denied;
    if(s.charge){
        if(s.progress>=process_ticks||s.metal>=metal_capacity||s.residue>=residue_capacity)
            return Result::denied;
        if(++s.progress==process_ticks){
            ++s.metal;++s.residue;s.charge=0;s.progress=0;return record(Result::finished);
        }
        return record(Result::working);
    }
    if(s.metal>=s.target||s.metal>=metal_capacity||s.residue>=residue_capacity||
       l.store.stock<ore_per_batch||ground.wood<fuel_per_batch||
       s.fuel_used>UINT64_MAX-fuel_per_batch)return Result::denied;
    l.store.stock-=ore_per_batch;l.consumed+=ore_per_batch;
    ground.wood-=fuel_per_batch;s.fuel_used+=fuel_per_batch;
    s.charge=ore_per_batch;s.progress=0;return record(Result::charged);
}
inline ore_demand::Order order(const World& w,const mining::Site& mine,
        const ore_logistics::State& l,const State& s) noexcept {
    ore_demand::Order out{terrain_resources::Mineral::copper,0};
    if(!ready(w,mine,l,s)||s.stage!=construction::Stage::complete||
       s.metal>=s.target||s.residue>=residue_capacity)return out;
    // One active batch already holds its input. Only request ore for
    // additional batches, limited by real local fuel and output capacity.
    unsigned batches=s.target-s.metal;
    if(s.charge)--batches;
    batches=std::min(batches,unsigned(w.tiles[s.tile].wood)/fuel_per_batch);
    out.target_stock=static_cast<std::uint16_t>(batches*ore_per_batch);
    return out;
}
// Use these guarded entry points for this experiment; raw legacy primitives
// remain available to prior fixtures. A common world scheduler is still needed.
inline mining::Result mine_for_order(World& w,terrain_resources::State& geology,
        const construction::State& buildings,mining::Site& mine,const ore_logistics::State& l,
        const State& s,std::uint64_t worker,mining::Access access) noexcept {
    if(s.last_tick==w.tick&&s.last_worker==worker)return mining::Result::denied;
    const auto demand=ore_demand::observe(w,geology,buildings,mine,l,order(w,mine,l,s));
    if(!demand.valid||!demand.mining)return mining::Result::denied;
    return ore_logistics::mine_work(w,geology,buildings,mine,l,worker,access);
}
inline ore_logistics::Result haul_for_order(World& w,const terrain_resources::State& geology,
        const construction::State& buildings,mining::Site& mine,ore_logistics::State& l,
        const State& s,std::uint64_t worker,bool trained) noexcept {
    if(s.last_tick==w.tick&&s.last_worker==worker)return ore_logistics::Result::denied;
    const auto demand=ore_demand::observe(w,geology,buildings,mine,l,order(w,mine,l,s));
    if(!demand.valid||!demand.hauling)return ore_logistics::Result::denied;
    return ore_logistics::haul(w,mine,l,worker,trained);
}
}
#endif
