#pragma once
#include "military_labor.hpp"
#include "military_population.hpp"
#include "raw_hide_store.hpp"
#include "material_tool_custody_validation.hpp"
#include "military_training_equipment.hpp"
#include "military_service_history.hpp"

namespace genesis::military::admission {
// One shared individual D100 consent primitive. Service admission must not
// invent a second resolver, seed domain, historical curve or default rate.
// The source-specific policy is merely the existing approved face count.
using Policy=recruitment::Policy;
using Decision=recruitment::Consent;

// A verified, physical service issue is atomic across active service,
// named manufactured stock, and the single existing shared labor action.
inline bool enlist(World& w,const discovery::State& knowledge,const construction::State& sites,
        const multi_field::State& farms,const housing::State& homes,
        const infrastructure::Responsibilities& shelters,equipment::Book& stock,
        const hides::Store& materials,
        const Citizen& chair,Citizen& applicant,std::uint64_t organization,std::uint64_t asset,
        const founder_policy::Sanctuary* sanctuary,Policy policy,Decision& decision) noexcept {
    decision={};
    // Actual military admission never reaches certainty; the read-only
    // universal consent test may still verify the D100 full-face boundary.
    if(!policy.configured||!policy.acceptance_faces||
       policy.acceptance_faces>=decision_probability::faces||
       !hides::valid(materials,w.tick)||
       !material_tools::custodians_match_world(materials.tools,w)||
       !equipment::valid(w,stock)||
       stock.manufactured!=materials.equipment_made)return false;
    const auto approved=labor::prepare_voluntary_enlistment(
        w,knowledge,sites,farms,homes,shelters,chair,applicant,
        organization,sanctuary,policy);
    const auto& candidate=approved.candidate;
    const auto& consent=approved.consent;
    if(candidate.pixel!=applicant.id||candidate.tick!=w.tick||
       !recruitment::valid(consent)||!consent.accepted||
       !consent.effective_strength||!consent.inclination||
       consent.acceptance_faces>=decision_probability::faces)return false;
    const auto* item=equipment::find(stock,asset);
    if(!item||item->kind!=equipment::Kind::basic||!item->producer||
       !item->production_community||item->holder||item->condition<=1||item->organization!=organization||
       item->tile!=unsigned(applicant.y)*width+applicant.x||item->changed_tick>=w.tick)return false;
    // Stage the full source-specific term in the same resident book before
    // a physical checkout. All checks are side-effect-free up to issue().
    auto staged=applicant;
    staged.military_service=candidate.service_book;
    auto& b=staged.military_service;
    b.admission={asset,candidate.authority.chair,candidate.mandate_since,
        static_cast<std::uint8_t>(consent.effective_strength),
        static_cast<std::uint8_t>(consent.inclination),
        static_cast<std::uint8_t>(consent.acceptance_faces),
        static_cast<std::uint8_t>(consent.face)};
    if(!valid_military_service(staged,w.tick)||!service::runtime_admitted(b)||
       !equipment::issue(stock,w,asset,organization,applicant))return false;
    const auto before_service=applicant.military_service;
    applicant.military_service=b;
    service_history::publish(w.tick,applicant.id,service_history::Kind::enlisted,before_service,b);
    project_labor::used(w,applicant.id);
    decision=consent;
    return true;
}
// Verify cross-owner custody at canonical integrated boundaries. A
// historical term retains its receipt even after the item is retired.
// No active service may reference a foreign, missing or duplicate load.
inline bool valid_custody(const World& w,const equipment::Book& stock) noexcept {
    if(!equipment::valid(w,stock))return false;
    // Validate custody in both directions: every carried service load
    // must belong to the active term that names it. A living civilian
    // or former soldier alone is not evidence of legitimate issue.
    for(unsigned i=0;i<stock.count;++i){
        const auto& item=stock.assets[i];
        if(!item.holder)continue;
        const auto* holder=live_citizen(w,item.holder);
        if(!holder||holder->military_service.status!=service::Status::active||
           !service::runtime_admitted(holder->military_service)||
           service::current_asset(holder->military_service)!=item.id||
           holder->military_service.organization!=item.organization)return false;
    }
    // An appointment is exclusive to its physical organization. Reject
    // duplicated persisted command authority even when both loads are valid.
    std::array<std::uint64_t,construction::store_count> appointed{};
    unsigned appointed_count=0;
    for(unsigned n=0;n<w.descendant_count;++n){
        const auto& c=w.descendants[n];const auto& b=c.military_service;
        if(b.command_since){
            if(b.status!=service::Status::active||b.grade!=service::Grade::band_leader||
               appointed_count>=appointed.size())return false;
            for(unsigned i=0;i<appointed_count;++i)if(appointed[i]==b.organization)return false;
            appointed[appointed_count++]=b.organization;
        }
        if(b.status==service::Status::never)continue;
        if(!service::runtime_admitted(b)||b.admission.asset>stock.received||b.replacement_asset>stock.received||
           b.admission.chair>=w.next_citizen_id)return false;
        if(b.status!=service::Status::active)continue;
        const auto id=service::current_asset(b);
        unsigned lo=0,hi=stock.count;
        while(lo<hi){const auto mid=lo+(hi-lo)/2;
            if(stock.assets[mid].id<id)lo=mid+1;else hi=mid;}
        if(lo>=stock.count)return false;
        const auto& a=stock.assets[lo];
        if(a.id!=id||a.holder!=c.id||a.organization!=b.organization||
           a.kind!=equipment::Kind::basic||!a.producer||
           a.received_tick>=service::current_issue_tick(b)||a.changed_tick<service::current_issue_tick(b))return false;
    }
    return true;
}
// Canonical admitted service exit: settle both physical custody owners.
// Keep the single existing service transition and workshop release. Only
// snapshot the one issued asset, not the entire bounded equipment book.
template<class Verified>
inline bool end_service(const World& w,Citizen& soldier,equipment::Book& stock,
        hides::Store& materials,service::Status reason,
        const Verified& verified_exit,unsigned paid_condition=0) noexcept {
    static_assert(noexcept(verified_exit()),"military exit verification must not throw");
    if(paid_condition&&reason!=service::Status::deserted)return false;
    if(!valid_custody(w,stock)||stock.manufactured!=materials.equipment_made||
       soldier.military_service.status!=service::Status::active||
       live_citizen(w,soldier.id)!=&soldier)return false;
    auto* item=equipment::find(stock,service::current_asset(soldier.military_service));
    if(!item||item->holder!=soldier.id||
       (!paid_condition&&item->changed_tick>=w.tick))return false;
    const auto before=*item;
    const auto before_service=soldier.military_service;
    // The existing exit owner stages service, verifies the exit, releases
    // local workshop custody and publishes the terminal service book.
    // Return the physical issued load within its verified callback; restore
    // that single asset if the subsequent workshop release refuses.
    if(!training_equipment::end_service(w,soldier,materials,reason,[&]() noexcept {
        return verified_exit()&&equipment::return_item(stock,w,before.id,soldier,paid_condition);
    })){
        *item=before;
        return false;
    }
    service_history::publish(w.tick,soldier.id,service_history::Kind::exited,
        before_service,soldier.military_service);
    return true;
}
// Bounded late recruitment: one actual admission per tick, only from
// current mandated polities with manufactured local service stock.
// No independent authority, ration grant, civilian displacement or RNG.
inline bool advance(World& w,const discovery::State& knowledge,
        const construction::State& sites,const multi_field::State& farms,
        const housing::State& homes,const infrastructure::Responsibilities& shelters,
        equipment::Book& stock,const hides::Store& materials,
        const founder_policy::Sanctuary* sanctuary,Decision& result,
        population::Policy population_policy={}) noexcept {
    result={};
    if(!project_labor::active||!stock.count||stock.count>stock.assets.size())return false;
    population::RegionalCounts totals{};bool counted=false;
    for(unsigned i=0;i<construction::store_count;++i){
        const auto& office=food_council::at(farms,i);
        if(!office.mandate_since||!office.store||!office.chair)continue;
        const auto* chair=live_citizen(w,office.chair);
        if(!chair)continue;
        const auto term=polity::authority_term(w,knowledge,sites,farms,homes,
            *chair,office.store,sanctuary);
        if(!term.organization||!mandate::for_term(farms,term))continue;
        // Index the first eligible asset per occupied tile once per polity.
        // Store a compact 1-based slot, not a 64-bit asset ID. Sorted stock
        // preserves the previous lowest-ID selection and deterministic replay.
        std::array<std::uint16_t,width*height> local_stock{};
        bool supplied=false;
        for(unsigned j=0;j<stock.count;++j){
            const auto& item=stock.assets[j];
            if(item.organization!=term.organization||item.holder||
               item.kind!=equipment::Kind::basic||!item.producer||
               !item.production_community||item.condition<=1||item.changed_tick>=w.tick||
               item.tile>=local_stock.size())continue;
            if(!local_stock[item.tile])
                local_stock[item.tile]=static_cast<std::uint16_t>(j+1);
            supplied=true;
        }
        if(!supplied)continue;
        if(!counted){totals=population::regional_counts(w,sites,farms,homes,sanctuary);counted=true;}
        if(!population::vacancy(totals.for_organization(term.organization),population_policy))continue;
        Decision best{};Citizen* selected=nullptr;std::uint64_t asset=0;
        for(unsigned n=0;n<w.descendant_count;++n){
            auto& candidate=w.descendants[n];
            const auto policy=recruitment::provisional_policy(candidate.combat_inclination);
            if(!policy.configured||!policy.acceptance_faces||candidate.x>=width||
               candidate.y>=height)continue;
            const auto tile=unsigned(candidate.y)*width+candidate.x;
            const auto slot=local_stock[tile];
            if(!slot)continue;
            const auto local=stock.assets[slot-1].id;
            const auto p=labor::prepare_voluntary_enlistment(w,knowledge,sites,farms,
                homes,shelters,*chair,candidate,term.organization,sanctuary,policy);
            if(!p.consent.effective_strength||!p.consent.inclination||
               !recruitment::preferred(p.consent,best))continue;
            best=p.consent;selected=&candidate;asset=local;
        }
        if(selected&&enlist(w,knowledge,sites,farms,homes,shelters,stock,materials,
                *chair,*selected,term.organization,asset,sanctuary,
                recruitment::provisional_policy(selected->combat_inclination),result))
            return true;
    }
    return false;
}

}
