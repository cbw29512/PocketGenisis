#pragma once
#if !defined(PG_D1000_RESEARCH_PROBE)
#error "Laboratory research-state persistence requires the mortal d1000 research layout"
#endif
#include "../core/integrated_world.hpp"
#include "byte_codec.hpp"

namespace genesis::storage::lab_research_state {
struct Context {
    std::uint64_t seed{},tick{},next_citizen_id{},cadence{};
    std::uint32_t descendants{},archive{};
};
struct Snapshot {Context context{};discovery::State knowledge{};};
inline Context world_context(const World& w,std::uint64_t cadence) noexcept {
    return {w.seed,w.tick,w.next_citizen_id,cadence,
        static_cast<std::uint32_t>(w.descendant_count),
        static_cast<std::uint32_t>(w.archive_count)};
}
inline bool same_context(const Context& a,const Context& b) noexcept {
    return a.seed==b.seed&&a.tick==b.tick&&a.next_citizen_id==b.next_citizen_id&&
        a.cadence==b.cadence&&a.descendants==b.descendants&&a.archive==b.archive;
}
inline bool matches_context(const World& w,std::uint64_t cadence,const Context& expected) noexcept {
    if(!cadence||w.descendant_count>descendant_capacity||
       w.archive_count>history_capacity||w.next_citizen_id<3) return false;
    return same_context(world_context(w,cadence),expected);
}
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
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    hash=mix_identity(hash,discovery::community_lifecycle::version);
    hash=mix_identity(hash,discovery::demand_version);
#endif
    hash=mix_identity(hash,discovery::founder_archive_version);
#ifdef PG_GARDEN_SANCTUARY_PROBE
    hash=mix_identity(hash,probability::population_policy_version);
#endif
#ifdef PG_LAB_WORD_KNOWLEDGE_EXPERIMENT
    hash=mix_identity(hash,UINT64_C(0x4b4e4f57574f5244));
    hash=mix_identity(hash,discovery::mask_wire_bytes);
    hash=mix_identity(hash,sizeof(discovery::TechId));
#ifdef PG_LAB_SPARSE_RESEARCH_EXPERIMENT
    hash=mix_identity(hash,UINT64_C(0x5350415253453031));
#endif
#endif
    for(const auto& rule:discovery::rules) {
#ifdef PG_LAB_WORD_KNOWLEDGE_EXPERIMENT
        for(auto word:rule.prerequisites.data)hash=mix_identity(hash,word);
#else
        hash=mix_identity(hash,rule.prerequisites);
#endif
        hash=mix_identity(hash,rule.wood);
        hash=mix_identity(hash,rule.stone);hash=mix_identity(hash,rule.food);
        hash=mix_identity(hash,rule.chance);
    }
    for(unsigned level=0;level<=5;++level)
        hash=mix_identity(hash,static_cast<std::uint32_t>(
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
            discovery::retained_research_complexity(discovery::fire,level)));
#else
            annual_research::research_complexity_modifier(level,5)));
#endif
#if defined(PG_LAB_STORAGE_PRESERVATION_EXPERIMENT) || defined(PG_LAB_MVP_WIRING_EXPERIMENT)
    hash=mix_identity(hash,UINT64_C(0x53544f5252455331));
    for(unsigned level=0;level<=5;++level)
        hash=mix_identity(hash,static_cast<std::uint32_t>(
            discovery::retained_research_complexity(discovery::food_storage,level)));
#endif
    for(std::uint32_t n=0;n<=descendant_capacity+history_capacity;++n)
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
// Encode every declared knowledge word, including padding for semantic validation.
template<class IO,class M> inline void mask_fields(IO& io,M& mask){
#ifdef PG_LAB_WORD_KNOWLEDGE_EXPERIMENT
    for(auto& word:mask.data)io.field(word);
#else
    io.field(mask);
#endif
}
#ifdef PG_LAB_SPARSE_RESEARCH_EXPERIMENT
// Sorted explicit IDs and materialized states only. Decode rejects unknown,
// duplicate and out-of-order IDs before allocation or insertion.
inline void community_annual_fields(Writer& io,const discovery::SparseAnnualBook<discovery::tech_count>& book){
    io.field(static_cast<discovery::TechId>(book.size()));
    for(const auto& entry:book.entries()){
        io.field(entry.id);annual_fields(io,entry.state);
    }
}
inline void community_annual_fields(Reader& io,discovery::SparseAnnualBook<discovery::tech_count>& book){
    discovery::TechId n{},previous{};io.field(n);
    constexpr std::size_t record_bytes=sizeof(discovery::TechId)+51;
    if(n>discovery::tech_count||io.pos>io.limit||n>(io.limit-io.pos)/record_bytes)
        throw std::runtime_error("invalid sparse research record count");
    for(unsigned i=0;i<n;++i){
        discovery::TechId id{};io.field(id);
        if(id>=discovery::tech_count||(i&&id<=previous))
            throw std::runtime_error("unordered or unknown sparse research ID");
        auto* record=book.ensure(id);
        if(!record)throw std::runtime_error("cannot allocate sparse research record");
        annual_fields(io,*record);previous=id;
    }
}
#endif
// Explicit scalar fields only. The compatibility job mirror is reconstructed
// from experiments; excluded_worker is transient and must be zero at a boundary.
template<class IO,class S> inline void fields(IO& io,S& s){
    io.field(s.next_community);io.field(s.seen_archive);mask_fields(io,s.founder_archive);
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    auto& retired=s.retired_communities;
    io.field(retired.communities);io.field(retired.attempts);io.field(retired.failures);
    io.field(retired.advances);io.field(retired.configured_ppm);io.field(retired.effective_ppm);
    io.field(retired.contributors_year);io.field(retired.contributors);
#endif
    io.field(s.rediscoveries);io.field(s.losses);io.field(s.teachings);
    io.field(s.material_wood);io.field(s.material_stone);io.field(s.material_food);
    io.field(s.abandoned_labor);io.field(s.attempts);io.field(s.successes);
    io.field(s.failures);io.field(s.abandoned);
    io.field(s.last_opportunity);io.field(s.last_teaching);
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    io.field(s.teaching_credit);io.field(s.teaching_interval);
#endif
    for(auto& mask:s.known)mask_fields(io,mask);
    for(auto& first:s.first){io.field(first.tick);io.field(first.founder);}
    count(io,s.community_count);count(io,s.holder_count);count(io,s.experiment_count);
    for(std::uint32_t i=0;i<s.community_count;++i){
        auto& community=s.communities[i];
        io.field(community.id);io.field(community.contributors_year);
        io.field(community.contributors);
#ifdef PG_LAB_SPARSE_RESEARCH_EXPERIMENT
        community_annual_fields(io,community.annual);
#else
        for(auto& annual:community.annual)annual_fields(io,annual);
#endif
    }
    for(std::uint32_t i=0;i<s.holder_count;++i){
        auto& holder=s.holders[i];
        io.field(holder.id);mask_fields(io,holder.known);io.field(holder.community);
        io.field(holder.contributed_year);
    }
    for(std::uint32_t i=0;i<s.experiment_count;++i)experiment_fields(io,s.experiments[i]);
}
}
