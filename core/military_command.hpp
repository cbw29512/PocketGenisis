#pragma once
#ifndef PG_LAB_MVP_WIRING_EXPERIMENT
#error "Command appointments belong to the unified lab profile"
#endif
#include "military_merit_review.hpp"

namespace genesis::military::command {
// Derived census of real, equipped, supplied and trained service members.
// No separate population or aggregate force is created. Counts are not
// calibrated combat strengths or tactical unit sizes.
using Counts=std::array<unsigned,service::grade_count>;
inline bool ready(const World& w,const Citizen& c,
        const founder_policy::Sanctuary& eden) noexcept {
    return c.health&&c.x<width&&c.y<height&&land_walkable(w,c.x,c.y)&&
        !founder_policy::contains(eden,c.x,c.y)&&valid_diseases(c)&&!is_ill(c)&&
        valid_military_service(c,w.tick)&&
        c.military_service.status==service::Status::active&&
        c.military_service.training&&c.military_service.last_training>=c.military_service.enlisted&&
        portable::ration_ready(c,w.tick);
}
inline Counts roster(const equipment::Stock& stock,const World& w,
        std::uint64_t organization,const founder_policy::Sanctuary& eden) noexcept {
    Counts counts{};
    if(!organization||stock.count>equipment::capacity)return counts;
    for(unsigned i=0;i<stock.count;++i){
        const auto& asset=stock.assets[i];
        if(!asset.holder||asset.organization!=organization||
           asset.kind!=equipment::Kind::primitive||!asset.condition)continue;
        const auto* c=live_citizen(w,asset.holder);
        if(c&&ready(w,*c,eden)&&c->military_service.organization==organization)
            ++counts[unsigned(c->military_service.grade)];
    }
    return counts;
}
inline unsigned lower(const Counts& counts,unsigned grade) noexcept {
    unsigned n=0;
    for(unsigned i=0;i<grade&&i<counts.size();++i)n+=counts[i];
    return n;
}
template<class Farms>
inline bool term_current(const World& w,const discovery::State& knowledge,
        const construction::State& sites,const Farms& farms,const housing::State& homes,
        const service::Book& book,unsigned office,const founder_policy::Sanctuary* eden) noexcept {
    if(office>=construction::store_count||!book.command_since)return false;
    const auto& council=food_council::at(farms,office);
    const auto* chair=live_citizen(w,council.chair);
    return chair&&book.organization==council.store&&book.command_term==council.since&&
        book.command_serial==council.formed&&book.command_chair==council.chair&&
        mandate::authorized(w,knowledge,sites,farms,homes,*chair,office,eden);
}
// Structural lower bound only: a higher office must support strictly
// more people than an entry command. Qualified policy may require more.
inline constexpr unsigned minimum_supported_roster(unsigned grade) noexcept {
    return grade>=unsigned(service::Grade::band_leader)?grade-1:0;
}
struct Policy {
    runtime::MeritPolicy merit{};
    unsigned minimum_roster{};
};
// One appointment per polity and command grade in this initial bounded
// organization model. Higher grade still requires a new real vacancy,
// qualified service, supported subordinate roster, and a D100 review.
template<class Farms>
inline runtime::Review review(const equipment::Stock& stock,const World& w,
        const discovery::State& knowledge,const construction::State& sites,
        const Farms& farms,const housing::State& homes,Citizen& person,unsigned office,
        service::Grade target,const Policy& p,const founder_policy::Sanctuary* eden) noexcept {
    const unsigned grade=unsigned(target);
    const auto& b=person.military_service;
    const auto& m=p.merit;
    if(!eden||!founder_policy::valid(*eden)||office>=construction::store_count||
       grade<unsigned(service::Grade::band_leader)||grade>=service::grade_count||
       p.minimum_roster<minimum_supported_roster(grade)||p.minimum_roster>descendant_capacity||
       !m.minimum_training||!m.review_interval||m.baseline<100||m.baseline>=probability::full||
       !equipment::valid_custody(stock,w)||live_citizen(w,person.id)!=&person||
       !ready(w,person,*eden)||!equipment::has_kind(stock,person.id,equipment::Kind::primitive)||
       (grade!=unsigned(b.grade)+1&&(grade!=unsigned(b.grade)||b.command_since))||
       b.last_training!=w.tick||b.last_action!=w.tick||b.training<m.minimum_training||
       b.duty<m.minimum_duty||(b.review_tick&&(b.review_tick>=w.tick||
        w.tick-b.review_tick<m.review_interval))||!service::review_replay(b,w.seed,person.id))
        return runtime::Review::ineligible;
    const auto& council=food_council::at(farms,office);
    const auto* chair=live_citizen(w,council.chair);
    if(!chair||chair->id==person.id||b.organization!=council.store||
       !mandate::authorized(w,knowledge,sites,farms,homes,*chair,office,eden))
        return runtime::Review::ineligible;
    const auto counts=roster(stock,w,b.organization,*eden);
    const auto below=lower(counts,grade);
    const unsigned self=unsigned(b.grade)<grade?1u:0u;
    if(below<self)return runtime::Review::ineligible;
    const auto subordinates=below-self;
    if(subordinates<p.minimum_roster-1)return runtime::Review::ineligible;
    for(std::size_t i=0;i<w.descendant_count;++i){
        const auto& other=w.descendants[i];
        if(other.id!=person.id&&unsigned(other.military_service.grade)==grade&&
           term_current(w,knowledge,sites,farms,homes,other.military_service,office,eden))
            return runtime::Review::ineligible;
    }
    const auto exposure=technology_effects::signed_exposure(true,
        technology_effects::Die::d100,m.baseline,m.modifier);
    if(!exposure.effective_faces||exposure.effective_faces>=100)return runtime::Review::ineligible;
    auto staged=person;
    auto& next=staged.military_service;
    next.review_tick=w.tick;next.review_term=council.since;
    next.review_organization=council.store;next.review_grade=static_cast<std::uint8_t>(grade);
    next.review_faces=static_cast<std::uint8_t>(exposure.effective_faces);
    next.review_roll=static_cast<std::uint8_t>(service::review_draw(
        w.seed,person.id,council.store,council.since,w.tick));
    const bool passed=probability::succeeds_on<100>(next.review_roll,next.review_faces);
    if(passed){
        if(grade!=unsigned(b.grade)&&!service::promote(next,w.tick,target,
            []() noexcept{return true;}))return runtime::Review::ineligible;
        next.command_since=w.tick;next.command_term=council.since;
        next.command_serial=council.formed;next.command_chair=council.chair;
        next.command_minimum=p.minimum_roster;
    }
    if(!valid_military_service(staged,w.tick))return runtime::Review::ineligible;
    person.military_service=next;
    return passed?runtime::Review::promoted:runtime::Review::failed;
}
// Finalization after council succession and actual death reconciliation.
// No per-tick roster computation in worlds with no military production.
template<class Farms>
inline bool reconcile(const equipment::Stock& stock,World& w,
        const discovery::State& knowledge,const construction::State& sites,
        const Farms& farms,const housing::State& homes,
        const founder_policy::Sanctuary* eden) noexcept {
    if(!stock.produced)return true;
    if(!eden||!founder_policy::valid(*eden)||!equipment::valid_custody(stock,w))return false;
    std::array<Counts,construction::store_count> counts{};
    std::array<bool,construction::store_count> counted{};
    std::array<std::bitset<service::grade_count>,construction::store_count> occupied{};
    for(std::size_t i=0;i<w.descendant_count;++i){
        auto& c=w.descendants[i];auto& b=c.military_service;
        if(!b.command_since)continue;
        if(!valid_military_service(c,w.tick))return false;
        unsigned office=0;
        for(;office<construction::store_count;++office)
            if(term_current(w,knowledge,sites,farms,homes,b,office,eden))break;
        const unsigned grade=unsigned(b.grade);
        if(office==construction::store_count||!ready(w,c,*eden)||
           !equipment::has_kind(stock,c.id,equipment::Kind::primitive)){
            service::revoke_command(b);continue;
        }
        if(!counted[office]){
            counts[office]=roster(stock,w,b.organization,*eden);counted[office]=true;
        }
        if(b.command_minimum<minimum_supported_roster(grade)||
           lower(counts[office],grade)<b.command_minimum-1){
            service::revoke_command(b);continue;
        }
        if(occupied[office][grade])return false;
        occupied[office].set(grade);
    }
    return true;
}
}
