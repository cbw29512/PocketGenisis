#pragma once
#if !defined(PG_LAB_MVP_WIRING_EXPERIMENT) || !defined(PG_LAB_PLANET_ENDOWMENT_EXPERIMENT)
#error "Prospecting requires the unified planet and career profile"
#endif
#include "terrain_resources.hpp"
#include "technology_effects.hpp"
#include "career_role_registry.hpp"
#include "land_movement.hpp"
#include "construction.hpp"
#include <bitset>

namespace genesis::prospecting {
inline constexpr unsigned version=1;
struct Receipt {std::uint64_t tick{},actor{};unsigned tile{},before{},after{},kind{};};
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
}
