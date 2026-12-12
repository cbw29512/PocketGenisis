#pragma once
#include "mining_work.hpp"
#include "survival.hpp"
#include "resource_transfer.hpp"

#if defined(PG_ADVANCED_GEOLOGY_LAB_PROBE) || defined(PG_LAB_PLANET_ENDOWMENT_EXPERIMENT)
namespace genesis::ore_logistics {
// One mine, one dedicated store and one bounded consignment. State belongs
// to the disposable experiment, not a Citizen array slot. All units are
// abstract ore units; transport neither creates nor transforms material.
enum class Result : std::uint8_t { denied,started,building,built,travel,picked_up,delivered,recovered };
inline constexpr unsigned build_ticks=terrain_resources::ore_store_build_ticks,
    wood_cost=terrain_resources::ore_store_wood_cost,stone_cost=terrain_resources::ore_store_stone_cost;
inline constexpr std::uint16_t store_capacity=terrain_resources::ore_store_capacity,cargo_capacity=4;
struct Store {
    construction::Stage stage{};
    std::uint16_t tile{},stock{};
    terrain_resources::Mineral kind{};
    unsigned progress{};
};
// Same storage preparation owner for both profiles; caller establishes
// actual local access, one paid labor action and a unique physical site.
inline Result prepare(Store& store,Tile& ground,std::uint16_t tile,
        terrain_resources::Mineral kind) noexcept {
    if(!mining::basic_ore(kind))return Result::denied;
    if(store.stage==construction::Stage::empty){
        if(ground.wood<wood_cost||ground.stone<stone_cost)return Result::denied;
        ground.wood-=wood_cost;ground.stone-=stone_cost;
        store.tile=tile;store.kind=kind;store.stage=construction::Stage::building;
        return Result::started;
    }
    if(store.stage!=construction::Stage::building||store.tile!=tile||store.kind!=kind||
       store.progress>=build_ticks)return Result::denied;
    if(++store.progress==build_ticks){
        store.stage=construction::Stage::complete;return Result::built;
    }
    return Result::building;
}
#ifdef PG_LAB_PLANET_ENDOWMENT_EXPERIMENT
// Before carts, one miner can carry one unit to an adjacent paid stockpile.
// The caller actually takes the single physical step and deposits before
// the tick ends. No carried inventory remains to vanish at death/restart.
inline bool manual_transfer(std::uint8_t& bin,std::uint8_t& stored) noexcept {
    std::uint16_t source=bin,dest=stored;
    if(source>mining::bin_capacity||dest>store_capacity||
       resource_transfer::move(source,dest,0,store_capacity,1)!=1)return false;
    bin=static_cast<std::uint8_t>(source);stored=static_cast<std::uint8_t>(dest);
    return true;
}
#endif
#ifdef PG_ADVANCED_GEOLOGY_LAB_PROBE
struct Cargo {
    std::uint64_t carrier{};
    std::uint16_t units{};
};
struct State {
    Store store{};
    Cargo cargo{};
    std::uint64_t last_tick{},last_worker{},work_ticks{},delivered{},consumed{};
};
inline bool conserved(const mining::Site& mine,const State& s) noexcept {
    // Every extracted unit is held, carried, or transferred to processing. A dead carrier's cargo remains reserved
    // by identity until recovered at its archived death location.
    return mine.stock<=mining::bin_capacity&&s.cargo.units<=cargo_capacity&&
        s.store.stock<=store_capacity&&bool(s.cargo.carrier)==bool(s.cargo.units)&&
        s.delivered>=s.consumed&&s.delivered-s.consumed==s.store.stock&&
        mine.extracted>=s.delivered&&mine.extracted-s.delivered==std::uint64_t(mine.stock)+s.cargo.units&&
        (!s.store.stock||s.store.kind==mine.kind);
}
inline bool eligible(const World& w,const mining::Site& mine,const State& s,
                     const Citizen& c,bool trained) noexcept {
    return trained&&w.tick&&w.tick>s.last_tick&&s.work_ticks!=UINT64_MAX&&
        !(mine.last_tick==w.tick&&mine.last_worker==c.id)&&
        mining::available(c,w.tick)&&c.x<width&&c.y<height&&conserved(mine,s);
}
inline Result record(State& s,const World& w,Citizen& c,Result result) noexcept {
    c.last_industrial_tick=w.tick;
    s.last_tick=w.tick;s.last_worker=c.id;++s.work_ticks;return result;
}
inline Citizen* worker_at(World& w,std::uint64_t id) noexcept {
    return mining::worker_at(w,id);
}
inline Result build(World& w,const construction::State& buildings,
        const mining::Site& mine,State& s,std::uint64_t worker,bool trained) noexcept {
    auto* c=worker_at(w,worker);
    if(!c||!eligible(w,mine,s,*c,trained)||!mining::basic_ore(mine.kind)||
       (mine.stage!=mining::Stage::operating&&mine.stage!=mining::Stage::exhausted))
        return Result::denied;
    const auto tile=construction::location(*c);
    if(tile==mine.tile||construction::occupied(buildings,tile))return Result::denied;
    const auto result=prepare(s.store,w.tiles[tile],tile,mine.kind);
    return result==Result::denied?result:record(s,w,*c,result);
}
// Wrap the existing mining primitive to prevent a miner/hauler from doing
// both jobs in the same tick, and reserve the dedicated warehouse tile.
inline mining::Result mine_work(World& w,terrain_resources::State& minerals,
        const construction::State& buildings,mining::Site& mine,const State& s,
        std::uint64_t worker,mining::Access access={}) noexcept {
    const auto* c=live_citizen(w,worker);
    if(!c||!conserved(mine,s)||(s.last_tick==w.tick&&s.last_worker==worker)||
       (s.store.stage!=construction::Stage::empty&&construction::location(*c)==s.store.tile))
        return mining::Result::denied;
    return mining::work(w,minerals,buildings,mine,worker,access);
}
inline Result haul(World& w,mining::Site& mine,State& s,std::uint64_t worker,
                   bool trained) noexcept {
    auto* c=worker_at(w,worker);
    if(!c||!eligible(w,mine,s,*c,trained)||
       s.store.stage!=construction::Stage::complete||s.store.kind!=mine.kind||
       s.store.tile>=w.tiles.size()||mine.tile>=w.tiles.size())return Result::denied;
    auto& cargo=s.cargo;
    if(cargo.units&&cargo.carrier!=worker){
        // Never transfer from a live carrier. Recover only at an actual
        // archived death position, not from a guessed or remote location.
        if(live_citizen(w,cargo.carrier))return Result::denied;
        for(std::size_t i=0;i<w.archive_count;++i){
            const auto& dead=w.archive[i].citizen;
            if(dead.id!=cargo.carrier)continue;
            if(dead.x>=width||dead.y>=height)return Result::denied;
            // The archive establishes ownership and the actual location,
            // not a live Pixel's knowledge. Do not pathfind to hidden deaths.
            if(c->x!=dead.x||c->y!=dead.y)return Result::denied;
            cargo.carrier=worker;return record(s,w,*c,Result::recovered);
        }
        return Result::denied;
    }
    const auto target=cargo.units?s.store.tile:mine.tile;
    if(cargo.units){
        if(cargo.units>store_capacity-s.store.stock)return Result::denied;
    }else if(!mine.stock||s.store.stock==store_capacity)return Result::denied;
    if(construction::location(*c)!=target){
        // Blocked travel must not count as paid movement or industrial work.
        if(!move_toward(w,*c,target%width,target/width))return Result::denied;
        return record(s,w,*c,Result::travel);
    }
    if(cargo.units){
        s.store.stock+=cargo.units;s.delivered+=cargo.units;cargo={};
        return record(s,w,*c,Result::delivered);
    }
    const auto n=std::min({unsigned(mine.stock),unsigned(cargo_capacity),
                           unsigned(store_capacity-s.store.stock)});
    mine.stock=static_cast<std::uint16_t>(mine.stock-n);
    cargo={worker,static_cast<std::uint16_t>(n)};
    return record(s,w,*c,Result::picked_up);
}
#endif
}
#endif
