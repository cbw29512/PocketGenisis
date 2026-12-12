#pragma once
#include "terrain_resources.hpp"
#include "construction.hpp"
#include "construction_tools.hpp"
#include "population.hpp"

#if defined(PG_ADVANCED_GEOLOGY_LAB_PROBE) || defined(PG_LAB_PLANET_ENDOWMENT_EXPERIMENT)
namespace genesis::mining {
// Disposable one-site transaction. This is a work primitive, not a new
// career selector, building registry or technology knowledge authority.
enum class Stage : std::uint8_t { empty,prospecting,surveyed,building,operating,exhausted };
enum class Result : std::uint8_t { denied,survey_work,survey_complete,started,built,building,tool_crafted,extracted };
struct Access {
    // The caller must establish personal training and accessible tools.
    // False by default; the current discovery engine has no mining lessons.
    bool prospecting{},mining{};
};
inline constexpr unsigned survey_ticks=terrain_resources::survey_ticks,build_ticks=terrain_resources::mine_build_ticks,wood_cost=terrain_resources::mine_wood_cost,stone_cost=terrain_resources::mine_stone_cost;
inline constexpr std::uint16_t bin_capacity=terrain_resources::mine_bin_capacity;
struct Site {
    Stage stage{};
    std::uint16_t tile{},stock{};
    terrain_resources::Mineral kind{};
    unsigned progress{};
    construction::tools::Tool tool{};
    std::uint64_t last_tick{},last_worker{},labor{},extracted{};
};
inline bool basic_ore(terrain_resources::Mineral kind) noexcept {
    // Advanced drilling, hazardous ore handling and depth access need
    // their own qualified physical capabilities; primitive tools cannot bypass them.
    return unsigned(kind)>0&&unsigned(kind)<terrain_resources::legacy_mineral_count;
}
// Shared physical owner: both profiles pay the same preparation, tool
// fabrication and one-unit finite extraction. Caller owns admission/credit.
inline Result operate(terrain_resources::Deposit& deposit,Tile& ground,Site& s) noexcept {
    if(!basic_ore(s.kind)||deposit.kind!=s.kind||!deposit.discovered)return Result::denied;
    if(s.stage==Stage::surveyed){
        if(!deposit.remaining||ground.wood<wood_cost||ground.stone<stone_cost)return Result::denied;
        ground.wood-=wood_cost;ground.stone-=stone_cost;
        s.stage=Stage::building;s.progress=0;return Result::started;
    }
    if(s.stage==Stage::building){
        if(s.progress>=build_ticks)return Result::denied;
        if(++s.progress==build_ticks){s.stage=Stage::operating;s.progress=0;return Result::built;}
        return Result::building;
    }
    if(s.stage!=Stage::operating||!deposit.remaining||s.stock>=bin_capacity||
       !construction::tools::valid(s.tool)||s.extracted==UINT64_MAX)return Result::denied;
    if(!s.tool.remaining){
        if(!construction::tools::craft(s.tool.remaining,s.tool.crafted,ground.stone))return Result::denied;
        return Result::tool_crafted;
    }
    if(terrain_resources::extract(deposit,s.kind,1,s.stock,bin_capacity)!=1)return Result::denied;
    --s.tool.remaining;++s.tool.assisted;++s.extracted;
    if(!deposit.remaining)s.stage=Stage::exhausted;
    return Result::extracted;
}
#ifdef PG_ADVANCED_GEOLOGY_LAB_PROBE
// Resolve the active identity again on every transaction; never retain a
// transient slot across birth/death compaction.
inline Citizen* worker_at(World& w,std::uint64_t id) noexcept {
    if(w.descendant_count>descendant_capacity)return nullptr;
    const auto slot=live_slot(w,id);
    return slot>=2&&slot<live_capacity?&w.descendants[slot-2]:nullptr;
}
inline bool available(const Citizen& c,std::uint64_t tick) noexcept {
    return c.id>=3&&life_stage(c,tick)>=LifeStage::adult&&c.health>=50&&
           c.hunger<12&&c.thirst<12&&c.action==Action::idle&&c.last_industrial_tick<tick
#ifdef PG_FATIGUE_PROBE
           &&c.fatigue<72
#endif
           ;
}
inline Result work(World& w,terrain_resources::State& minerals,
        const construction::State& buildings,Site& s,std::uint64_t worker,
        Access access={}) noexcept {
    // Both the facility and the live worker must have an unused action.
    // The existing survival scheduler still owns non-industrial work.
    auto* c=worker_at(w,worker);
    if(!c||!w.tick||w.tick<=s.last_tick||!available(*c,w.tick)||
       c->x>=width||c->y>=height||s.labor==UINT64_MAX||
       unsigned(s.stage)>unsigned(Stage::exhausted))return Result::denied;
    const auto tile=construction::location(*c);
    if(s.stage!=Stage::empty&&s.tile!=tile)return Result::denied;
    if(construction::occupied(buildings,tile))return Result::denied;
    auto& deposit=minerals.deposits[tile];
    auto& ground=w.tiles[tile];
    const auto admit=[&](Result result) noexcept {
        c->last_industrial_tick=w.tick;
        s.last_tick=w.tick;s.last_worker=worker;++s.labor;return result;
    };
    if(s.stage==Stage::empty||s.stage==Stage::prospecting){
        if(!access.prospecting||s.progress>=survey_ticks)return Result::denied;
        s.tile=tile;s.stage=Stage::prospecting;
        if(!terrain_resources::survey_step(deposit,s.progress))return Result::denied;
        if(s.progress<survey_ticks)return admit(Result::survey_work);
        s.kind=deposit.kind;s.progress=0;s.stage=Stage::surveyed;
        return admit(Result::survey_complete);
    }
    if(!access.mining)return Result::denied;
    const auto result=operate(deposit,ground,s);
    return result==Result::denied?result:admit(result);
}
#endif
}
#endif
