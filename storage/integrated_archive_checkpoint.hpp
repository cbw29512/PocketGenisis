#pragma once
#include "integrated_checkpoint.hpp"
#include "integrated_archive_replay.hpp"
#include "world_identity.hpp"

namespace genesis::storage::integrated_archive {
// Separate format; legacy readers must refuse it. Disposable only until
// migration, disk publication and physical recovery have been qualified.
inline constexpr std::uint32_t magic=0x41494750; // PGIA
inline constexpr std::uint16_t version=1;
inline constexpr std::size_t limit=integrated_checkpoint::limit;
struct Decoded {
    std::unique_ptr<integrated::Simulation> simulation;
    std::uint64_t generation{},prefix{};
    std::string error;
};
// Index.visit must enumerate in increasing citizen ID order. Bind exact
// serialized historical records, not just seed or count. This checksum
// detects accidental substitutions; it is not cryptographic authentication.
template<class Index>
inline std::uint64_t fingerprint(const Index& history) {
    std::uint64_t hash=UINT64_C(14695981039346656037),prior=2,count=0;
    const bool ok=history.visit([&](const DeathRecord& d){
        if(d.citizen.id<=prior)return false;
        prior=d.citizen.id;++count;
        Writer row;citizen_fields(row,d.citizen);row.field(d.death_tick);row.field(d.cause);
        for(auto byte:row.bytes){hash^=byte;hash*=UINT64_C(1099511628211);}
        return true;
    });
    if(!ok||count!=history.count())throw std::runtime_error("history fingerprint incomplete");
    return hash;
}
template<class Index>
inline Bytes encode(const world_identity::Identity& id,const integrated::State& state,
                    const integrated::Observation& observation,const Index& history,
                    std::uint64_t generation) {
    const auto validate=[&](const World& w){return valid_history_view(w,history);};
    if(!world_identity::valid(id)||id.official||!generation||
       !integrated::valid_with_population(state,validate)||
       !integrated_checkpoint::valid_observation(observation))
        throw std::runtime_error("invalid disposable integrated archive checkpoint");
    Writer out;
    out.field(magic);out.field(version);out.field(integrated_checkpoint::version);
    out.field(integrated_checkpoint::rules);out.field(generation);
    for(auto byte:id.uuid)out.field(byte);
    out.field(id.created_unix_seconds);out.field(history.count());out.field(fingerprint(history));
    integrated_checkpoint::fields(out,state,observation);
    out.field(crc32(out.bytes,out.bytes.size()));
    if(out.bytes.size()>limit)throw std::runtime_error("integrated archive checkpoint too large");
    return std::move(out.bytes);
}
template<class Index>
inline Decoded decode(const Bytes& bytes,const world_identity::Identity& expected,const Index& history) {
    try{
        if(!world_identity::valid(expected)||expected.official||bytes.size()<62||bytes.size()>limit)
            throw std::runtime_error("invalid archive envelope size or identity");
        const auto end=bytes.size()-4;
        Reader tail{bytes,end,bytes.size()};std::uint32_t checksum{};tail.field(checksum);
        if(checksum!=crc32(bytes,end))throw std::runtime_error("archive CRC mismatch");
        Reader in{bytes,0,end};std::uint32_t m{};std::uint16_t v{},schema{},rules{};
        std::uint64_t generation{},prefix{},digest{};
        in.field(m);in.field(v);in.field(schema);in.field(rules);in.field(generation);
        if(m!=magic||v!=version||schema!=integrated_checkpoint::version||
           rules!=integrated_checkpoint::rules||!generation)
            throw std::runtime_error("unsupported archive format, rules or generation");
        world_identity::Identity id{};
        for(auto& byte:id.uuid)in.field(byte);
        in.field(id.created_unix_seconds);in.field(prefix);in.field(digest);
        if(!world_identity::equal(id,expected)||prefix!=history.count()||digest!=fingerprint(history))
            throw std::runtime_error("archive identity or history content mismatch");
        auto state=std::make_unique<integrated::State>();integrated::Observation observation{};
        integrated_checkpoint::fields(in,*state,observation);
        if(in.pos!=end||!integrated_checkpoint::valid_observation(observation))
            throw std::runtime_error("invalid archive payload");
        auto sim=std::make_unique<integrated::Simulation>();
        const auto validate=[&](const World& w){return valid_history_view(w,history);};
        if(!sim->restore_with_population(*state,observation,validate))
            throw std::runtime_error("archive semantic validation failed");
        return {std::move(sim),generation,prefix,{}};
    }catch(const std::exception& e){return {nullptr,0,0,e.what()};}
}
}
