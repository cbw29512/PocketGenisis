#pragma once
#include "terrain_resources.hpp"
#include "construction.hpp"
#include "construction_tools.hpp"
#include "population.hpp"

#ifdef PG_ADVANCED_GEOLOGY_LAB_PROBE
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
inline constexpr unsigned survey_ticks=3,build_ticks=8,wood_cost=4,stone_cost=3;
inline constexpr std::uint16_t bin_capacity=32;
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
inline bool available(const Citizen& c,std::uint64_t tick) noexcept {
    return c.id>=3&&life_stage(c,tick)>=LifeStage::adult&&c.health>=50&&
           c.hunger<12&&c.thirst<12&&c.action==Action::idle
#ifdef PG_FATIGUE_PROBE
           &&c.fatigue<72
#endif
           ;
}
inline Result work(World& w,terrain_resources::State& minerals,
        const construction::State& buildings,Site& s,std::uint64_t worker,
        Access access={}) noexcept {
    // One admitted local worker action per site per tick. The future
    // scheduler must also arbitrate the same worker across all sites/jobs.
    const auto* c=live_citizen(w,worker);
    if(!c||!w.tick||w.tick<=s.last_tick||!available(*c,w.tick)||
       c->x>=width||c->y>=height||s.labor==UINT64_MAX||
       unsigned(s.stage)>unsigned(Stage::exhausted))return Result::denied;
    const auto tile=construction::location(*c);
    if(s.stage!=Stage::empty&&s.tile!=tile)return Result::denied;
    if(construction::occupied(buildings,tile))return Result::denied;
    auto& deposit=minerals.deposits[tile];
    auto& ground=w.tiles[tile];
    const auto admit=[&](Result result) noexcept {
        s.last_tick=w.tick;s.last_worker=worker;++s.labor;return result;
    };
    if(s.stage==Stage::empty||s.stage==Stage::prospecting){
        if(!access.prospecting||s.progress>=survey_ticks)return Result::denied;
        s.tile=tile;s.stage=Stage::prospecting;
        if(++s.progress<survey_ticks)return admit(Result::survey_work);
        s.kind=deposit.kind;s.progress=0;s.stage=Stage::surveyed;
        if(deposit.kind!=terrain_resources::Mineral::none)deposit.discovered=1;
        return admit(Result::survey_complete);
    }
    if(!access.mining||!basic_ore(s.kind)||deposit.kind!=s.kind||!deposit.discovered)
        return Result::denied;
    if(s.stage==Stage::surveyed){
        if(!deposit.remaining||ground.wood<wood_cost||ground.stone<stone_cost)
            return Result::denied;
        ground.wood-=wood_cost;ground.stone-=stone_cost;
        s.stage=Stage::building;s.progress=0;
        return admit(Result::started);
    }
    if(s.stage==Stage::building){
        if(s.progress>=build_ticks)return Result::denied;
        if(++s.progress==build_ticks){
            s.stage=Stage::operating;s.progress=0;return admit(Result::built);
        }
        return admit(Result::building);
    }
    if(s.stage!=Stage::operating||!deposit.remaining||s.stock>=bin_capacity||
       !construction::tools::valid(s.tool)||s.extracted==UINT64_MAX)
        return Result::denied;
    if(!s.tool.remaining){
        if(!ground.stone||s.tool.crafted>=UINT64_MAX/construction::tools::durability)
            return Result::denied;
        --ground.stone;++s.tool.crafted;s.tool.remaining=construction::tools::durability;
        return admit(Result::tool_crafted);
    }
    // A paid work action moves exactly one ore unit into the mine's bin.
    // No remote delivery, free tool creation, or extraction beyond stock.
    if(terrain_resources::extract(deposit,s.kind,1,s.stock,bin_capacity)!=1)
        return Result::denied;
    --s.tool.remaining;++s.tool.assisted;++s.extracted;
    if(!deposit.remaining)s.stage=Stage::exhausted;
    return admit(Result::extracted);
}
}
#endif
