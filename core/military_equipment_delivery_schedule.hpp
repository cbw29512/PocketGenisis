#pragma once
#include "military_admission.hpp"
#include "military_equipment_delivery.hpp"

namespace genesis::military::delivery_schedule {
// A committed physical move, not an intention, reservation or free issue.
// The inventory book persists the last carrier/source/destination separately.
inline constexpr unsigned version=1;
struct Receipt {
    std::uint64_t tick{},organization{},chair{},volunteer{},carrier{},asset{};
    unsigned source{},destination{};
    recruitment::Consent consent{};
};

// At most one real, paid cardinal equipment move per call. No automatic
// recruitment odds: the current owner must explicitly configure a non-certain
// D100 individual acceptance face count before either planning or committing.
inline bool advance(World& w,const discovery::State& knowledge,
        const construction::State& sites,const multi_field::State& farms,
        const housing::State& homes,const infrastructure::Responsibilities& shelters,
        equipment::Book& stock,const hides::Store& materials,
        const founder_policy::Sanctuary* sanctuary,recruitment::Policy policy,
        Receipt& result) noexcept {
    result={};
    if(!project_labor::active||!w.tick||!policy.configured||
       !policy.acceptance_faces||policy.acceptance_faces>=decision_probability::faces||
       w.descendant_count>w.descendants.size()||
       !hides::valid(materials,w.tick)||
       !material_tools::custodians_match_world(materials.tools,w)||
       !admission::valid_custody(w,stock)||
       stock.manufactured!=materials.equipment_made)return false;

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
        // The existing universal D100 consent and preference owner selects
        // one willing, actually eligible adult. Rechecking on later ticks
        // cannot reroll an unwilling resident within the same chair term.
        for(std::size_t n=0;n<w.descendant_count;++n){
            const auto& citizen=w.descendants[n];
            const auto candidate=labor::prepare_voluntary_enlistment(
                w,knowledge,sites,farms,homes,shelters,*chair,citizen,
                term.organization,sanctuary,policy);
            if(candidate.candidate.pixel&&candidate.consent.accepted&&
               recruitment::preferred(candidate.consent,best))best=candidate.consent;
        }
        const auto* target=live_citizen(w,best.pixel);
        if(!target||target->x>=width||target->y>=height)continue;
        const auto goal=unsigned(target->y)*width+target->x;
        for(unsigned n=0;n<stock.count;++n){
            const auto& item=stock.assets[n];
            if(item.kind!=equipment::Kind::basic||!item.producer||
               !item.production_community||item.organization!=term.organization||
               item.holder||item.tile>=w.tiles.size()||
               item.tile==goal||item.changed_tick>=w.tick)continue;
            const unsigned source=item.tile;
            const std::uint64_t asset=item.id;
            for(std::size_t k=0;k<w.descendant_count;++k){
                auto& worker=w.descendants[k];
                if(worker.id==target->id||worker.id==chair->id||
                   !worker.health||worker.id<3||worker.action!=Action::idle||
                   worker.x>=width||worker.y>=height||
                   unsigned(worker.y)*width+worker.x!=source||
                   project_labor::blocked(w,worker.id))continue;
                auto probe=worker;
                if(!move_toward(w,probe,int(target->x),int(target->y)))continue;
                const auto destination=unsigned(probe.y)*width+probe.x;
                if(destination==source||destination>=w.tiles.size())continue;
                if(!labor::deliver_equipment(w,knowledge,sites,farms,homes,
                        stock,*chair,worker,term.organization,asset,destination,
                        sanctuary))continue;
                result={w.tick,term.organization,chair->id,target->id,worker.id,
                        asset,source,destination,best};
                return true;
            }
        }
    }
    return false;
}
} // namespace genesis::military::delivery_schedule
