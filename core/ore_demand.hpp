#pragma once
#include "ore_logistics.hpp"
#include "labor_demand.hpp"

#ifdef PG_ADVANCED_GEOLOGY_LAB_PROBE
namespace genesis::ore_demand {
// Read-only projection for the existing one-mine/one-store experiment.
// A real downstream order must supply the stock target. No global demand
// or inventory is invented by this adapter. This is executable task demand,
// not a claim that a worker has been assigned, trained or paid.
struct Order {
    terrain_resources::Mineral kind{};
    std::uint16_t target_stock{};
};
struct Sample {
    bool valid{};
    unsigned mining{},hauling{};
    bool cargo_pending{},new_hauling_vacancy{};
};
inline Sample observe(const World& w,const terrain_resources::State& geology,
        const construction::State& buildings,const mining::Site& mine,
        const ore_logistics::State& logistics,Order order) noexcept {
    const auto& store=logistics.store;
    if(!mining::basic_ore(order.kind)||order.target_stock>ore_logistics::store_capacity||
       !ore_logistics::conserved(mine,logistics))return {};
    Sample out{true};
    if((mine.stage!=mining::Stage::operating&&mine.stage!=mining::Stage::exhausted)||
       store.stage!=construction::Stage::complete||mine.kind!=order.kind||
       store.kind!=order.kind)return out;
    if(mine.tile>=w.tiles.size()||store.tile>=w.tiles.size()||mine.tile==store.tile||
       construction::occupied(buildings,mine.tile)||construction::occupied(buildings,store.tile)||
       !construction::tools::valid(mine.tool))return {};
    const auto& deposit=geology.deposits[mine.tile];
    if(deposit.kind!=mine.kind||deposit.discovered!=1||
       deposit.remaining>terrain_resources::richness(deposit.kind)||
       (mine.stage==mining::Stage::exhausted&&deposit.remaining))return {};
    const unsigned on_hand=store.stock;
    const unsigned pending=unsigned(mine.stock)+logistics.cargo.units;
    // An existing consignment must finish even when new demand disappears.
    // Do not advertise a replacement vacancy for cargo held by a live worker.
    out.cargo_pending=logistics.cargo.units!=0;
    if(out.cargo_pending){
        // The task is outstanding, but cannot be offered to another worker.
        // A dead carrier needs local recovery, not remote recruitment.
        if(logistics.cargo.units<=ore_logistics::store_capacity-on_hand)
            out.hauling=1;
    }else if(mine.stock&&on_hand<order.target_stock){
        out.hauling=1;out.new_hauling_vacancy=true;
    }
    // Count all already extracted ore before requesting more. An order
    // cannot justify mining into a full bin or with no usable/craftable tool.
    if(mine.stage==mining::Stage::operating&&deposit.remaining&&
       on_hand+pending<order.target_stock&&mine.stock<mining::bin_capacity&&
       (mine.tool.remaining||(w.tiles[mine.tile].stone&&
         mine.tool.crafted<UINT64_MAX/construction::tools::durability)))
        out.mining=1;
    return out;
}
}
#endif
