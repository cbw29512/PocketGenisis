#pragma once
#include "world.hpp"
#include <array>

namespace genesis::military::equipment {
// Fictional finished assets only. No manufacture recipe, weapon stats,
// discovery unlock, or automatic supply. Delivery owner must consume a
// real, verified finished asset before the receiver publishes custody.
inline constexpr unsigned version=1,capacity=descendant_capacity;
inline constexpr std::uint16_t carried_tile=width*height;
static_assert(capacity<65536&&width*height<65536);
enum class Kind:std::uint8_t {basic=1,protective,industrial,mounted,specialist,mechanized};
struct Asset {
    std::uint64_t id{},organization{},holder{},received_tick{},changed_tick{};
    std::uint16_t tile{};
    Kind kind{};
    std::uint8_t condition{};
};
struct Book {
    std::uint64_t received{},retired{};
    std::uint16_t count{};
    std::array<Asset,capacity> assets{};
};
inline constexpr std::size_t wire_max=18+capacity*44;
inline bool valid(const World& w,const Book& b) noexcept {
    if(b.count>b.assets.size()||b.retired>b.received||b.received-b.retired!=b.count)return false;
    std::uint64_t previous=0;
    for(unsigned i=0;i<b.count;++i){
        const auto& a=b.assets[i];
        if(a.id<=previous||a.id>b.received||!a.organization||
           !a.received_tick||a.received_tick>a.changed_tick||a.changed_tick>w.tick||
           unsigned(a.kind)<unsigned(Kind::basic)||unsigned(a.kind)>unsigned(Kind::mechanized)||
           !a.condition||a.condition>100)return false;
        if(a.holder){
            const auto* c=live_citizen(w,a.holder);
            if(a.holder<3||!c||!c->health||a.tile!=carried_tile)return false;
            // One basic service load per person in this initial bounded
            // inventory. Other equipment classes are not auto combined.
            for(unsigned j=0;j<i;++j)if(b.assets[j].holder==a.holder)return false;
        }else if(a.tile>=w.tiles.size())return false;
        previous=a.id;
    }
    return true;
}
inline Asset* find(Book& b,std::uint64_t id) noexcept {
    if(b.count>b.assets.size())return nullptr;
    unsigned lo=0,hi=b.count;
    while(lo<hi){const auto mid=lo+(hi-lo)/2;if(b.assets[mid].id<id)lo=mid+1;else hi=mid;}
    return lo<b.count&&b.assets[lo].id==id?&b.assets[lo]:nullptr;
}
template<class Consume>
inline bool receive(Book& b,const World& w,std::uint64_t delivery,
        std::uint64_t organization,unsigned tile,Kind kind,unsigned condition,
        const Consume& consume_finished_asset) noexcept {
    static_assert(noexcept(consume_finished_asset()),"delivery commit must be noexcept");
    if(!valid(w,b)||b.count==capacity||b.received==UINT64_MAX||delivery!=b.received+1||
       !organization||!w.tick||tile>=w.tiles.size()||!condition||condition>100||
       unsigned(kind)<unsigned(Kind::basic)||unsigned(kind)>unsigned(Kind::mechanized))return false;
    if(!consume_finished_asset())return false;
    b.assets[b.count++]={delivery,organization,0,w.tick,w.tick,
        static_cast<std::uint16_t>(tile),kind,static_cast<std::uint8_t>(condition)};
    ++b.received;return true;
}
// Physical issue from real local stock. Authority and exclusive action
// belong to the caller; this owner cannot create an item or duplicate it.
inline bool issue(Book& b,const World& w,std::uint64_t asset,
                  std::uint64_t organization,const Citizen& c) noexcept {
    if(!valid(w,b)||c.id<3||live_citizen(w,c.id)!=&c||!c.health||
       c.x>=width||c.y>=height||c.birth_tick>w.tick||
       biological_age_years(c,w.tick)<18)return false;
    auto* a=find(b,asset);
    if(!a||a->organization!=organization||a->holder||
       a->tile!=unsigned(c.y)*width+c.x||a->changed_tick>=w.tick)return false;
    for(unsigned i=0;i<b.count;++i)if(b.assets[i].holder==c.id)return false;
    a->holder=c.id;a->tile=carried_tile;a->changed_tick=w.tick;return true;
}
inline bool return_item(Book& b,const World& w,std::uint64_t asset,const Citizen& c) noexcept {
    if(!valid(w,b)||live_citizen(w,c.id)!=&c||!c.health||c.x>=width||c.y>=height)return false;
    auto* a=find(b,asset);
    if(!a||a->holder!=c.id||a->changed_tick>=w.tick)return false;
    a->holder=0;a->tile=static_cast<std::uint16_t>(unsigned(c.y)*width+c.x);
    a->changed_tick=w.tick;return true;
}
// Actual duty/maintenance owner chooses a positive cost; no invented
// automatic durability or combat coefficient. Exhausted assets retire.
inline bool wear(Book& b,const World& w,std::uint64_t asset,const Citizen& c,unsigned cost) noexcept {
    if(!valid(w,b)||live_citizen(w,c.id)!=&c||!c.health||!cost)return false;
    auto* a=find(b,asset);
    if(!a||a->holder!=c.id||a->changed_tick>=w.tick||cost>a->condition)return false;
    if(cost<a->condition){a->condition-=static_cast<std::uint8_t>(cost);a->changed_tick=w.tick;return true;}
    const auto index=static_cast<unsigned>(a-b.assets.data());
    for(unsigned i=index+1;i<b.count;++i)b.assets[i-1]=b.assets[i];
    b.assets[--b.count]={};++b.retired;return true;
}
// Common late mortality has already archived the exact dead identity.
// Stage all missing holders before changing custody; missing death evidence
// fails closed. No salvage or extra stock is invented.
inline bool reconcile_deaths(Book& b,const World& w) noexcept {
    if(b.count>b.assets.size())return false;
    std::array<std::uint16_t,capacity> drops{};
    drops.fill(carried_tile);
    for(unsigned i=0;i<b.count;++i){
        const auto& a=b.assets[i];
        if(!a.holder||live_citizen(w,a.holder))continue;
        bool found=false;
        for(unsigned j=0;j<w.archive_count;++j){
            const auto& d=w.archive[j];
            if(d.citizen.id!=a.holder)continue;
            if(d.death_tick!=w.tick||d.citizen.x>=width||d.citizen.y>=height)return false;
            drops[i]=static_cast<std::uint16_t>(unsigned(d.citizen.y)*width+d.citizen.x);
            found=true;break;
        }
        if(!found)return false;
    }
    for(unsigned i=0;i<b.count;++i)if(drops[i]!=carried_tile){
        auto& a=b.assets[i];a.holder=0;a.tile=drops[i];a.changed_tick=w.tick;
    }
    return valid(w,b);
}
}
