#pragma once
#include "settlement_view.hpp"
#include "construction.hpp"
#include <array>

namespace genesis::settlement_view {
// Read-only inventory for one validated footprint. Legacy site slots are
// counted once; presence is not residence and completion is not operation.
struct Inventory {
    Footprint footprint{};
    std::uint32_t present{},founders_present{};
    std::array<std::uint32_t,construction::kind_count> completed{},building{},abandoned{};
    std::uint64_t food{},water{},wood{},stone{};
};
inline bool inspect(const World& world,const construction::State& sites,
                    const std::uint16_t* ids,std::size_t count,Inventory& out) noexcept {
    Inventory next{};
    if(!summarize(ids,count,next.footprint)||world.descendant_count>world.descendants.size())return false;
    const auto member=[&](std::uint16_t tile) noexcept {
        return count&&std::binary_search(ids,ids+count,tile);
    };
    for(std::size_t i=0;i<count;++i){
        const auto& stock=world.tiles[ids[i]];
        next.food+=stock.food;next.water+=stock.water;
        next.wood+=stock.wood;next.stone+=stock.stone;
    }
    const auto person=[&](const Citizen& c,bool founder) noexcept {
        if(c.x>=width||c.y>=height)return false;
        if(c.health&&member(construction::location(c))){
            ++next.present;
            if(founder)++next.founders_present;
        }
        return true;
    };
    for(const auto& c:world.founders)if(!person(c,true))return false;
    for(std::size_t i=0;i<world.descendant_count;++i)
        if(!person(world.descendants[i],false))return false;
    for(unsigned i=0;i<sites.sites.size();++i){
        const auto& site=sites.sites[i];
        if(site.stage==construction::Stage::empty)continue;
        if(site.tile>=world.tiles.size())return false;
        const auto kind=construction::kind_at(i);
        if(kind>=construction::kind_count)return false;
        switch(site.stage){
            case construction::Stage::complete:if(member(site.tile))++next.completed[kind];break;
            case construction::Stage::building:if(member(site.tile))++next.building[kind];break;
            case construction::Stage::abandoned:if(member(site.tile))++next.abandoned[kind];break;
            default:return false;
        }
    }
    out=next;return true;
}
}
