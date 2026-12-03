#pragma once
#if !defined(PG_D1000_RESEARCH_PROBE)
#error "Laboratory research-state persistence requires the mortal d1000 research layout"
#endif
#include "../core/integrated_world.hpp"
#include "byte_codec.hpp"

namespace genesis::storage::lab_research_state {
inline void boolean(Writer& io,bool value){io.field(static_cast<std::uint8_t>(value));}
inline void boolean(Reader& io,bool& value){
    std::uint8_t encoded{};io.field(encoded);
    if(encoded>1)throw std::runtime_error("invalid research-state boolean");
    value=encoded!=0;
}
inline void count(Writer& io,const std::uint32_t& value){
    io.count(value,descendant_capacity);
}
inline void count(Reader& io,std::uint32_t& value){
    std::size_t decoded{};io.count(decoded,descendant_capacity);
    value=static_cast<std::uint32_t>(decoded);
}
inline void annual_fields(Writer& io,const annual_research::AnnualState& s){
    io.field(s.last_year);io.field(s.attempts);io.field(s.failures);io.field(s.advances);
    io.field(s.level);io.field(s.historical_max);boolean(io,s.checked);
    io.field(s.configured_ppm);io.field(s.effective_ppm);
}
inline void annual_fields(Reader& io,annual_research::AnnualState& s){
    io.field(s.last_year);io.field(s.attempts);io.field(s.failures);io.field(s.advances);
    io.field(s.level);io.field(s.historical_max);boolean(io,s.checked);
    io.field(s.configured_ppm);io.field(s.effective_ppm);
}
inline void experiment_fields(Writer& io,const discovery::Experiment& e){
    io.field(e.owner);io.field(e.tech);io.field(e.work);boolean(io,e.active);
    io.field(e.last_work_tick);io.field(e.researcher);io.field(e.community);
}
inline void experiment_fields(Reader& io,discovery::Experiment& e){
    io.field(e.owner);io.field(e.tech);io.field(e.work);boolean(io,e.active);
    io.field(e.last_work_tick);io.field(e.researcher);io.field(e.community);
}
// Explicit scalar fields only. The compatibility job mirror is reconstructed
// from experiments; excluded_worker is transient and must be zero at a boundary.
template<class IO,class S> inline void fields(IO& io,S& s){
    io.field(s.next_community);io.field(s.seen_archive);
    io.field(s.rediscoveries);io.field(s.losses);io.field(s.teachings);
    io.field(s.material_wood);io.field(s.material_stone);io.field(s.material_food);
    io.field(s.abandoned_labor);io.field(s.attempts);io.field(s.successes);
    io.field(s.failures);io.field(s.abandoned);
    io.field(s.last_opportunity);io.field(s.last_teaching);
    for(auto& mask:s.known)io.field(mask);
    for(auto& first:s.first){io.field(first.tick);io.field(first.founder);}
    count(io,s.community_count);count(io,s.holder_count);count(io,s.experiment_count);
    for(std::uint32_t i=0;i<s.community_count;++i){
        auto& community=s.communities[i];io.field(community.id);
        for(auto& annual:community.annual)annual_fields(io,annual);
    }
    for(std::uint32_t i=0;i<s.holder_count;++i){
        auto& holder=s.holders[i];
        io.field(holder.id);io.field(holder.known);io.field(holder.community);
    }
    for(std::uint32_t i=0;i<s.experiment_count;++i)experiment_fields(io,s.experiments[i]);
}
}
