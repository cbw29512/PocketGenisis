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
        Writer row;citizen_fields<true>(row,d.citizen);row.field(d.death_tick);row.field(d.cause);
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
// Parse bounded, checksummed payload before opening the history index.
// This is NOT admission: no Simulation is returned until history is verified.
struct Parsed {
    std::unique_ptr<integrated::State> state;
    integrated::Observation observation{};
    std::uint64_t generation{},prefix{},digest{};
};
inline bool intact(const Bytes& bytes) {
    if(bytes.size()<62||bytes.size()>limit)return false;
    const auto end=bytes.size()-4;
    Reader tail{bytes,end,bytes.size()};std::uint32_t checksum{};tail.field(checksum);
    return checksum==crc32(bytes,end);
}
inline Parsed parse(const Bytes& bytes,const world_identity::Identity& expected) {
    if(!world_identity::valid(expected)||expected.official||!intact(bytes))
        throw std::runtime_error("invalid archive envelope or identity");
    const auto end=bytes.size()-4;
    Reader in{bytes,0,end};std::uint32_t m{};std::uint16_t v{},schema{},rules{};
    Parsed result;
    in.field(m);in.field(v);in.field(schema);in.field(rules);in.field(result.generation);
    if(m!=magic||v!=version||schema!=integrated_checkpoint::version||
       rules!=integrated_checkpoint::rules||!result.generation)
        throw std::runtime_error("unsupported archive format, rules or generation");
    world_identity::Identity id{};
    for(auto& byte:id.uuid)in.field(byte);
    in.field(id.created_unix_seconds);in.field(result.prefix);in.field(result.digest);
    if(!world_identity::equal(id,expected))
        throw std::runtime_error("archive identity mismatch");
    result.state=std::make_unique<integrated::State>();
    integrated_checkpoint::fields(in,*result.state,result.observation);
    const auto& w=result.state->world;
    if(in.pos!=end||!integrated_checkpoint::valid_observation(result.observation)||
       w.next_citizen_id<3||result.prefix>w.next_citizen_id-3||
       w.next_citizen_id-3-result.prefix!=w.descendant_count+w.archive_count)
        throw std::runtime_error("invalid archive payload or identity count");
    return result;
}
template<class Index>
inline Decoded admit(Parsed parsed,const Index& history) {
    if(parsed.prefix!=history.count()||parsed.digest!=fingerprint(history))
        throw std::runtime_error("archive history content mismatch");
    auto sim=std::make_unique<integrated::Simulation>();
    const auto validate=[&](const World& w){return valid_history_view(w,history);};
    if(!sim->restore_with_population(*parsed.state,parsed.observation,validate))
        throw std::runtime_error("archive semantic validation failed");
    return {std::move(sim),parsed.generation,parsed.prefix,{}};
}
template<class Index>
inline Decoded decode(const Bytes& bytes,const world_identity::Identity& expected,const Index& history) {
    try{return admit(parse(bytes,expected),history);}
    catch(const std::exception& e){return {nullptr,0,0,e.what()};}
}
}
