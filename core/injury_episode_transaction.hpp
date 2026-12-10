#pragma once
#include "injury_episode_ledger.hpp"
#include "rng.hpp"
#include "world.hpp"

namespace genesis::injury {
// Candidate event-local deterministic assessment. Identity is independent
// of queue position, shared streams, or the date a due episode is serviced.
// One attempt per episode for now; later real treatment retries need an
// additional durable attempt identity before they can use this domain.
inline constexpr std::uint64_t recovery_domain=UINT64_C(0x574f554e44524331);
inline unsigned assessment_face(std::uint64_t seed,const RecoveryEpisode& e) noexcept {
    Rng root{seed^recovery_domain};
    Rng person{root.next()^e.pixel};
    Rng event{person.next()^e.event};
    Rng attempt{event.next()^e.rule};
    std::uint32_t raw{};attempt.bounded(recovery_faces,raw);return raw;
}
template<std::size_t N,class Reserve>
inline bool commit_assessment(WoundLedger<N>& ledger,Citizen& c,std::uint64_t seed,
        std::uint64_t event,std::uint64_t tick,const Reserve& reserve) noexcept {
    // No effects for stale/dead/foreign state or invalid outstanding damage.
    unsigned total{};
    if(ledger.pixel!=c.id||!wound_total(ledger,c.health,total)||tick<ledger.last_tick)
        return false;
    const RecoveryEpisode* episode=nullptr;
    for(std::size_t i=0;i<ledger.count;++i)
        if(ledger.active[i].event==event){episode=&ledger.active[i];break;}
    if(!episode||episode->status!=EpisodeStatus::pending||tick<episode->due)return false;
    const auto raw=assessment_face(seed,*episode);
    auto staged=ledger;unsigned hp=c.health;
    const auto result=assess_wound(staged,hp,c.id,event,tick,raw);
    if(!result.result.valid)return false;
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    // The episode ledger is authoritative. This bounded derived value
    // travels with the citizen into every immutable death archive.
    unsigned permanent=0,previous=0;
    for(std::size_t i=0;i<ledger.count;++i)
        if(ledger.active[i].status==EpisodeStatus::failed)previous+=ledger.active[i].wound_points;
    for(std::size_t i=0;i<staged.count;++i)
        if(staged.active[i].status==EpisodeStatus::failed)permanent+=staged.active[i].wound_points;
    if(previous!=c.permanent_wound_points||permanent>99||permanent>100-hp)return false;
#endif
    if(!reserve(result))return false;
    // Reserve complete evidence before the nonfallible state/health commit.
    ledger=staged;c.health=static_cast<std::uint8_t>(hp);
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    c.permanent_wound_points=static_cast<std::uint8_t>(permanent);
#endif
    return true;
}
// Passed to the existing hazard owner at a real nonfatal damage boundary.
// The source supplies its actual raw damage draw and the selected care row;
// no caller can gain treatment merely by naming a technology.
template<std::size_t N,class Reserve>
struct WoundAdmission {
    WoundLedger<N>& ledger;
    unsigned raw{},care_level{};
    std::uint32_t rule{};
    const RecoveryRow& row;
    const Reserve& reserve;
    bool operator()(const World& w,const Citizen& c,std::uint64_t event,
                    const Receipt& hit) const noexcept {
        auto staged=ledger;unsigned hp=c.health;
        if(!admit_wound(staged,hp,c.id,event,w.tick,hit,raw,row,care_level,rule)||
           hp!=hit.health_after||!reserve(staged.active[staged.count-1]))return false;
        ledger=staged;return true;
    }
};
}
