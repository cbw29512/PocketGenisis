#pragma once
#ifndef PG_LAB_MVP_WIRING_EXPERIMENT
#error "Military merit review belongs to the unified lab profile"
#endif
#include "military_service_runtime.hpp"

namespace genesis::military::runtime {
enum class Review : std::uint8_t { ineligible,failed,promoted };
struct MeritPolicy {
    std::uint64_t minimum_training{},minimum_duty{},review_interval{};
    probability::BasisPoints baseline{};
    std::int64_t modifier{};
};
// Individual grades only. Command appointments have a separate actual
// roster/vacancy requirement and may not be granted by this review.
template<class Farms>
inline Review review(const equipment::Stock& stock,const World& w,
        const discovery::State& knowledge,const construction::State& sites,
        const Farms& farms,const housing::State& homes,Citizen& person,
        unsigned office,const MeritPolicy& p,const founder_policy::Sanctuary* eden) noexcept {
    if(!eden||!founder_policy::valid(*eden)||office>=construction::store_count||
       !p.minimum_training||!p.review_interval||p.baseline<100||
       p.baseline>=probability::full||!equipment::valid_custody(stock,w)||
       live_citizen(w,person.id)!=&person||!person.health||person.x>=width||person.y>=height||
       founder_policy::contains(*eden,person.x,person.y)||is_ill(person)||
       !valid_military_service(person,w.tick))return Review::ineligible;
    const auto& council=food_council::at(farms,office);
    const auto* chair=live_citizen(w,council.chair);
    const auto& b=person.military_service;
    if(!chair||b.status!=service::Status::active||b.organization!=council.store||
       unsigned(b.grade)>=unsigned(service::Grade::veteran)||
       b.last_training!=w.tick||b.last_action!=w.tick||b.last_training<b.enlisted||
       b.training<p.minimum_training||b.duty<p.minimum_duty||
       (b.review_tick&&(b.review_tick>=w.tick||w.tick-b.review_tick<p.review_interval))||
       !service::review_replay(b,w.seed,person.id)||
       !portable::ration_ready(person,w.tick)||
       !equipment::has_kind(stock,person.id,equipment::Kind::primitive)||
       !mandate::authorized(w,knowledge,sites,farms,homes,*chair,office,eden))
        return Review::ineligible;
    const auto chance=technology_effects::signed_exposure(true,
        technology_effects::Die::d100,p.baseline,p.modifier);
    if(!chance.effective_faces||chance.effective_faces>=100)return Review::ineligible;
    auto staged=person;
    auto& next=staged.military_service;
    next.review_tick=w.tick;next.review_term=council.since;
    next.review_organization=council.store;next.review_grade=unsigned(b.grade)+1;
    next.review_faces=static_cast<std::uint8_t>(chance.effective_faces);
    next.review_roll=static_cast<std::uint8_t>(service::review_draw(
        w.seed,person.id,council.store,council.since,w.tick));
    const bool passed=probability::succeeds_on<100>(next.review_roll,next.review_faces);
    if(passed&&!service::promote(next,w.tick,static_cast<service::Grade>(next.review_grade),
         []() noexcept{return true;}))return Review::ineligible;
    if(!valid_military_service(staged,w.tick))return Review::ineligible;
    person.military_service=next;
    return passed?Review::promoted:Review::failed;
}
}
