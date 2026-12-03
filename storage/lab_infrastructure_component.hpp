#pragma once
#include "lab_infrastructure_fields.hpp"
#include <memory>
#include <utility>
#include <limits>

namespace genesis::storage::lab_infrastructure {
inline constexpr std::uint32_t magic=0x46494750; // PGIF
inline constexpr std::uint16_t version=1,rules=1;
static_assert(sizeof(unsigned)==4,"fixed width lab stock fields");
inline constexpr std::size_t size=30+4+
    construction::site_count*(54+60+8+40+24*housing::beds_per_hut)+
    2*17+10+9+32+4+8*batches::slots+32+24+8+16+16;
template<class S> inline bool local_valid(const S& s,const World& w,
                                          const discovery::State& knowledge) noexcept {
    if(!storage::valid(s.reserve)||!cooking::valid(s.cooked)||!settlement::valid(s.home))return false;
    // A wrapping addition must not make an impossible stored-food balance valid.
    const auto& f=s.reserve;
    if(f.withdrawn>f.deposited||f.spoiled>f.deposited-f.withdrawn||
       f.deposited-f.withdrawn-f.spoiled!=f.balance+storage::pending(f)||
       f.dried>f.drying_fuel||f.drying_failed>f.drying_fuel-f.dried||
       f.drying_fuel-f.dried-f.drying_failed!=storage::pending(f))return false;
    for(const auto& t:s.sites.implements)if(!construction::tools::valid(t))return false;
    unsigned active=0;
    for(unsigned i=0;i<s.sites.sites.size();++i){
        const auto& site=s.sites.sites[i];
        const auto work=construction::blueprints[construction::kind_at(i)].work;
        if(unsigned(site.stage)>unsigned(construction::Stage::abandoned)||
           site.tile>=w.tiles.size()||site.owner>=2||site.work>work||
           site.started>w.tick||site.finished>w.tick||site.last_work>w.tick||
           !construction::tools::valid(site.implement))return false;
        if(site.stage==construction::Stage::building){++active;if(site.work>=work)return false;}
        if(site.builder&&(!founder_policy::is_mortal(site.builder)||
           site.stage!=construction::Stage::building||!live_citizen(w,site.builder)))return false;
    }
    if(active>1)return false;
    if(s.sites.pending_builder&&(!live_citizen(w,s.sites.pending_builder)||
       s.sites.pending_slot>=construction::site_count))return false;
    return infrastructure::valid_shelters(s.shelter_conditions,s.sites,w.tick)&&
        infrastructure::valid_upkeep(w,s.upkeep,s.shelter_conditions)&&
        infrastructure::valid_responsibilities(w,knowledge,s.sites,s.shelter_conditions,s.upkeep.roles)&&
        housing::valid(w,s.sites,s.shelter_conditions,s.residences);
}
inline Bytes encode(const integrated::State& s){
    if(!integrated::valid(s)||!local_valid(s,s.world,s.knowledge))
        throw std::runtime_error("invalid infrastructure component");
    Writer out;out.bytes.reserve(size);
    out.field(magic);out.field(version);out.field(rules);
    out.field(static_cast<std::uint16_t>(construction::site_count));
    out.field(static_cast<std::uint16_t>(housing::beds_per_hut));
    out.field(static_cast<std::uint16_t>(batches::slots));
    out.field(s.world.seed);out.field(s.world.tick);
    fields(out,s);out.field(crc32(out.bytes,out.bytes.size()));
    if(out.bytes.size()!=size)throw std::runtime_error("infrastructure schema size mismatch");
    return std::move(out.bytes);
}
inline std::unique_ptr<Snapshot> decode(const Bytes& bytes,const World& w,
                                         const discovery::State& knowledge){
    if(bytes.size()!=size)throw std::runtime_error("invalid infrastructure size");
    const auto end=bytes.size()-4;
    Reader tail{bytes,end,bytes.size()};std::uint32_t crc{};tail.field(crc);
    if(crc!=crc32(bytes,end))throw std::runtime_error("infrastructure CRC mismatch");
    Reader in{bytes,0,end};std::uint32_t m{};
    std::uint16_t v{},law{},sites{},beds{},lots{};std::uint64_t seed{},tick{};
    in.field(m);in.field(v);in.field(law);in.field(sites);in.field(beds);in.field(lots);
    in.field(seed);in.field(tick);
    if(m!=magic||v!=version||law!=rules||sites!=construction::site_count||
       beds!=housing::beds_per_hut||lots!=batches::slots||seed!=w.seed||tick!=w.tick)
        throw std::runtime_error("infrastructure context or profile mismatch");
    auto x=std::make_unique<Snapshot>();fields(in,*x);
    if(in.pos!=end||!local_valid(*x,w,knowledge))
        throw std::runtime_error("invalid infrastructure payload");
    return x;
}
inline void install(integrated::State& s,const Snapshot& x){
    s.sites=x.sites;s.reserve=x.reserve;s.cooked=x.cooked;s.sheltered=x.sheltered;
    s.shelter_conditions=x.shelter_conditions;s.upkeep=x.upkeep;
    s.home=x.home;s.residences=x.residences;
}
}
