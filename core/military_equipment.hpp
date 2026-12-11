#pragma once
#include "world.hpp"
#include "live_population_lookup.hpp"
#include <array>
#include <bitset>

namespace genesis::military::equipment {
// Fictional finished assets only. No manufacture recipe, weapon stats,
// discovery unlock, or automatic supply. Delivery owner must consume a
// real, verified finished asset before the receiver publishes custody.
inline constexpr unsigned version=4,capacity=descendant_capacity;
inline constexpr std::uint16_t carried_tile=width*height;
static_assert(capacity<65536&&width*height<65536);
enum class Kind:std::uint8_t {basic=1,protective,industrial,mounted,specialist,mechanized};
struct Asset {
    std::uint64_t id{},organization{},holder{},received_tick{},changed_tick{};
    std::uint16_t tile{};
    Kind kind{};
    std::uint8_t condition{};
    // The most recent actual transport, not fabricated production evidence.
    std::uint64_t transport_tick{},carrier{};
    std::uint16_t transport_from{},transport_to{};
    std::uint64_t producer{},production_community{};
};
struct Book {
    std::uint64_t received{},retired{},transported{},manufactured{};
    std::uint16_t count{};
    std::array<Asset,capacity> assets{};
};
inline constexpr std::size_t wire_max=34+capacity*80;
inline bool valid(const World& w,const Book& b) noexcept {
    if(b.count>b.assets.size()||b.retired>b.received||b.manufactured>b.received||b.received-b.retired!=b.count)return false;
    std::uint64_t previous=0,manufactured_live=0;
    std::bitset<live_capacity> occupied;
    for(unsigned i=0;i<b.count;++i){
        const auto& a=b.assets[i];
        if(a.id<=previous||a.id>b.received||!a.organization||
           !a.received_tick||a.received_tick>a.changed_tick||a.changed_tick>w.tick||
           unsigned(a.kind)<unsigned(Kind::basic)||unsigned(a.kind)>unsigned(Kind::mechanized)||
           !a.condition||a.condition>100)return false;
        if(a.holder){
            const auto slot=live_slot(w,a.holder);
            if(a.holder<3||slot<2||slot>=live_capacity||!w.descendants[slot-2].health||
               a.tile!=carried_tile||occupied.test(slot))return false;
            occupied.set(slot);
        }else if(a.tile>=w.tiles.size())return false;
        if(a.transport_tick){
            if(!b.transported||a.transport_tick<=a.received_tick||a.transport_tick>a.changed_tick||
               a.carrier<3||a.carrier>=w.next_citizen_id||a.transport_from>=w.tiles.size()||
               a.transport_to>=w.tiles.size())return false;
            const auto dx=int(a.transport_from%width)-int(a.transport_to%width);
            const auto dy=int(a.transport_from/width)-int(a.transport_to/width);
            if((dx<0?-dx:dx)+(dy<0?-dy:dy)!=1)return false;
        }else if(a.carrier||a.transport_from||a.transport_to)return false;
        if(a.producer){
            if((a.kind!=Kind::protective&&a.kind!=Kind::basic)||a.producer<3||a.producer>=w.next_citizen_id||
               !a.production_community||++manufactured_live>b.manufactured)return false;
        }else if(a.production_community)return false;
        previous=a.id;
    }
    return b.manufactured-manufactured_live<=b.retired;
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
        static_cast<std::uint16_t>(tile),kind,static_cast<std::uint8_t>(condition),0,0,0,0,0,0};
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
// Called after the paid movement owner verifies a single legal step.
// No asset creation, wear, rank or ration changes. All failure paths
// leave the existing stock unchanged.
inline bool transport(Book& b,const World& w,std::uint64_t id,std::uint64_t organization,
        const Citizen& worker,unsigned destination) noexcept {
    if(!valid(w,b)||b.transported==UINT64_MAX||worker.id<3||
       live_citizen(w,worker.id)!=&worker||!worker.health||worker.x>=width||
       worker.y>=height||destination>=w.tiles.size())return false;
    const auto source=unsigned(worker.y)*width+worker.x;
    const auto dx=int(source%width)-int(destination%width);
    const auto dy=int(source/width)-int(destination/width);
    if((dx<0?-dx:dx)+(dy<0?-dy:dy)!=1)return false;
    auto* a=find(b,id);
    if(!a||a->organization!=organization||a->holder||a->tile!=source||
       a->changed_tick>=w.tick)return false;
    a->tile=static_cast<std::uint16_t>(destination);a->changed_tick=w.tick;
    a->transport_tick=w.tick;a->carrier=worker.id;
    a->transport_from=static_cast<std::uint16_t>(source);
    a->transport_to=static_cast<std::uint16_t>(destination);
    ++b.transported;return true;
}
inline bool return_item(Book& b,const World& w,std::uint64_t asset,const Citizen& c,
        unsigned paid_condition=0) noexcept {
    if(!valid(w,b)||live_citizen(w,c.id)!=&c||!c.health||c.x>=width||c.y>=height)return false;
    auto* a=find(b,asset);
    if(!a||a->holder!=c.id)return false;
    // A verified exit after actual duty wear may return that same load.
    // Ordinary returns still require an earlier physical change.
    if(paid_condition){
        if(a->changed_tick!=w.tick||a->condition!=paid_condition||
           c.military_service.last_action!=w.tick||
           c.military_service.status!=service::Status::active||
           service::current_issue_tick(c.military_service)>=w.tick)return false;
    }else if(a->changed_tick>=w.tick)return false;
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
