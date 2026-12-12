#pragma once
#if !defined(PG_LAB_MVP_WIRING_EXPERIMENT) || !defined(PG_LAB_PLANET_ENDOWMENT_EXPERIMENT)
#error "Prospecting requires the unified planet and career profile"
#endif
#include "terrain_resources.hpp"
#include "ore_logistics.hpp"
#include "technology_effects.hpp"
#include "career_role_registry.hpp"
#include "land_movement.hpp"
#include "construction.hpp"
#include <bitset>

namespace genesis::prospecting {
inline constexpr unsigned version=3;
struct Receipt {
    std::uint64_t tick{},actor{};
    unsigned tile{},before{},after{},kind{},operation{};
    unsigned ore_before{},ore_after{},bin_before{},bin_after{},tool_before{},tool_after{};
    unsigned wood_before{},wood_after{},stone_before{},stone_after{};
    unsigned store_tile{},store_before{},store_after{},stored_before{},stored_after{};
    unsigned actor_from{},actor_to{};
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
    Receipt receipt{w.tick+1,worker.id,tile,deposit.survey_progress,progress,
        candidate.discovered?unsigned(candidate.kind):0u};
    receipt.actor_from=receipt.actor_to=tile;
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
       d.mined_total!=unsigned(d.ore_bin)+d.stored_ore||d.mine_tool>construction::tools::durability||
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
inline unsigned stockpile_owner(const terrain_resources::State& geology,unsigned tile) noexcept {
    for(auto source:terrain_resources::neighbors(tile))
        if(source<geology.deposits.size()&&geology.deposits[source].store_tile==tile+1)return source;
    return geology.deposits.size();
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
    if(!active||active->tick!=w.tick+1||active->worked[tile]||construction::occupied(sites,tile)||
       stockpile_owner(geology,tile)<geology.deposits.size())return false;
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
        deposit.mine_tool,next.mine_tool,local.wood,ground.wood,local.stone,ground.stone,
        deposit.store_tile,deposit.store_progress,next.store_progress,deposit.stored_ore,next.stored_ore,tile,tile};
    return career::registry::admit_paid_task(career::registry::Role::miner,worker,w.tick+1,[&]() noexcept {
        if(!sink||!sink(context,row))return false;
        deposit=next;local=ground;active->worked[tile]=true;worker.action=Action::process_material;return true;
    });
}

// Manual material movement precedes the separately gated wheels/roads/carts
// Ore Transport technology. It is work by the existing mining owner, not
// evidence that a cart, a new career or a remote warehouse exists.
enum class LocalOreTask : unsigned { none,seek_store,prepare,deliver,seek_mine };
struct LocalOreOffer {
    LocalOreTask task{};
    unsigned source{},destination{},pressure{};
};
inline bool stockpile_land(const World& w,unsigned tile,
        const founder_policy::Sanctuary* sanctuary) noexcept {
    return tile<w.tiles.size()&&land_walkable(w,tile%width,tile/width)&&
        (!sanctuary||!founder_policy::contains(*sanctuary,tile%width,tile/width));
}
inline LocalOreOffer local_ore_offer(const World& w,const terrain_resources::State& geology,
        const discovery::State& research,const construction::State& sites,const Citizen& c,
        const founder_policy::Sanctuary* sanctuary) noexcept {
    using namespace terrain_resources;
    if(w.tick==UINT64_MAX||!founder_policy::may_work(c,w.tick)||!discovery::available(c)||is_ill(c)||
       !land_walkable(w,c.x,c.y)||discovery::inside_sanctuary(c,sanctuary)||
       discovery::is_researcher(research,c.id)||!discovery::actor_knows(research,c,discovery::mining)||
       !technology_effects::retained(research,c,discovery::mining).level||
       !career::work_time::can_credit(c.career_time,unsigned(career::registry::Role::miner),w.tick+1))return {};
    const auto* holder=discovery::holder_at(research,c.id);
    if(!holder||!(holder->known&discovery::tech_bit(discovery::mining)))return {};
    const auto tile=unsigned(construction::location(c));
    if(!active||active->tick!=w.tick+1||active->worked[tile])return {};
    const auto can_start=[&](unsigned dest) noexcept {
        return stockpile_land(w,dest,sanctuary)&&!construction::occupied(sites,dest)&&
            !active->worked[dest]&&!geology.deposits[dest].mine_progress&&
            stockpile_owner(geology,dest)==geology.deposits.size()&&
            w.tiles[dest].wood>=ore_logistics::wood_cost&&w.tiles[dest].stone>=ore_logistics::stone_cost;
    };
    // Incumbent material work at the actual destination: progress the
    // existing preparation or return to a mine with real stock/work.
    const auto owner=stockpile_owner(geology,tile);
    if(owner<geology.deposits.size()){
        const auto& d=geology.deposits[owner];
        if(active->worked[owner]||!stockpile_land(w,owner,sanctuary))return {};
        if(d.store_progress<=ore_logistics::build_ticks)
            return {LocalOreTask::prepare,owner,tile,career::shortage_bps(ore_logistics::build_ticks+1,d.store_progress)};
        if(d.stored_ore>=ore_logistics::store_capacity)return {};
        terrain_resources::Deposit next{};Tile ground{};
        if(d.ore_bin||(!construction::occupied(sites,owner)&&
                plan_mine(d,w.tiles[owner],next,ground)!=mining::Result::denied))
            return {LocalOreTask::seek_mine,owner,tile,career::shortage_bps(ore_logistics::store_capacity,d.stored_ore)};
        return {};
    }
    const auto& own=geology.deposits[tile];
    if(own.mine_progress==mine_build_ticks+1&&own.ore_bin){
        if(own.store_tile){
            const unsigned dest=own.store_tile-1;
            if(!stockpile_land(w,dest,sanctuary)||active->worked[dest])return {};
            if(own.store_progress<=ore_logistics::build_ticks)
                return {LocalOreTask::seek_store,tile,dest,career::shortage_bps(ore_logistics::build_ticks+1,own.store_progress)};
            if(own.stored_ore<ore_logistics::store_capacity)
                return {LocalOreTask::deliver,tile,dest,career::shortage_bps(ore_logistics::store_capacity,own.stored_ore)};
        }else{
            for(auto dest:neighbors(tile))if(dest<geology.deposits.size()&&can_start(dest))
                return {LocalOreTask::seek_store,tile,dest,career::scale};
        }
    }
    // A worker already on an adjacent material-bearing tile can prepare a
    // new stockpile for a real mine. Never reserve an empty remote project.
    if(can_start(tile))for(auto source:neighbors(tile)){
        if(source>=geology.deposits.size()||active->worked[source]||!stockpile_land(w,source,sanctuary))continue;
        const auto& d=geology.deposits[source];
        if(d.mine_progress==mine_build_ticks+1&&d.ore_bin&&!d.store_tile)
            return {LocalOreTask::prepare,source,tile,career::scale};
    }
    return {};
}
inline bool local_ore_work(World& w,terrain_resources::State& geology,
        const discovery::State& research,const construction::State& sites,Citizen& worker,
        const founder_policy::Sanctuary* sanctuary) noexcept {
    const auto plan=local_ore_offer(w,geology,research,sites,worker,sanctuary);
    if(plan.task==LocalOreTask::none)return false;
    if(plan.task==LocalOreTask::seek_store||plan.task==LocalOreTask::seek_mine){
        const auto target=plan.task==LocalOreTask::seek_store?plan.destination:plan.source;
        // Ordinary physical movement is not paid material production.
        return move_toward(w,worker,target%width,target/width);
    }
    auto& d=geology.deposits[plan.source];auto next=d;
    const unsigned from=construction::location(worker);
    auto& ground=w.tiles[plan.destination];auto candidate=ground;
    unsigned operation=0,to=from;
    if(plan.task==LocalOreTask::prepare){
        ore_logistics::Store store{};
        if(d.store_tile){
            store.stage=construction::Stage::building;store.progress=d.store_progress-1;
            store.tile=plan.destination;store.kind=d.kind;
        }
        const auto result=ore_logistics::prepare(store,candidate,plan.destination,d.kind);
        if(result==ore_logistics::Result::denied)return false;
        operation=result==ore_logistics::Result::started?8:
                  result==ore_logistics::Result::building?9:10;
        next.store_tile=plan.destination+1;
        next.store_progress=store.progress+1;
    }else{
        Citizen probe=worker;
        if(!move_toward(w,probe,plan.destination%width,plan.destination/width)||
           construction::location(probe)!=plan.destination||
           !ore_logistics::manual_transfer(next.ore_bin,next.stored_ore))return false;
        operation=11;to=plan.destination;
    }
    const Receipt row{w.tick+1,worker.id,plan.source,d.mine_progress,next.mine_progress,unsigned(d.kind),operation,
        d.remaining,next.remaining,d.ore_bin,next.ore_bin,d.mine_tool,next.mine_tool,
        ground.wood,candidate.wood,ground.stone,candidate.stone,next.store_tile,d.store_progress,next.store_progress,
        d.stored_ore,next.stored_ore,from,to};
    return career::registry::admit_paid_task(career::registry::Role::miner,worker,w.tick+1,[&]() noexcept {
        if(!sink||!sink(context,row))return false;
        d=next;ground=candidate;active->worked[plan.source]=active->worked[plan.destination]=true;
        worker.x=to%width;worker.y=to/width;worker.action=Action::process_material;
        return true;
    });
}
}
