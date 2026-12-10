#pragma once
#ifndef PG_LAB_MVP_WIRING_EXPERIMENT
#error "Custody identity validation requires the unified laboratory profile"
#endif
#include "material_tools.hpp"
#include <bitset>

namespace genesis::material_tools {
// The local material ledger already verifies quantities and active counts.
// At a full World/checkpoint boundary, also verify physical ownership: no
// phantom citizen, duplicate custodian, or tool assigned across tile borders.
// Staged volunteers may still hold an item until the next service decision;
// this validator does not invent military admission or a new item class.
inline bool custodians_match_world(const Book& book,const World& world) noexcept {
    if(!book.active_custodies)return true; // validated Book has no owners
    if(world.descendant_count>world.descendants.size())return false;
    std::bitset<live_capacity> claimed{};
    unsigned count=0;
    for(unsigned tile=0;tile<slots;++tile){
        const auto id=book.custodian[tile];
        if(!id)continue;
        const auto slot=live_slot(world,id);
        if(slot<2||slot>=live_capacity||claimed.test(slot))return false;
        const auto* citizen=live_citizen(world,id);
        // A staged volunteer never became a soldier. Such a reservation
        // is ephemeral and must not enter a durable world checkpoint.
        if(!citizen||!citizen->health||
           citizen->military_service.status!=military::service::Status::active||
           citizen->x>=width||citizen->y>=height||
           unsigned(citizen->y)*width+citizen->x!=tile)
            return false;
        claimed.set(slot);
        ++count;
    }
    return count==book.active_custodies;
}
} // namespace genesis::material_tools
