#pragma once
#include "world.hpp"
#include "probability.hpp"
#ifdef PG_D1000_RESEARCH_PROBE
#include "annual_research.hpp"
#endif
#include <algorithm>
#include <cstdlib>

namespace genesis::discovery {
enum Tech : std::uint8_t { fire,stone_tools,shelter,cooking,food_storage,
#ifdef PG_AGRICULTURE_PROBE
    farming,
#endif
#ifdef PG_IRRIGATION_PROBE
    irrigation,
#endif
#ifdef PG_LIVESTOCK_PROBE
    husbandry,
#endif
#ifdef PG_MANURE_PROBE
    soil_amendment,
#endif
#ifdef PG_FOOD_DRYING_PROBE
    heat_drying,
#endif
    tech_count };
using Mask=std::uint16_t;
static_assert(tech_count<=16,"technology mask capacity");
inline constexpr Mask tech_bit(Tech t) noexcept {return static_cast<Mask>(1u<<t);}
struct Rule {
    const char* name;
    Mask prerequisites;
    unsigned wood,stone,food,chance;
};
inline constexpr std::array<Rule,tech_count> rules{{
    {"Fire",0,2,1,0,70},
    {"Stone tools",0,0,3,0,70},
    {"Basic shelter",tech_bit(stone_tools),4,2,0,50},
    {"Cooking",tech_bit(fire),1,0,2,50},
    {"Food storage",tech_bit(stone_tools),3,1,2,50}
#ifdef PG_AGRICULTURE_PROBE
    ,{"Farming",static_cast<Mask>(tech_bit(stone_tools)|tech_bit(food_storage)),2,1,4,35}
#endif
#ifdef PG_IRRIGATION_PROBE
    ,{"Irrigation",tech_bit(farming),3,2,2,30}
#endif
#ifdef PG_LIVESTOCK_PROBE
    ,{"Animal husbandry",tech_bit(farming),3,1,3,30}
#endif
#ifdef PG_MANURE_PROBE
    ,{"Soil amendment",static_cast<Mask>(tech_bit(farming)|tech_bit(husbandry)),1,1,2,40}
#endif
#ifdef PG_FOOD_DRYING_PROBE
    ,{"Heat-assisted drying",static_cast<Mask>(tech_bit(fire)|tech_bit(food_storage)),2,0,2,45}
#endif
}};
inline constexpr unsigned work_required=30;
inline constexpr std::uint64_t normal_cadence=43200,probe_cadence=60,stall_limit=600;
struct Record {std::uint64_t tick{},founder{};};
struct Experiment {
    std::uint8_t owner{},tech{},work{};
    bool active{};
    std::uint64_t last_work_tick{};
};
struct State {
#ifdef PG_D1000_RESEARCH_PROBE
    // Transitional per-founder records; community ownership is not yet admitted.
    std::array<std::array<genesis::annual_research::AnnualState,tech_count>,2> annual{};
#endif
    std::array<Mask,2> known{};
    std::array<Record,tech_count> first{};
    Experiment job{};
    std::uint64_t attempts{},successes{},failures{},abandoned{},last_opportunity{},last_teaching{};
};
enum class EventKind : std::uint8_t { none,started,failed,discovered,learned,taught,abandoned };
struct Event {EventKind kind{};std::uint8_t tech{};std::uint64_t founder{};};
inline bool available(const Citizen& c) noexcept {
    return c.health>=50&&c.hunger<12&&c.thirst<12&&c.action==Action::idle;
}
inline bool eligible(Mask known,Tech tech) noexcept {
    const auto& rule=rules[tech];
    return !(known&tech_bit(tech))&&(known&rule.prerequisites)==rule.prerequisites;
}
// Shared admission predicate for work reservation and actual material debit.
inline bool research_eligible(const State& s,unsigned owner,Tech tech,std::uint64_t tick) noexcept {
#ifdef PG_D1000_RESEARCH_PROBE
    const auto& annual=s.annual[owner][tech];
    return (!annual.checked||annual.last_year<tick/normal_cadence)&&
        annual.level<5&&(s.known[owner]&rules[tech].prerequisites)==rules[tech].prerequisites;
#else
    (void)tick;
    return eligible(s.known[owner],tech);
#endif
}
inline bool affordable(const Tile& tile,const Rule& rule) noexcept {
    return tile.wood>=rule.wood&&tile.stone>=rule.stone&&tile.food>=rule.food;
}
inline unsigned chance(const Citizen& c,Tech tech,std::uint64_t tick=0) noexcept {
#ifdef PG_D1000_RESEARCH_PROBE
    // Founders have no biological aptitude or personality modifiers.
    if(c.id==1||c.id==2) return rules[tech].chance;
#endif
    // Centered traits add at most five percentage points either way.
    const int modifier=(int(c.personality[0])+int(c.personality[3])-100)/20;
    const auto baseline=static_cast<unsigned>(int(rules[tech].chance)+modifier);
#ifdef PG_INHERITED_INTELLIGENCE_PROBE
    // A completed, paid experiment can fail at any score. The reference
    // score preserves legacy odds; personality remains a separate effect.
    const auto percent=80u+(std::min(100u,effective_score(c,c.intelligence,tick,Capability::intelligence))*40u+50u)/100u;
    return std::clamp((baseline*percent+50u)/100u,1u,99u);
#else
    (void)tick;return baseline;
#endif
}
inline Tile& local(World& w,const Citizen& c) noexcept {
    return w.tiles[std::size_t(c.y)*width+c.x];
}
inline Event teach(const World& w,State& s) noexcept {
    // A teaching opportunity waits for free time instead of sampling one fixed phase.
    if(s.job.active||w.tick-s.last_teaching<60||!available(w.founders[0])||!available(w.founders[1])) return {};
    const auto& a=w.founders[0];const auto& b=w.founders[1];
#ifdef PG_D1000_RESEARCH_PROBE
    // Knowledge transfer requires actual co-location in the new rules.
    if(a.x!=b.x||a.y!=b.y) return {};
#else
    if(std::abs(int(a.x)-int(b.x))+std::abs(int(a.y)-int(b.y))>2) return {};
#endif
    for(unsigned i=0;i<2;++i) for(unsigned k=0;k<tech_count;++k) {
        const auto tech=static_cast<Tech>(k);
        if(s.job.active&&s.job.owner==i&&s.job.tech==k) continue;
        if((s.known[1-i]&tech_bit(tech))&&eligible(s.known[i],tech)) {
#ifdef PG_D1000_RESEARCH_PROBE
            // Teaching transfers basic retained knowledge, not research attempts.
            auto& learned=s.annual[i][k];
            learned.level=std::max<std::uint8_t>(learned.level,1);
            learned.historical_max=std::max(learned.historical_max,learned.level);
#endif
            s.known[i]|=tech_bit(tech);s.last_teaching=w.tick;
            return {EventKind::taught,static_cast<std::uint8_t>(k),w.founders[i].id};
        }
    }
    return {};
}
// Called once after a successful authoritative tick. The disposable policy may
// reserve discretionary time; urgent survival actions are never replaced.
inline Event advance(World& w,State& s,std::uint64_t cadence=normal_cadence) noexcept {
    if(!cadence||!w.tick) return {};
    if(s.job.active) {
        auto& job=s.job;auto& c=w.founders[job.owner];
#ifdef PG_D1000_RESEARCH_PROBE
        // A paid job cannot receive work twice for the same authoritative tick.
        if(w.tick<=job.last_work_tick) return {};
#endif
        if(available(c)) {
            job.last_work_tick=w.tick;
            ++job.work;
        } else if(w.tick-job.last_work_tick>=stall_limit) {
            job.active=false;++s.abandoned;
            return {EventKind::abandoned,job.tech,c.id};
        }
        if(job.work==work_required) {
            const auto tech=static_cast<Tech>(job.tech);
            // Preserve the existing seeded draw and legacy replay until the new
            // rules identity is qualified. Each old face maps to ten d1000 faces.
            std::uint32_t roll{};
#ifdef PG_D1000_RESEARCH_PROBE
            w.streams[research].bounded(probability::faces,roll);
#else
            w.streams[research].bounded(100,roll);
            roll*=10u;
#endif
            job.active=false;
#ifdef PG_D1000_RESEARCH_PROBE
            // One application. The counterweight is this technology's retained
            // level, not a penalty on any other roll. Contributors stay the
            // founder who paid the work; there is no community census here.
            const auto complexity=genesis::annual_research::research_complexity_modifier(
                s.annual[job.owner][tech].level,5);
            const auto result=genesis::annual_research::resolve(s.annual[job.owner][tech],
                w.tick/normal_cadence,5,
                {static_cast<probability::BasisPoints>(chance(c,tech,w.tick)*100u),complexity,1,true,true},roll);
            if(result.outcome!=genesis::annual_research::Outcome::advanced) {
#else
            if(!probability::succeeds(roll, probability::research_threshold(
                    static_cast<probability::BasisPoints>(chance(c,tech,w.tick)*100u)))) {
#endif
                ++s.failures;return {EventKind::failed,job.tech,c.id};
            }
            ++s.successes;s.known[job.owner]|=tech_bit(tech);
            const bool first=!s.first[tech].founder;
            if(first) s.first[tech]={w.tick,c.id};
            return {first?EventKind::discovered:EventKind::learned,job.tech,c.id};
        }
        return {}; // Do not teach during an active experiment.
    }
    // Prefer sharing an existing solution when both founders have free time.
    const auto shared=teach(w,s);
    if(shared.kind!=EventKind::none) return shared;
    // Cooldown measured from admission, not a one-tick sampling window.
    if(w.tick-s.last_opportunity>=cadence) {
        std::array<std::uint8_t,2*tech_count> candidates{};
        unsigned count=0;
        for(unsigned i=0;i<2;++i) {
            auto& c=w.founders[i];
            if(!available(c)) continue;
            for(unsigned k=0;k<tech_count;++k)
                if(research_eligible(s,i,static_cast<Tech>(k),w.tick)&&affordable(local(w,c),rules[k]))
                    candidates[count++]=static_cast<std::uint8_t>(i*tech_count+k);
        }
        if(count) {
            std::uint32_t pick{};w.streams[research].bounded(count,pick);
            const auto selected=candidates[pick];
            const auto owner=static_cast<std::uint8_t>(selected/tech_count);
            const auto tech=static_cast<std::uint8_t>(selected%tech_count);
            auto& c=w.founders[owner];auto& tile=local(w,c);const auto& rule=rules[tech];
            tile.wood-=rule.wood;tile.stone-=rule.stone;tile.food-=rule.food;
            s.job={owner,tech,0,true,w.tick};++s.attempts;s.last_opportunity=w.tick;
            return {EventKind::started,tech,c.id};
        }
    }
    return {};
}
inline unsigned discovered(const State& s) noexcept {
    unsigned n=0;for(const auto& record:s.first) if(record.founder) ++n;return n;
}
// Levels above 1 are research upgrades. Teaching can set a level to 1 and
// nothing in the world step lowers a level, so this is a readout of retained
// state rather than a separate ledger.
inline unsigned retained_upgrades(const State& s) noexcept {
    unsigned n=0;
#ifdef PG_D1000_RESEARCH_PROBE
    for(const auto& owner:s.annual) for(const auto& tech:owner)
        if(tech.level>1) n+=static_cast<unsigned>(tech.level-1);
#else
    (void)s;
#endif
    return n;
}
// Completed experiments each spend work_required available actions. Abandoned
// partial progress is not retained, so it is not included.
inline std::uint64_t completed_research_labor(const State& s) noexcept {
    return (s.successes+s.failures)*work_required;
}
} // namespace genesis::discovery
