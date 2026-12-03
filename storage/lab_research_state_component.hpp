#pragma once
#include "lab_research_state_fields.hpp"
#include <limits>
#include <memory>
#include <utility>

namespace genesis::storage::lab_research_state {
inline constexpr std::uint32_t magic=0x53524750; // PGRS
inline constexpr std::uint16_t version=1,rules=1;
inline constexpr std::size_t annual_bytes=51;
inline constexpr std::size_t fixed_bytes=200+std::size_t(discovery::tech_count)*16;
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
inline constexpr std::size_t limit=fixed_bytes+std::size_t(descendant_capacity)*
    (8+std::size_t(discovery::tech_count)*annual_bytes+12+22);
static_assert(descendant_capacity<0xFFFF&&history_capacity<0xFFFF,
              "research component counts require 16-bit capacity fields");
struct Context {
    std::uint64_t seed{},tick{},next_citizen_id{};
    std::uint32_t descendants{},archive{};
};
struct Snapshot {discovery::State knowledge{};};
inline Context world_context(const World& w) noexcept {
    return {w.seed,w.tick,w.next_citizen_id,
        static_cast<std::uint32_t>(w.descendant_count),
        static_cast<std::uint32_t>(w.archive_count)};
}
inline bool same(const discovery::Experiment& a,const discovery::Experiment& b) noexcept {
    return a.owner==b.owner&&a.tech==b.tech&&a.work==b.work&&a.active==b.active&&
        a.last_work_tick==b.last_work_tick&&a.researcher==b.researcher&&
        a.community==b.community;
}
inline std::size_t encoded_size(const discovery::State& s) noexcept {
    return fixed_bytes+std::size_t(s.community_count)*
        (8+std::size_t(discovery::tech_count)*annual_bytes)+
        std::size_t(s.holder_count)*12+std::size_t(s.experiment_count)*22;
}
// This component is admitted only at a completed tick, after holder
// reconciliation and after the caller has cleared its transient worker lease.
inline bool valid(const World& w,const discovery::State& s) noexcept {
    if(w.descendant_count>descendant_capacity||w.archive_count>history_capacity||
       w.next_citizen_id<3||s.excluded_worker||s.seen_archive!=w.archive_count||
       s.last_opportunity>w.tick||s.last_teaching>w.tick||
       s.job.owner||!discovery::records_valid(w,s)) return false;
    if(!s.community_count) {
        if(s.next_community!=1) return false;
    } else {
        const auto last=s.communities[s.community_count-1].id;
        if((s.next_community&&s.next_community<=last)||
           (!s.next_community&&last!=std::numeric_limits<std::uint64_t>::max())) return false;
    }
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
inline Bytes encode(const World& w,const discovery::State& s) {
    if(!valid(w,s)) throw std::runtime_error("invalid laboratory research state");
    Writer out;out.bytes.reserve(encoded_size(s));
    const auto c=world_context(w);
    out.field(magic);out.field(version);out.field(rules);
    out.field(width);out.field(height);
    out.field(static_cast<std::uint16_t>(descendant_capacity));
    out.field(static_cast<std::uint16_t>(history_capacity));
    out.field(static_cast<std::uint8_t>(discovery::tech_count));
    out.field(static_cast<std::uint8_t>(discovery::work_required));
    out.field(discovery::normal_cadence);out.field(rule_identity());
    out.field(c.seed);out.field(c.tick);out.field(c.next_citizen_id);
    out.field(c.descendants);out.field(c.archive);
    fields(out,s);out.field(crc32(out.bytes,out.bytes.size()));
    if(out.bytes.size()!=encoded_size(s)||out.bytes.size()>limit)
        throw std::runtime_error("research-state schema size mismatch");
    return std::move(out.bytes);
}
inline Bytes encode(const integrated::State& s){return encode(s.world,s.knowledge);}
inline std::unique_ptr<Snapshot> decode(const Bytes& bytes,const World& w) {
    if(w.descendant_count>descendant_capacity||w.archive_count>history_capacity||
       w.next_citizen_id<3||bytes.size()<fixed_bytes||bytes.size()>limit)
        throw std::runtime_error("invalid research-state component size or world");
    const auto end=bytes.size()-4;
    Reader tail{bytes,end,bytes.size()};std::uint32_t checksum{};tail.field(checksum);
    if(checksum!=crc32(bytes,end)) throw std::runtime_error("research-state CRC mismatch");
    Reader in{bytes,0,end};
    std::uint32_t m{};std::uint16_t v{},law{},x{},y{},active{},history{};
    std::uint8_t technologies{},work{};
    std::uint64_t cadence{},fingerprint{};Context stored{};
    in.field(m);in.field(v);in.field(law);in.field(x);in.field(y);
    in.field(active);in.field(history);in.field(technologies);in.field(work);
    in.field(cadence);in.field(fingerprint);
    in.field(stored.seed);in.field(stored.tick);in.field(stored.next_citizen_id);
    in.field(stored.descendants);in.field(stored.archive);
    if(m!=magic||v!=version||law!=rules||x!=width||y!=height||
       active!=descendant_capacity||history!=history_capacity||
       technologies!=discovery::tech_count||work!=discovery::work_required||
       cadence!=discovery::normal_cadence||fingerprint!=rule_identity())
        throw std::runtime_error("unsupported research-state profile");
    const auto expected=world_context(w);
    if(stored.seed!=expected.seed||stored.tick!=expected.tick||
       stored.next_citizen_id!=expected.next_citizen_id||
       stored.descendants!=expected.descendants||stored.archive!=expected.archive)
        throw std::runtime_error("research-state world identity mismatch");
    auto result=std::make_unique<Snapshot>();
    fields(in,result->knowledge);
    discovery::mirror_experiment(result->knowledge);
    if(in.pos!=end||bytes.size()!=encoded_size(result->knowledge)||
       !valid(w,result->knowledge)) throw std::runtime_error("invalid research-state payload");
    return result;
}
inline void install(integrated::State& s,const Snapshot& x){s.knowledge=x.knowledge;}
inline void install(integrated::State& s,Snapshot&& x){s.knowledge=std::move(x.knowledge);}
}
