#pragma once
#ifndef PG_LAB_MVP_WIRING_EXPERIMENT
#error "Military service transactions belong to unified lab profile"
#endif
#include "military_equipment_custody.hpp"
#include "technology_effects.hpp"

namespace genesis::military::runtime {
enum class Admission : std::uint8_t { ineligible,refused,enlisted };
struct ConsentPolicy {
    recruitment::Policy fitness{};
    probability::BasisPoints baseline{};
    std::int64_t modifier{};
};
template<class Farms>
inline Admission offer(equipment::Stock& stock,World& w,
        const discovery::State& knowledge,const construction::State& sites,
        const Farms& farms,const housing::State& homes,Citizen& person,unsigned office,
        std::uint64_t asset_id,const ConsentPolicy& p,
        const founder_policy::Sanctuary* eden) noexcept {
    if(!project_labor::active||!equipment::valid_custody(stock,w)||
       p.baseline<10||p.baseline>=probability::full)return Admission::ineligible;
    const auto candidate=recruitment::assess(w,knowledge,sites,farms,homes,person,office,p.fitness,eden);
    if(!candidate.actor||!candidate.ration_ready||
       !land_walkable(w,person.x,person.y)||
       !discovery::available(person)||is_ill(person)||
       discovery::is_researcher(knowledge,person.id))return Admission::ineligible;
    const auto* chair=live_citizen(w,candidate.chair);
    auto* asset=equipment::find(stock,asset_id);
    if(!chair||!asset||asset->kind!=equipment::Kind::primitive||asset->holder||
       asset->organization!=candidate.organization||
       asset->tile!=unsigned(person.y)*width+person.x||
       !mandate::authorized(w,knowledge,sites,farms,homes,*chair,office,eden))
        return Admission::ineligible;
    auto staged=person;
    auto& book=staged.military_service;
    // Same organization/term has the same seeded decision regardless of
    // offer tick. Only the first offer is admitted in that current term.
    if(!service::consent_replay(book,w.seed,person.id)||book.offered>=w.tick||
       (book.offer_organization==candidate.organization&&book.offer_term==candidate.term))
        return Admission::ineligible;
    const auto exposure=technology_effects::signed_exposure(true,
        technology_effects::Die::d1000,p.baseline,p.modifier);
    if(!exposure.effective_faces||exposure.effective_faces>=probability::faces)
        return Admission::ineligible;
    book.offered=w.tick;book.offer_organization=candidate.organization;
    book.offer_term=candidate.term;book.offer_faces=static_cast<std::uint16_t>(exposure.effective_faces);
    book.offer_roll=static_cast<std::uint16_t>(service::consent_draw(
        w.seed,person.id,candidate.organization,candidate.term));
    const bool agrees=probability::succeeds(book.offer_roll,book.offer_faces);
    if(agrees&&!service::enlist(book,person.id,person.birth_tick,w.tick,
        candidate.organization,static_cast<std::uint16_t>(candidate.occupation),
        []() noexcept{return true;}))return Admission::ineligible;
    if(!valid_military_service(staged,w.tick))return Admission::ineligible;
    person.military_service=book;
    if(agrees){asset->holder=person.id;asset->assigned=w.tick;}
    project_labor::used(w,person.id);
    return agrees?Admission::enlisted:Admission::refused;
}
// Actual service consumes the common action and the condition of a real
// assigned asset. A worn-out item is retired, never respawned. No default
// wear rate: the explicitly supplied game policy determines the debit.
template<class Farms>
inline bool duty(equipment::Stock& stock,World& w,const discovery::State& knowledge,
        const construction::State& sites,const Farms& farms,const housing::State& homes,
        Citizen& person,unsigned office,std::uint64_t asset_id,bool training,
        unsigned wear,const founder_policy::Sanctuary* eden) noexcept {
    if(!eden||!founder_policy::valid(*eden)||office>=construction::store_count||
       !wear||!equipment::valid_custody(stock,w)||person.x>=width||person.y>=height||
       !land_walkable(w,person.x,person.y)||is_ill(person))return false;
    const auto& council=food_council::at(farms,office);
    const auto* chair=live_citizen(w,council.chair);
    auto* asset=equipment::find(stock,asset_id);
    if(!chair||!asset||asset->holder!=person.id||
       asset->organization!=council.store||
       person.military_service.organization!=council.store||
       !equipment::has_kind(stock,person.id,equipment::Kind::primitive)||
       !mandate::authorized(w,knowledge,sites,farms,homes,*chair,office,eden))return false;
    return labor::credit(w,person,training,eden,[&]() noexcept {
        if(wear<asset->condition){
            asset->condition=static_cast<std::uint16_t>(asset->condition-wear);
        }else{
            const auto index=static_cast<unsigned>(asset-stock.assets.data());
            if(asset->kind==equipment::Kind::protective)++stock.retired_protective;
            for(unsigned i=index+1;i<stock.count;++i)stock.assets[i-1]=stock.assets[i];
            stock.assets[--stock.count]={};++stock.retired;
        }
        return true;
    });
}
}
