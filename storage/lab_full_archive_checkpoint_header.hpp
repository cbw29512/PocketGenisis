#pragma once
#include "lab_full_checkpoint.hpp"
#include "lab_full_history_segment.hpp"
#include "replay_lineage.hpp"

namespace genesis::storage::lab_full_archive_checkpoint {
#if defined(PG_LAB_MVP_WIRING_EXPERIMENT)
inline constexpr std::uint16_t version=6;
#elif defined(PG_LAB_SHARED_HAZARD_EXPERIMENT)
inline constexpr std::uint16_t version=5;
#elif defined(PG_LAB_WILDLIFE_FATALITY_EXPERIMENT)
inline constexpr std::uint16_t version=4;
#else
inline constexpr std::uint16_t version=3;
#endif
using Context=lab_full_checkpoint::Context;
using Causes=std::array<std::uint64_t,death_cause_count>;
struct History {
    std::uint64_t requested_seed{},count{},fingerprint{},next_id{};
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
    if(h.next_id<3||h.count>h.next_id-3||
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
        index.profile_identity()==profile_identity()&&index.fingerprint()==h.fingerprint&&
        index.causes()==h.causes&&index.matches_prefix(h.count,h.fingerprint,h.causes);
}
// First discoveries are permanent, but their attributed mortal must have
// existed and reached adulthood when the discovery happened. Resolve the
// resident tail or immutable prefix without scanning lifetime history.
template<class Index> inline bool valid_discovery_provenance(const integrated::State& state,
                                                              const Index& index) {
    const auto& w=state.world;
    if(w.descendant_count>descendant_capacity||w.archive_count>history_capacity)return false;
    ResidentDeaths resident;
    if(!resident.build(w))return false;
    for(const auto& first:state.knowledge.first) {
        if(!first.founder){if(first.tick)return false;continue;}
        if(first.founder<3||!first.tick||first.tick>w.tick)return false;
        const auto person=storage::detail::history_person(w,index,resident,first.founder);
        if(!person.person||person.person->birth_tick>first.tick||
           life_stage(*person.person,first.tick)<LifeStage::adult||
           (person.dead&&person.death_tick<first.tick))return false;
    }
    return true;
}
inline bool genesis_receipt_matches([[maybe_unused]] const integrated::State& state,
                                    [[maybe_unused]] const GenesisChronology& chronology) noexcept {
#ifdef PG_LAB_GENESIS_ORIGIN_EXPERIMENT
    return chronology.generations==state.garden.genesis_count&&
           chronology.last_id==state.garden.last_genesis_id&&
           chronology.last_tick==state.garden.last_genesis_tick;
#else
    return true;
#endif
}
namespace detail {
// Common composite invariants; the caller supplies the appropriate population
// validation for the current transaction. Never use this as a public restore API.
template<class Index,class Validate> inline bool valid_composite(
    const Snapshot& snapshot,const Index& index,const Validate& population) {
    if(!matches(snapshot,index))return false;
    const auto& state=*snapshot.state;const auto& h=snapshot.history;
    return snapshot.context.seed==state.world.seed&&snapshot.context.tick==state.world.tick&&
        snapshot.context.cadence==state.cadence&&
        world_step::compatible_persistable_laws(state.laws,state.cadence)&&
        h.requested_seed==state.founding.requested_seed&&
        h.next_id==state.world.next_citizen_id&&h.descendants==state.world.descendant_count&&
        h.archive==state.world.archive_count&&valid_discovery_provenance(state,index)&&
        integrated::valid_with_population(state,population);
}
}
template<class Index> inline bool valid(const Snapshot& snapshot,const Index& index) {
    GenesisChronology chronology{};
    return detail::valid_composite(snapshot,index,[&](const World& world){
        return lab_biology::valid_external(world,index,&chronology);
    })&&genesis_receipt_matches(*snapshot.state,chronology);
}
inline Header inspect(const Bytes& bytes) {
    if(bytes.size()<lab_full_checkpoint::archive_envelope_bytes||bytes.size()>lab_full_checkpoint::limit)
        throw std::runtime_error("invalid full archive checkpoint size");
    const auto end=bytes.size()-4;
    Reader tail{bytes,end,bytes.size()};std::uint32_t checksum{};tail.field(checksum);
    if(checksum!=crc32(bytes,end))throw std::runtime_error("full archive checkpoint CRC mismatch");
    Reader in{bytes,0,end};
    std::uint32_t m{};std::uint16_t v{},law{},x{},y{},active{},resident{};
    std::uint8_t count{};std::uint64_t identity{};Header header{};
    in.field(m);in.field(v);in.field(law);in.field(x);in.field(y);
    in.field(active);in.field(resident);in.field(count);
    in.field(header.context.seed);in.field(header.context.tick);in.field(header.context.cadence);
    in.field(identity);
    auto& h=header.history;
    in.field(h.requested_seed);in.field(h.count);in.field(h.fingerprint);in.field(h.next_id);
    in.field(h.descendants);in.field(h.archive);
    for(auto& cause:h.causes)in.field(cause);
    if(m!=lab_full_checkpoint::magic||v!=version||law!=lab_full_checkpoint::rules||
       x!=width||y!=height||active!=descendant_capacity||resident!=history_capacity||
       count!=lab_full_checkpoint::component_count||identity!=profile_identity()||
       !header.context.cadence||!valid_history(h))
        throw std::runtime_error("unsupported full archive checkpoint profile");
    std::size_t total=0;
    for(std::size_t i=0;i<header.lengths.size();++i) {
        in.field(header.lengths[i]);
        lab_full_checkpoint::require_component_length(i,header.lengths[i]);
        total=lab_full_checkpoint::add_payload(total,header.lengths[i]);
    }
    if(total!=end-in.pos)throw std::runtime_error("full archive component lengths mismatch");
    header.payload_offset=in.pos;
    return header;
}
}
