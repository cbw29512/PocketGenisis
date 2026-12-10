#pragma once
#include "military_admission.hpp"

namespace genesis::military::service_reconciliation {
// Physical institution identity survives a vacant office or temporarily
// abandoned structure. Only removal/replacement of the actual store ID
// makes its existing service term orphaned. No invented successor polity.
inline bool retains_identity(const construction::State& sites,
        std::uint64_t organization) noexcept {
    if(!organization)return false;
    for(unsigned i=0;i<construction::store_count;++i){
        const auto& store=sites.sites[construction::store_slot(i)];
        if(store.started==organization&&store.stage!=construction::Stage::empty)
            return true;
    }
    return false;
}
// Release one orphaned admitted soldier per tick through the conserved
// service exit owner. Never infer desertion, death, or a replacement
// government. No roll is needed for a missing physical institution.
// Reserve the transition tick so procurement cannot also employ the
// newly released person before the next ordinary civilian work phase.
inline bool advance(World& w,const construction::State& sites,
        equipment::Book& stock,hides::Store& materials) noexcept {
    if(!project_labor::active||!stock.count||stock.count>stock.assets.size())return false;
    for(unsigned i=0;i<stock.count;++i){
        const auto& item=stock.assets[i];
        if(!item.holder||item.changed_tick>=w.tick||
           retains_identity(sites,item.organization))continue;
        const auto slot=live_slot(w,item.holder);
        if(slot<2||slot>=live_capacity||slot-2>=w.descendant_count||
           project_labor::active->reserved[slot]||project_labor::active->used[slot])continue;
        auto& soldier=w.descendants[slot-2];
        if(admission::end_service(w,soldier,stock,materials,service::Status::demobilized,
                [&]() noexcept {
                    return !retains_identity(sites,soldier.military_service.organization);
                })){
            project_labor::used(w,soldier.id);
            return true;
        }
    }
    return false;
}
}
