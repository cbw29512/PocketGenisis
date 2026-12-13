#pragma once
#include "lab_research_state_fields.hpp"
#include <limits>
#include <memory>
#include <utility>

namespace genesis::storage::lab_research_state {
inline constexpr std::uint32_t magic=0x53524750; // PGRS
#if defined(PG_LAB_MVP_WIRING_EXPERIMENT)
inline constexpr std::uint16_t version=21,rules=21;
#elif defined(PG_LAB_SPARSE_RESEARCH_EXPERIMENT)
inline constexpr std::uint16_t version=6,rules=6;
#elif defined(PG_LAB_WORD_KNOWLEDGE_EXPERIMENT)
inline constexpr std::uint16_t version=5,rules=5;
#else
inline constexpr std::uint16_t version=3,rules=3;
#endif
inline constexpr std::size_t annual_bytes=51;
inline constexpr std::size_t fixed_bytes=203+sizeof(discovery::TechId)+3*discovery::mask_wire_bytes+std::size_t(discovery::tech_count)*16
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    +8*8+3
#endif
    ;
inline constexpr std::size_t experiment_bytes=21+sizeof(discovery::TechId);
inline constexpr std::size_t holder_bytes=18+discovery::mask_wire_bytes;
#ifdef PG_LAB_SPARSE_RESEARCH_EXPERIMENT
inline constexpr std::size_t community_header_bytes=24+sizeof(discovery::TechId);
inline constexpr std::size_t sparse_record_bytes=annual_bytes+sizeof(discovery::TechId);
inline constexpr std::size_t limit=fixed_bytes+std::size_t(descendant_capacity)*
    (community_header_bytes+std::size_t(discovery::tech_count)*sparse_record_bytes+holder_bytes+experiment_bytes);
#else
inline constexpr std::size_t limit=fixed_bytes+std::size_t(descendant_capacity)*
    (24+std::size_t(discovery::tech_count)*annual_bytes+holder_bytes+experiment_bytes);
#endif
static_assert(descendant_capacity<0xFFFF&&history_capacity<0xFFFF,
              "research component counts require 16-bit capacity fields");
inline bool same(const discovery::Experiment& a,const discovery::Experiment& b) noexcept {
    return a.owner==b.owner&&a.tech==b.tech&&a.work==b.work&&a.active==b.active&&
        a.last_work_tick==b.last_work_tick&&a.researcher==b.researcher&&
        a.community==b.community;
}
inline std::size_t encoded_size(const discovery::State& s) noexcept {
#ifdef PG_LAB_SPARSE_RESEARCH_EXPERIMENT
    std::size_t size=fixed_bytes+std::size_t(s.community_count)*community_header_bytes+
        std::size_t(s.holder_count)*holder_bytes+std::size_t(s.experiment_count)*experiment_bytes;
    for(std::uint32_t i=0;i<s.community_count;++i)
        size+=s.communities[i].annual.size()*sparse_record_bytes;
    return size;
#else
    return fixed_bytes+std::size_t(s.community_count)*
        (24+std::size_t(discovery::tech_count)*annual_bytes)+
        std::size_t(s.holder_count)*holder_bytes+std::size_t(s.experiment_count)*experiment_bytes;
#endif
}
// This component is admitted only at a completed tick, after holder
// reconciliation and after the caller has cleared its transient worker lease.
inline bool valid(const World& w,const discovery::State& s,std::uint64_t cadence) noexcept {
    if(!cadence||w.descendant_count>descendant_capacity||
       w.archive_count>history_capacity||w.next_citizen_id<3||
       s.excluded_worker||s.seen_archive!=w.archive_count||
       s.last_opportunity>w.tick||s.last_teaching>w.tick||
       s.known[0]||s.known[1]||s.job.owner||
       !discovery::records_valid(w,s)||!discovery::founder_archive_valid(s)) return false;
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    if(s.teaching_interval<57||s.teaching_interval>60||s.teaching_credit>=probability::full)return false;
    if(s.community_count&&s.next_community&&
       s.next_community<=s.communities[s.community_count-1].id)return false;
#else
    if(!s.community_count) {
        if(s.next_community!=1) return false;
    } else {
        const auto last=s.communities[s.community_count-1].id;
        if((s.next_community&&s.next_community<=last)||
           (!s.next_community&&last!=std::numeric_limits<std::uint64_t>::max())) return false;
    }
#endif
    const discovery::Experiment empty{};
    const auto& mirror=s.experiment_count?s.experiments[0]:empty;
    if(!same(s.job,mirror)||s.job.tech>=discovery::tech_count||
       s.job.work>discovery::work_required||s.job.last_work_tick>w.tick||
       (s.job.active&&s.job.work>=discovery::work_required)) return false;
    for(std::uint32_t i=0;i<s.experiment_count;++i) {
        const auto& e=s.experiments[i];
        const auto* researcher=discovery::find_mortal(w,e.researcher);
        if(e.owner||e.work>=discovery::work_required||e.last_work_tick>w.tick||
           e.community==discovery::no_community||!researcher||
           !founder_policy::may_work(*researcher,w.tick)) return false;
    }
    for(std::uint32_t i=0;i<s.holder_count;++i)
        if(!discovery::find_mortal(w,s.holders[i].id)) return false;
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    discovery::community_lifecycle::Totals all{};
    if(!discovery::community_lifecycle::aggregate(s,w.tick/discovery::normal_cadence+1,all))
        return false;
#endif
    const auto year=w.tick/discovery::normal_cadence;
    for(std::uint32_t i=0;i<s.community_count;++i)
        for(const auto& annual:s.communities[i].annual)
            if(!annual_research::valid(annual,5,year)) return false;
    for(const auto& first:s.first)
        if((first.founder&&(!founder_policy::is_mortal(first.founder)||
                           first.founder>=w.next_citizen_id))||
           first.tick>w.tick||bool(first.tick)!=bool(first.founder)) return false;
    auto remaining=s.attempts;
    if(s.successes>remaining) return false;
    remaining-=s.successes;
    if(s.failures>remaining) return false;
    remaining-=s.failures;
    if(s.abandoned>remaining) return false;
    remaining-=s.abandoned;
    if(s.experiment_count>remaining) return false;
    remaining-=s.experiment_count;
    return remaining==0;
}
inline Bytes encode(const World& w,const discovery::State& s,std::uint64_t cadence) {
    if(!valid(w,s,cadence)) throw std::runtime_error("invalid laboratory research state");
    Writer out;out.bytes.reserve(encoded_size(s));
    const auto c=world_context(w,cadence);
    out.field(magic);out.field(version);out.field(rules);
    out.field(width);out.field(height);
    out.field(static_cast<std::uint16_t>(descendant_capacity));
    out.field(static_cast<std::uint16_t>(history_capacity));
    out.field(static_cast<discovery::TechId>(discovery::tech_count));
    out.field(static_cast<std::uint8_t>(discovery::work_required));
    out.field(discovery::normal_cadence);out.field(rule_identity());
    out.field(c.seed);out.field(c.tick);out.field(c.next_citizen_id);
    out.field(c.descendants);out.field(c.archive);out.field(c.cadence);
    fields(out,s);out.field(crc32(out.bytes,out.bytes.size()));
    if(out.bytes.size()!=encoded_size(s)||out.bytes.size()>limit)
        throw std::runtime_error("research-state schema size mismatch");
    return std::move(out.bytes);
}
inline Bytes encode(const integrated::State& s){return encode(s.world,s.knowledge,s.cadence);}
inline std::unique_ptr<Snapshot> decode(const Bytes& bytes,const World& w,std::uint64_t cadence) {
    if(!cadence||w.descendant_count>descendant_capacity||
       w.archive_count>history_capacity||w.next_citizen_id<3||
       bytes.size()<fixed_bytes||bytes.size()>limit)
        throw std::runtime_error("invalid research-state component size or world");
    const auto end=bytes.size()-4;
    Reader tail{bytes,end,bytes.size()};std::uint32_t checksum{};tail.field(checksum);
    if(checksum!=crc32(bytes,end)) throw std::runtime_error("research-state CRC mismatch");
    Reader in{bytes,0,end};
    std::uint32_t m{};std::uint16_t v{},law{},x{},y{},active{},history{};
    discovery::TechId technologies{};std::uint8_t work{};
    std::uint64_t saved_cadence{},fingerprint{};Context stored{};
    in.field(m);in.field(v);in.field(law);in.field(x);in.field(y);
    in.field(active);in.field(history);in.field(technologies);in.field(work);
    in.field(saved_cadence);in.field(fingerprint);
    in.field(stored.seed);in.field(stored.tick);in.field(stored.next_citizen_id);
    in.field(stored.descendants);in.field(stored.archive);in.field(stored.cadence);
    if(m!=magic||v!=version||law!=rules||x!=width||y!=height||
       active!=descendant_capacity||history!=history_capacity||
       technologies!=discovery::tech_count||work!=discovery::work_required||
       saved_cadence!=discovery::normal_cadence||fingerprint!=rule_identity())
        throw std::runtime_error("unsupported research-state profile");
    const auto expected=world_context(w,cadence);
    if(!same_context(stored,expected))
        throw std::runtime_error("research-state world identity mismatch");
    auto result=std::make_unique<Snapshot>();
    result->context=expected;
    fields(in,result->knowledge);
    discovery::mirror_experiment(result->knowledge);
    if(in.pos!=end||bytes.size()!=encoded_size(result->knowledge)||
       !valid(w,result->knowledge,cadence)) throw std::runtime_error("invalid research-state payload");
    return result;
}
inline std::unique_ptr<Snapshot> decode(const Bytes& bytes,const integrated::State& s){
    return decode(bytes,s.world,s.cadence);
}
inline void install(integrated::State& s,const Snapshot& x){
    if(!matches_context(s.world,s.cadence,x.context)||
       !valid(s.world,x.knowledge,s.cadence))
        throw std::runtime_error("invalid or foreign research snapshot install");
    s.knowledge=x.knowledge;
}
inline void install(integrated::State& s,Snapshot&& x){
    if(!matches_context(s.world,s.cadence,x.context)||
       !valid(s.world,x.knowledge,s.cadence))
        throw std::runtime_error("invalid or foreign research snapshot install");
    s.knowledge=std::move(x.knowledge);
}
}
