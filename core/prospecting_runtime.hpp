#pragma once
#if !defined(PG_LAB_MVP_WIRING_EXPERIMENT) || !defined(PG_LAB_PLANET_ENDOWMENT_EXPERIMENT)
#error "Prospecting requires the unified planet and career profile"
#endif
#include "terrain_resources.hpp"
#include "mining_work.hpp"
#include "technology_effects.hpp"
#include "career_role_registry.hpp"
#include "land_movement.hpp"
#include "construction.hpp"
#include <bitset>

namespace genesis::prospecting {
inline constexpr unsigned version=2;
struct Receipt {
    std::uint64_t tick{},actor{};
    unsigned tile{},before{},after{},kind{},operation{};
    unsigned ore_before{},ore_after{},bin_before{},bin_after{},tool_before{},tool_after{};
    unsigned wood_before{},wood_after{},stone_before{},stone_after{};
};
using Sink=bool(*)(void*,const Receipt&) noexcept;
inline Sink sink=nullptr;
inline void* context=nullptr;
struct Pulse {std::uint64_t tick{};std::bitset<std::size_t(width)*height> worked{};};
inline Pulse* active=nullptr;
class Scope {
    Pulse pulse_{};Pulse* prior_{active};
public:
    explicit Scope(std::uint64_t tick) noexcept {pulse_.tick=tick;active=&pulse_;}
    Scope(const Scope&)=delete;
    ~Scope(){active=prior_;}
};
// A worker may inspect either an empty or occupied geological tile, not
// infer its hidden kind when choosing a job. Physical occupation and real
// retained personal knowledge gate the actual paid action.
inline bool eligible(const World& w,const terrain_resources::State& geology,
        const discovery::State& research,const construction::State& sites,const Citizen& c,
        const founder_policy::Sanctuary* sanctuary) noexcept {
    if(w.tick==UINT64_MAX||!founder_policy::may_work(c,w.tick)||!discovery::available(c)||
       is_ill(c)||!land_walkable(w,c.x,c.y)||discovery::inside_sanctuary(c,sanctuary)||
       discovery::is_researcher(research,c.id)||!discovery::actor_knows(research,c,discovery::ore_recognition)||
       !technology_effects::retained(research,c,discovery::ore_recognition).level||
       !career::work_time::can_credit(c.career_time,unsigned(career::registry::Role::prospector),w.tick+1))return false;
    const auto* holder=discovery::holder_at(research,c.id);
    if(!holder||!(holder->known&discovery::tech_bit(discovery::ore_recognition)))return false;
    const auto tile=construction::location(c);
    if(!active||active->tick!=w.tick+1||active->worked[tile]||construction::occupied(sites,tile))return false;
    return geology.deposits[tile].survey_progress<terrain_resources::survey_ticks;
}
inline bool work(World& w,terrain_resources::State& geology,const discovery::State& research,
        const construction::State& sites,Citizen& worker,const founder_policy::Sanctuary* sanctuary) noexcept {
    if(!eligible(w,geology,research,sites,worker,sanctuary))return false;
    const auto tile=construction::location(worker);
    auto& deposit=geology.deposits[tile];auto candidate=deposit;
    unsigned progress=candidate.survey_progress;
    if(!terrain_resources::survey_step(candidate,progress,terrain_resources::basic_survey_kind(candidate.kind)))return false;
    candidate.survey_progress=static_cast<std::uint8_t>(progress);
    const Receipt receipt{w.tick+1,worker.id,tile,deposit.survey_progress,progress,
        candidate.discovered?unsigned(candidate.kind):0u};
    return career::registry::admit_paid_task(career::registry::Role::prospector,worker,w.tick+1,[&]() noexcept {
        if(!sink||!sink(context,receipt))return false;
        deposit=candidate;active->worked[tile]=true;worker.action=Action::prospect;return true;
    });
}
// One shared local finite transaction, using the existing site preparation,
// stone-tool and extraction primitive. No advanced deposit is accessible.
inline mining::Result plan_mine(const terrain_resources::Deposit& d,const Tile& t,
        terrain_resources::Deposit& next,Tile& ground) noexcept {
    next=d;ground=t;
    if(!d.discovered||!terrain_resources::basic_survey_kind(d.kind)||
       d.mine_progress>mining::build_ticks+1||d.ore_bin>mining::bin_capacity||
       d.mined_total!=d.ore_bin||d.mine_tool>construction::tools::durability||
       (unsigned(d.mined_total)+d.mine_tool)%construction::tools::durability)return mining::Result::denied;
    mining::Site site{};
    site.kind=d.kind;site.stock=d.ore_bin;site.extracted=d.mined_total;
    site.tool={d.mine_tool,(unsigned(d.mined_total)+d.mine_tool)/construction::tools::durability,d.mined_total};
    if(!d.mine_progress)site.stage=mining::Stage::surveyed;
    else if(d.mine_progress<=mining::build_ticks){site.stage=mining::Stage::building;site.progress=d.mine_progress-1;}
    else site.stage=d.remaining?mining::Stage::operating:mining::Stage::exhausted;
    const auto result=mining::operate(next,ground,site);
    if(result==mining::Result::denied)return result;
    next.mine_progress=site.stage==mining::Stage::building?site.progress+1:mining::build_ticks+1;
    next.ore_bin=static_cast<std::uint8_t>(site.stock);
    next.mined_total=static_cast<std::uint16_t>(site.extracted);
    next.mine_tool=site.tool.remaining;
    return result;
}
inline bool mine_eligible(const World& w,const terrain_resources::State& geology,
        const discovery::State& research,const construction::State& sites,const Citizen& c,
        const founder_policy::Sanctuary* sanctuary) noexcept {
    if(w.tick==UINT64_MAX||!founder_policy::may_work(c,w.tick)||!discovery::available(c)||
       is_ill(c)||!land_walkable(w,c.x,c.y)||discovery::inside_sanctuary(c,sanctuary)||
       discovery::is_researcher(research,c.id)||!discovery::actor_knows(research,c,discovery::mining)||
       !technology_effects::retained(research,c,discovery::mining).level||
       !career::work_time::can_credit(c.career_time,unsigned(career::registry::Role::miner),w.tick+1))return false;
    const auto* holder=discovery::holder_at(research,c.id);
    if(!holder||!(holder->known&discovery::tech_bit(discovery::mining)))return false;
    const auto tile=construction::location(c);
    if(!active||active->tick!=w.tick+1||active->worked[tile]||construction::occupied(sites,tile))return false;
    terrain_resources::Deposit next{};Tile ground{};
    return plan_mine(geology.deposits[tile],w.tiles[tile],next,ground)!=mining::Result::denied;
}
inline bool mine(World& w,terrain_resources::State& geology,const discovery::State& research,
        const construction::State& sites,Citizen& worker,const founder_policy::Sanctuary* sanctuary) noexcept {
    if(!mine_eligible(w,geology,research,sites,worker,sanctuary))return false;
    const auto tile=construction::location(worker);
    auto& deposit=geology.deposits[tile];auto& local=w.tiles[tile];
    terrain_resources::Deposit next{};Tile ground{};
    const auto result=plan_mine(deposit,local,next,ground);
    if(result==mining::Result::denied)return false;
    const Receipt row{w.tick+1,worker.id,tile,deposit.mine_progress,next.mine_progress,
        unsigned(deposit.kind),unsigned(result),deposit.remaining,next.remaining,deposit.ore_bin,next.ore_bin,
        deposit.mine_tool,next.mine_tool,local.wood,ground.wood,local.stone,ground.stone};
    return career::registry::admit_paid_task(career::registry::Role::miner,worker,w.tick+1,[&]() noexcept {
        if(!sink||!sink(context,row))return false;
        deposit=next;local=ground;active->worked[tile]=true;worker.action=Action::process_material;return true;
    });
}

}
