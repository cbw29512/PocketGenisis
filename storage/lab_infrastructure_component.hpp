#pragma once
#include "lab_infrastructure_fields.hpp"
#include <memory>
#include <utility>
#include <limits>

namespace genesis::storage::lab_infrastructure {
inline constexpr std::uint32_t magic=0x46494750; // PGIF
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
inline constexpr std::uint16_t version=8,rules=9;
#else
inline constexpr std::uint16_t version=1,rules=1;
#endif
static_assert(sizeof(unsigned)==4,"fixed width lab stock fields");
inline constexpr std::size_t size=30+4+
    construction::site_count*(54+60+8+40+24*housing::beds_per_hut)+
    2*17+10+construction::store_count*(9+32+4+8*batches::slots+32
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    +48
#endif
    )+24+8+16+16
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    +10
#endif
    ;
template<class S> inline bool local_valid(const S& s,const World& w,
                                          const discovery::State& knowledge) noexcept {
    if(!storage::valid_sites(s.reserve,s.sites)||!cooking::valid(s.cooked)||!settlement::valid(s.home))return false;
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    if(!storage::valid_seasonal(w,s.reserve,s.sites))return false;
#endif
    for(unsigned i=0;i<construction::store_count;++i){
    const auto& f=storage::local_state(s.reserve,i);
    if(f.withdrawn>f.deposited||f.spoiled>f.deposited-f.withdrawn||
       f.deposited-f.withdrawn-f.spoiled!=f.balance+storage::pending(f)||
       f.dried>f.drying_fuel||f.drying_failed>f.drying_fuel-f.dried||
       f.drying_fuel-f.dried-f.drying_failed!=storage::pending(f))return false;
    }
    for(const auto& tool:s.sites.implements)if(!construction::tools::valid(tool))return false;
    [[maybe_unused]] unsigned active=0;
    for(unsigned i=0;i<s.sites.sites.size();++i) {
        const auto& site=s.sites.sites[i];
        const auto work=construction::blueprints[construction::kind_at(i)].work;
        if(unsigned(site.stage)>unsigned(construction::Stage::abandoned)||
           site.tile>=w.tiles.size()||site.owner>=2||site.work>work||
           site.started>w.tick||site.finished>w.tick||site.last_work>w.tick||
           !construction::tools::valid(site.implement))return false;
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
        // Site-owned tool counters cover exactly this physical project's
        // work. No invented labor reduction may survive a checkpoint.
        if(!construction::tools::labor(site.work,site.implement.crafted,
                                      site.implement.assisted).valid)return false;
#endif
        if(site.stage==construction::Stage::building){++active;if(site.work>=work)return false;}
        if(site.builder&&(!founder_policy::is_mortal(site.builder)||
           site.stage!=construction::Stage::building||!live_citizen(w,site.builder)))return false;
    }
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    if(!construction::distinct_projects(s.sites)||s.sites.pending_builder||s.sites.pending_slot!=0xFFFF)return false;
#else
    if(active>1)return false;
#endif
    if(s.sites.pending_builder&&(!live_citizen(w,s.sites.pending_builder)||
       s.sites.pending_slot>=construction::site_count))return false;
    return infrastructure::valid_shelters(s.shelter_conditions,s.sites,w.tick)&&
        infrastructure::valid_upkeep(w,s.upkeep,s.shelter_conditions)&&
        infrastructure::valid_responsibilities(w,knowledge,s.sites,s.shelter_conditions,s.upkeep.roles)&&
        housing::valid(w,s.sites,s.shelter_conditions,s.residences);
}
inline Bytes encode_fields(const integrated::State& state) {
    Writer out;out.bytes.reserve(size);
    out.field(magic);out.field(version);out.field(rules);
    out.field(static_cast<std::uint16_t>(construction::site_count));
    out.field(static_cast<std::uint16_t>(housing::beds_per_hut));
    out.field(static_cast<std::uint16_t>(batches::slots));
    out.field(state.world.seed);out.field(state.world.tick);
    fields(out,state);out.field(crc32(out.bytes,out.bytes.size()));
    if(out.bytes.size()!=size)throw std::runtime_error("infrastructure schema size mismatch");
    return std::move(out.bytes);
}
inline Bytes encode(const integrated::State& state) {
    if(!integrated::valid(state)||!local_valid(state,state.world,state.knowledge))
        throw std::runtime_error("invalid infrastructure component");
    return encode_fields(state);
}
inline Bytes encode_external(const integrated::State& state) {
    if(!local_valid(state,state.world,state.knowledge))
        throw std::runtime_error("invalid external-history infrastructure component");
    return encode_fields(state);
}
inline std::unique_ptr<Snapshot> decode(const Bytes& bytes,const World& world,
                                         const discovery::State& knowledge) {
    if(bytes.size()!=size)throw std::runtime_error("invalid infrastructure size");
    const auto end=bytes.size()-4;
    Reader tail{bytes,end,bytes.size()};std::uint32_t crc{};tail.field(crc);
    if(crc!=crc32(bytes,end))throw std::runtime_error("infrastructure CRC mismatch");
    Reader in{bytes,0,end};std::uint32_t m{};
    std::uint16_t v{},law{},sites{},beds{},lots{};std::uint64_t seed{},tick{};
    in.field(m);in.field(v);in.field(law);in.field(sites);in.field(beds);in.field(lots);
    in.field(seed);in.field(tick);
    if(m!=magic||v!=version||law!=rules||sites!=construction::site_count||
       beds!=housing::beds_per_hut||lots!=batches::slots||seed!=world.seed||tick!=world.tick)
        throw std::runtime_error("infrastructure context or profile mismatch");
    auto candidate=std::make_unique<Snapshot>();fields(in,*candidate);
    if(in.pos!=end||!local_valid(*candidate,world,knowledge))
        throw std::runtime_error("invalid infrastructure payload");
    return candidate;
}
inline void install(integrated::State& state,const Snapshot& snapshot) {
    state.sites=snapshot.sites;state.reserve=snapshot.reserve;state.cooked=snapshot.cooked;
    state.sheltered=snapshot.sheltered;state.shelter_conditions=snapshot.shelter_conditions;
    state.upkeep=snapshot.upkeep;state.home=snapshot.home;state.residences=snapshot.residences;
}
}
