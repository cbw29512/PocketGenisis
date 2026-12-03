#pragma once
#if !defined(PG_D1000_RESEARCH_PROBE)
#error "Laboratory research-state persistence requires the mortal d1000 research layout"
#endif
#include "../core/integrated_world.hpp"
#include "byte_codec.hpp"

namespace genesis::storage::lab_research_state {
constexpr std::uint64_t mix_identity(std::uint64_t hash,std::uint64_t value) noexcept {
    for(unsigned byte=0;byte<8;++byte) {
        hash^=(value>>(byte*8))&0xFFu;
        hash*=1099511628211ULL;
    }
    return hash;
}
inline constexpr std::uint64_t rule_identity() noexcept {
    auto hash=1469598103934665603ULL;
    hash=mix_identity(hash,width);hash=mix_identity(hash,height);
    hash=mix_identity(hash,descendant_capacity);hash=mix_identity(hash,history_capacity);
    hash=mix_identity(hash,discovery::tech_count);hash=mix_identity(hash,discovery::work_required);
    hash=mix_identity(hash,discovery::normal_cadence);hash=mix_identity(hash,discovery::probe_cadence);
    hash=mix_identity(hash,discovery::stall_limit);
    hash=mix_identity(hash,probability::faces);hash=mix_identity(hash,probability::full);
    hash=mix_identity(hash,annual_research::ppm_per_success);
    hash=mix_identity(hash,discovery::contributor_policy_version);
    for(const auto& rule:discovery::rules) {
        hash=mix_identity(hash,rule.prerequisites);hash=mix_identity(hash,rule.wood);
        hash=mix_identity(hash,rule.stone);hash=mix_identity(hash,rule.food);
        hash=mix_identity(hash,rule.chance);
    }
    for(unsigned level=0;level<=5;++level)
        hash=mix_identity(hash,static_cast<std::uint32_t>(
            annual_research::research_complexity_modifier(level,5)));
    for(std::uint32_t n=0;n<=descendant_capacity;++n)
        hash=mix_identity(hash,probability::workforce_bonus_percent(n));
    return hash;
}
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
        auto& community=s.communities[i];
        io.field(community.id);io.field(community.contributors_year);
        io.field(community.contributors);
        for(auto& annual:community.annual)annual_fields(io,annual);
    }
    for(std::uint32_t i=0;i<s.holder_count;++i){
        auto& holder=s.holders[i];
        io.field(holder.id);io.field(holder.known);io.field(holder.community);
        io.field(holder.contributed_year);
    }
    for(std::uint32_t i=0;i<s.experiment_count;++i)experiment_fields(io,s.experiments[i]);
}
}
