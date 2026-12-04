#pragma once
#include "lab_full_checkpoint.hpp"
#include "lab_full_history_index.hpp"
#include "replay_lineage.hpp"

namespace genesis::storage::lab_full_archive_checkpoint {
inline constexpr std::uint16_t version=3;
using Context=lab_full_checkpoint::Context;
using Causes=std::array<std::uint64_t,6>;
struct History {
    std::uint64_t count{},fingerprint{},next_id{};
    std::uint32_t descendants{},archive{};
    Causes causes{};
};
struct Snapshot {
    Context context{};
    History history{};
    std::unique_ptr<integrated::State> state;
};
struct Header {
    Context context{};
    History history{};
    std::array<std::uint32_t,lab_full_checkpoint::component_count> lengths{};
    std::size_t payload_offset{};
};
inline std::uint64_t profile_identity() noexcept {
    auto h=lab_full_checkpoint::profile_identity();
    h=lab_full_checkpoint::mix(h,lab_full_history::magic);
    h=lab_full_checkpoint::mix(h,lab_full_history::version);
    h=lab_full_checkpoint::mix(h,lab_full_history::segment_capacity);
    h=lab_full_checkpoint::mix(h,lab_full_history::record_bytes);
    return h;
}
inline bool valid_history(const History& h) noexcept {
    if(h.next_id<3||h.count>h.next_id-3||h.count%lab_full_history::segment_capacity||
       h.next_id-3-h.count!=std::uint64_t(h.descendants)+h.archive||
       h.descendants>descendant_capacity||h.archive>history_capacity||
       std::uint64_t(h.descendants)+h.archive>history_capacity)return false;
    std::uint64_t total=0;
    for(const auto cause:h.causes) {
        if(cause>std::numeric_limits<std::uint64_t>::max()-total)return false;
        total+=cause;
    }
    return total==h.count;
}
template<class Index> inline bool matches(const Snapshot& snapshot,const Index& index) noexcept {
    const auto& h=snapshot.history;
    return snapshot.state&&valid_history(h)&&index.seed()==snapshot.context.seed&&
        index.count()==h.count&&index.next_id()==h.next_id&&
        index.profile_identity()==profile_identity()&&
        index.fingerprint()==h.fingerprint&&index.causes()==h.causes&&
        index.matches_prefix(h.count,h.fingerprint,h.causes);
}
template<class Index> inline bool valid(const Snapshot& snapshot,const Index& index) {
    if(!matches(snapshot,index))return false;
    const auto& state=*snapshot.state;
    const auto& h=snapshot.history;
    return snapshot.context.seed==state.world.seed&&snapshot.context.tick==state.world.tick&&
        snapshot.context.cadence==state.cadence&&h.next_id==state.world.next_citizen_id&&
        h.descendants==state.world.descendant_count&&h.archive==state.world.archive_count&&
        integrated::valid_with_population(state,[&](const World& world){
            return valid_resident_history(world,index);
        });
}
inline Header inspect(const Bytes& bytes) {
    if(bytes.size()<161||bytes.size()>lab_full_checkpoint::limit)
        throw std::runtime_error("invalid full archive checkpoint size");
    const auto end=bytes.size()-4;
    Reader tail{bytes,end,bytes.size()};std::uint32_t checksum{};tail.field(checksum);
    if(checksum!=crc32(bytes,end))throw std::runtime_error("full archive checkpoint CRC mismatch");
    Reader in{bytes,0,end};
    std::uint32_t m{};std::uint16_t v{},law{},x{},y{},active{},resident{};
    std::uint8_t count{};std::uint64_t identity{};
    Header header{};
    in.field(m);in.field(v);in.field(law);in.field(x);in.field(y);
    in.field(active);in.field(resident);in.field(count);
    in.field(header.context.seed);in.field(header.context.tick);in.field(header.context.cadence);
    in.field(identity);
    auto& h=header.history;
    in.field(h.count);in.field(h.fingerprint);in.field(h.next_id);
    in.field(h.descendants);in.field(h.archive);
    for(auto& cause:h.causes)in.field(cause);
    if(m!=lab_full_checkpoint::magic||v!=version||law!=lab_full_checkpoint::rules||
       x!=width||y!=height||active!=descendant_capacity||resident!=history_capacity||
       count!=lab_full_checkpoint::component_count||identity!=profile_identity()||
       !header.context.cadence||!valid_history(h))
        throw std::runtime_error("unsupported full archive checkpoint profile");
    std::size_t total=0;
    for(auto& length:header.lengths) {
        in.field(length);
        if(length>lab_full_checkpoint::limit-total)
            throw std::runtime_error("full archive component length overflow");
        total+=length;
    }
    if(total!=end-in.pos)throw std::runtime_error("full archive component lengths mismatch");
    header.payload_offset=in.pos;
    return header;
}
inline History history_of(const integrated::State& state,const lab_full_history::DiskIndex& index) {
    return {index.count(),index.fingerprint(),state.world.next_citizen_id,
        static_cast<std::uint32_t>(state.world.descendant_count),
        static_cast<std::uint32_t>(state.world.archive_count),index.causes()};
}
inline Bytes encode(const integrated::State& state,lab_full_history::DiskIndex& index) {
    index.extend(state.world.next_citizen_id);
    const auto history=history_of(state,index);
    const auto validate=[&](const World& world){return valid_resident_history(world,index);};
    if(index.seed()!=state.world.seed||index.profile_identity()!=profile_identity()||
       !valid_history(history)||!integrated::valid_with_population(state,validate))
        throw std::runtime_error("invalid full-engine external-history state");
    const auto seed=state.world.seed,tick=state.world.tick,cadence=state.cadence;
    const std::array<Bytes,lab_full_checkpoint::component_count> parts={
        lab_biology::encode_external(state.world,index),lab_economy::encode(state),
        lab_ecology::encode(state,{seed,tick,livestock::captures(state.animals),state.animals.meat_produced}),
        lab_infrastructure::encode_external(state),lab_research_state::encode(state),
        annual_event_component::encode(state.falls,seed,tick),
        lab_garden::encode(state.world,state.garden)};
    Writer out;out.bytes.reserve(512*1024);
    out.field(lab_full_checkpoint::magic);out.field(version);out.field(lab_full_checkpoint::rules);
    out.field(static_cast<std::uint16_t>(width));out.field(static_cast<std::uint16_t>(height));
    out.field(static_cast<std::uint16_t>(descendant_capacity));
    out.field(static_cast<std::uint16_t>(history_capacity));
    out.field(lab_full_checkpoint::component_count);
    out.field(seed);out.field(tick);out.field(cadence);out.field(profile_identity());
    out.field(history.count);out.field(history.fingerprint);out.field(history.next_id);
    out.field(history.descendants);out.field(history.archive);
    for(const auto cause:history.causes)out.field(cause);
    for(const auto& part:parts)lab_full_checkpoint::append(out,part);
    for(const auto& part:parts)out.bytes.insert(out.bytes.end(),part.begin(),part.end());
    out.field(crc32(out.bytes,out.bytes.size()));
    if(out.bytes.size()>lab_full_checkpoint::limit)
        throw std::runtime_error("full archive checkpoint exceeds size limit");
    return std::move(out.bytes);
}
template<class Index> inline std::unique_ptr<Snapshot> decode(const Bytes& bytes,const Index& index) {
    const auto header=inspect(bytes);
    const auto& h=header.history;
    if(index.seed()!=header.context.seed||index.count()!=h.count||index.next_id()!=h.next_id||
       index.profile_identity()!=profile_identity()||index.fingerprint()!=h.fingerprint||
       index.causes()!=h.causes||!index.matches_prefix(h.count,h.fingerprint,h.causes))
        throw std::runtime_error("full archive checkpoint history binding mismatch");
    Reader in{bytes,header.payload_offset,bytes.size()-4};
    std::array<Bytes,lab_full_checkpoint::component_count> parts;
    for(std::size_t i=0;i<parts.size();++i)
        parts[i]=lab_full_checkpoint::take(in,header.lengths[i]);
    if(in.pos!=in.limit)throw std::runtime_error("trailing full archive checkpoint data");
    auto world=lab_biology::decode_external(parts[0],header.context.seed,header.context.tick,index);
    if(world->next_citizen_id!=h.next_id||world->descendant_count!=h.descendants||
       world->archive_count!=h.archive)
        throw std::runtime_error("full archive resident counts mismatch");
    auto economy=lab_economy::decode(parts[1],*world);
    if(economy->cadence!=header.context.cadence)
        throw std::runtime_error("full archive cadence mismatch");
    auto research=lab_research_state::decode(parts[4],*world,header.context.cadence);
    auto garden=lab_garden::decode(parts[6],*world);
    const lab_ecology::Context ecology_context{header.context.seed,header.context.tick,
        livestock::captures(economy->animals),economy->animals.meat_produced};
    auto ecology=lab_ecology::decode(parts[2],ecology_context);
    auto infrastructure=lab_infrastructure::decode(parts[3],*world,research->knowledge);
    auto state=std::make_unique<integrated::State>();state->world=*world;
    lab_economy::install(*state,*economy);lab_research_state::install(*state,*research);
    lab_ecology::install(*state,*ecology);lab_infrastructure::install(*state,*infrastructure);
    lab_garden::install(*state,*garden);
    annual_event_component::decode(parts[5],header.context.seed,header.context.tick,state->falls);
    if(!valid_history_view(state->world,index))
        throw std::runtime_error("full archive genealogy validation failed");
    auto snapshot=std::make_unique<Snapshot>();
    snapshot->context=header.context;snapshot->history=h;snapshot->state=std::move(state);
    if(!valid(*snapshot,index))throw std::runtime_error("full archive integrated validation failed");
    return snapshot;
}
template<class Index> inline bool install(integrated::Simulation& sim,
        const Snapshot& snapshot,const Index& index) {
    if(!valid(snapshot,index))return false;
    integrated::Observation observation{};
    return sim.restore_with_population(*snapshot.state,observation,[&](const World& world){
        return valid_resident_history(world,index);
    });
}
}
