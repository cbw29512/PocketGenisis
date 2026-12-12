#pragma once
#include "lab_full_archive_checkpoint_header.hpp"

namespace genesis::storage::lab_full_archive_checkpoint {
template<class Index> inline History history_of(const integrated::State& state,const Index& index) {
    return {state.founding.requested_seed,index.count(),index.fingerprint(),
        state.world.next_citizen_id,static_cast<std::uint32_t>(state.world.descendant_count),
        static_cast<std::uint32_t>(state.world.archive_count),index.causes()};
}
template<class Index> inline Bytes encode(const integrated::State& state,Index& index,
                                           std::size_t trailing_reserve=0) {
    index.extend(state.world.next_citizen_id);
    const auto history=history_of(state,index);
    const auto validate=[&](const World& world){return valid_resident_history(world,index);};
    if(index.seed()!=state.world.seed||index.profile_identity()!=profile_identity()||
       !world_step::compatible_persistable_laws(state.laws,state.cadence)||
       !valid_history(history)||!integrated::valid_with_population(state,validate)||
       !valid_discovery_provenance(state,index))
        throw std::runtime_error("invalid full-engine external-history state");
    const auto seed=state.world.seed,tick=state.world.tick,cadence=state.cadence;
    GenesisChronology chronology{};
    auto biology=lab_biology::encode_external(state.world,index,&chronology);
    if(!genesis_receipt_matches(state,chronology))
        throw std::runtime_error("Genesis receipt disagrees with lifetime history");
    const std::array<Bytes,lab_full_checkpoint::component_count> parts={
        std::move(biology),lab_economy::encode(state),
        lab_ecology::encode(state,{seed,tick,livestock::captures(state.animals),livestock::meat_produced(state.animals)}),
        lab_infrastructure::encode_external(state),lab_research_state::encode(state),
        annual_event_component::encode(state.falls,seed,tick),
        lab_garden::encode(state.world,state.garden)
#ifdef PG_LAB_RECOVERY_RUNTIME_EXPERIMENT
        ,injury_registry::encode(state.wounds,state.world)
#endif
    };
    Writer out;out.bytes.reserve(512*1024);
    out.field(lab_full_checkpoint::magic);out.field(version);out.field(lab_full_checkpoint::rules);
    out.field(static_cast<std::uint16_t>(width));out.field(static_cast<std::uint16_t>(height));
    out.field(static_cast<std::uint16_t>(descendant_capacity));
    out.field(static_cast<std::uint16_t>(history_capacity));
    out.field(lab_full_checkpoint::component_count);
    out.field(seed);out.field(tick);out.field(cadence);out.field(profile_identity());
    out.field(history.requested_seed);out.field(history.count);out.field(history.fingerprint);
    out.field(history.next_id);out.field(history.descendants);out.field(history.archive);
    for(const auto cause:history.causes)out.field(cause);
    std::size_t payload_size=0;
    for(std::size_t i=0;i<parts.size();++i){
        lab_full_checkpoint::require_component_length(i,parts[i].size());
        payload_size=lab_full_checkpoint::add_payload(payload_size,parts[i].size());
        lab_full_checkpoint::append(out,parts[i]);
    }
    const auto wire_size=lab_full_checkpoint::checked_envelope_size(out.bytes.size(),payload_size);
    if(trailing_reserve>std::numeric_limits<std::size_t>::max()-wire_size)
        throw std::runtime_error("full archive trailing reserve overflow");
    out.bytes.reserve(wire_size+trailing_reserve);
    for(const auto& part:parts)out.bytes.insert(out.bytes.end(),part.begin(),part.end());
    out.field(crc32(out.bytes,out.bytes.size()));
    if(out.bytes.size()>lab_full_checkpoint::limit)
        throw std::runtime_error("full archive checkpoint exceeds size limit");
    return std::move(out.bytes);
}
template<class Index> inline std::unique_ptr<Snapshot> decode(const Bytes& bytes,const Index& index) {
    const auto header=inspect(bytes);const auto& history=header.history;
    if(index.seed()!=header.context.seed||index.count()!=history.count||
       index.next_id()!=history.next_id||index.profile_identity()!=profile_identity()||
       index.fingerprint()!=history.fingerprint||index.causes()!=history.causes||
       !index.matches_prefix(history.count,history.fingerprint,history.causes))
        throw std::runtime_error("full archive checkpoint history binding mismatch");
    Reader in{bytes,header.payload_offset,bytes.size()-4};
    std::array<Bytes,lab_full_checkpoint::component_count> parts;
    for(std::size_t i=0;i<parts.size();++i)
        parts[i]=lab_full_checkpoint::take(in,header.lengths[i]);
    if(in.pos!=in.limit)throw std::runtime_error("trailing full archive checkpoint data");
    GenesisChronology chronology{};
    auto world=lab_biology::decode_external(parts[0],header.context.seed,header.context.tick,index,&chronology);
#ifndef PG_LAB_GENESIS_ORIGIN_EXPERIMENT
    // Legacy biology checks resident records only; still audit the complete
    // immutable prefix exactly once before accepting a composite restore.
    if(!valid_history_view(*world,index,&chronology))
        throw std::runtime_error("full archive genealogy validation failed");
#endif
    if(world->next_citizen_id!=history.next_id||world->descendant_count!=history.descendants||
       world->archive_count!=history.archive)
        throw std::runtime_error("full archive resident counts mismatch");
    auto economy=lab_economy::decode(parts[1],*world);
    if(economy->cadence!=header.context.cadence)
        throw std::runtime_error("full archive cadence mismatch");
    auto research=lab_research_state::decode(parts[4],*world,header.context.cadence);
    auto garden=lab_garden::decode(parts[6],*world);
    const lab_ecology::Context ecology_context{header.context.seed,header.context.tick,
        livestock::captures(economy->animals),livestock::meat_produced(economy->animals)};
    auto ecology=lab_ecology::decode(parts[2],ecology_context);
    auto infrastructure=lab_infrastructure::decode(parts[3],*world,research->knowledge);
    auto state=std::make_unique<integrated::State>();state->world=*world;
    lab_economy::install(*state,*economy);lab_research_state::install(*state,*research);
    lab_ecology::install(*state,*ecology);lab_infrastructure::install(*state,*infrastructure);
    lab_garden::install(*state,*garden);
    annual_event_component::decode(parts[5],header.context.seed,header.context.tick,state->falls);
#ifdef PG_LAB_RECOVERY_RUNTIME_EXPERIMENT
    state->wounds=injury_registry::decode(parts[7],state->world);
#endif
    // Biology has already validated the complete history of this exact
    // decoded World. Remaining component installation cannot change identities.
    if(!genesis_receipt_matches(*state,chronology))
        throw std::runtime_error("restored Genesis receipt disagrees with lifetime history");
    auto snapshot=std::make_unique<Snapshot>();
    snapshot->context=header.context;snapshot->history=history;snapshot->state=std::move(state);
    if(!detail::valid_composite(*snapshot,index,[&](const World& current){
        return valid_resident_history(current,index)&&portable::valid_ledger(current);
    }))throw std::runtime_error("full archive integrated validation failed");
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
