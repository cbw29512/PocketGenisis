#pragma once
#include "military_admission.hpp"

namespace genesis::military::admission_schedule {
// Transient evidence of one actually admitted, source-backed member.
// The authoritative service/stock books remain in Citizen and world state.
inline constexpr unsigned version=1;
struct Receipt {
    std::uint64_t tick{},organization{},chair{},applicant{},asset{};
    recruitment::Consent consent{};
};

// One admitted volunteer at most per invocation, not one generated soldier.
// The caller must supply an explicitly configured non-certain D100 policy.
// The gate stays inactive when that policy has not been approved by its owner.
inline bool advance(World& w,const discovery::State& knowledge,
        const construction::State& sites,const multi_field::State& farms,
        const housing::State& homes,const infrastructure::Responsibilities& shelters,
        equipment::Book& stock,const hides::Store& materials,
        const founder_policy::Sanctuary* sanctuary,recruitment::Policy policy,
        Receipt& result) noexcept {
    result={};
    if(!project_labor::active||!w.tick||!policy.configured||
       !policy.acceptance_faces||
       policy.acceptance_faces>=decision_probability::faces||
       w.descendant_count>w.descendants.size()||
       !hides::valid(materials,w.tick)||
       !material_tools::custodians_match_world(materials.tools,w)||
       !admission::valid_custody(w,stock)||
       stock.manufactured!=materials.equipment_made)return false;

    // Rotate the first reviewed current council by tick: deterministic
    // fairness, no reroll, artificial political power, or extra labor.
    const auto first=unsigned(w.tick%construction::store_count);
    for(unsigned offset=0;offset<construction::store_count;++offset){
        const auto slot=(first+offset)%construction::store_count;
        const auto& office=food_council::at(farms,slot);
        if(!office.store||!office.chair||!office.mandate_since)continue;
        const auto* chair=live_citizen(w,office.chair);
        if(!chair)continue;
        const auto term=polity::authority_term(w,knowledge,sites,farms,homes,
            *chair,office.store,sanctuary);
        if(!term.organization||!mandate::for_term(farms,term))continue;
        recruitment::Consent best{};
        std::uint64_t best_asset=0;
        // No all-pairs combat scan. Every participant is considered once
        // under the real current term, using a private stable D100 consent.
        for(std::size_t i=0;i<w.descendant_count;++i){
            const auto& candidate=w.descendants[i];
            const auto staged=labor::prepare_voluntary_enlistment(
                w,knowledge,sites,farms,homes,shelters,*chair,candidate,
                term.organization,sanctuary,policy);
            if(!staged.candidate.pixel||!staged.consent.accepted||
               !recruitment::valid(staged.consent))continue;
            if(candidate.x>=width||candidate.y>=height)continue;
            const auto tile=unsigned(candidate.y)*width+candidate.x;
            std::uint64_t asset=0;
            // The finite book is sorted by permanent item ID.
            for(unsigned n=0;n<stock.count;++n){
                const auto& item=stock.assets[n];
                if(item.kind==equipment::Kind::basic&&item.producer&&
                   item.production_community&&item.organization==term.organization&&
                   !item.holder&&item.tile==tile&&item.changed_tick<w.tick){
                    asset=item.id;break;
                }
            }
            if(asset&&recruitment::preferred(staged.consent,best)){
                best=staged.consent;best_asset=asset;
            }
        }
        if(!best_asset)continue;
        // The shared ID lookup is read-only by design. Resolve the stable
        // slot only at the final commit boundary to obtain the live owner.
        const auto live=live_slot(w,best.pixel);
        if(live<2||live>=live_capacity)return false;
        auto& candidate=w.descendants[live-2];
        recruitment::Consent committed{};
        if(!admission::enlist(w,knowledge,sites,farms,homes,
              shelters,stock,materials,*chair,candidate,term.organization,
              best_asset,sanctuary,policy,committed))return false;
        // No mutation after this point except returning the verified receipt.
        result={w.tick,term.organization,chair->id,candidate.id,best_asset,committed};
        return true;
    }
    return false;
}
} // namespace genesis::military::admission_schedule
