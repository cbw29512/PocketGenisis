#pragma once
#include "injury.hpp"
#include <cstddef>

namespace genesis::injury {
// Bounded, per-patient candidate. Capacity is a storage-owner parameter,
// not a gameplay limit: the caller must reserve space before damage commits.
// Recovered entries leave the active ledger only with a durable receipt.
template<std::size_t Capacity>
struct WoundLedger {
    static_assert(Capacity>0&&Capacity<=99,"bounded nonfatal wound capacity");
    std::uint64_t pixel{},last_tick{},last_event{};
    std::size_t count{};
    std::array<RecoveryEpisode,Capacity> active{};
};
inline constexpr bool later(std::uint64_t tick,std::uint64_t event,
        std::uint64_t previous_tick,std::uint64_t previous_event) noexcept {
    return tick>previous_tick||(tick==previous_tick&&event>previous_event);
}
// Outstanding wound points are attributed missing health, not extra HP.
// Reject inconsistent state before publishing a ceiling or mutation.
inline constexpr bool wound_total_fields(std::uint64_t pixel,std::uint64_t last_tick,
        std::uint64_t last_event,const RecoveryEpisode* active,std::size_t count,
        std::size_t capacity,unsigned health,unsigned& total) noexcept {
    total=0;
    if(!health||health>100||count>capacity||(count&&!active))return false;
    if(!pixel)return !count&&!last_tick&&!last_event;
    if(pixel<3||!last_tick||!last_event)return false;
    unsigned sum=0;
    std::uint64_t tick=0,event=0;
    for(std::size_t i=0;i<count;++i){
        const auto& e=active[i];
        if(!valid_episode(e)||e.pixel!=pixel||e.status==EpisodeStatus::recovered||
           !later(e.start,e.event,tick,event)||
           later(e.start,e.event,last_tick,last_event)||
           e.wound_points>100-health-sum)return false;
        // Decoded state must obey the same active-event uniqueness as
        // live admission, even if forged records use different start ticks.
        for(std::size_t j=0;j<i;++j)if(active[j].event==e.event)return false;
        sum+=e.wound_points;tick=e.start;event=e.event;
    }
    total=sum;return true;
}
template<std::size_t N>
inline constexpr bool wound_total(const WoundLedger<N>& w,unsigned health,
                                  unsigned& total) noexcept {
    return wound_total_fields(w.pixel,w.last_tick,w.last_event,w.active.data(),
                              w.count,N,health,total);
}
template<std::size_t N>
inline constexpr bool healing_ceiling(const WoundLedger<N>& w,unsigned health,
                                     unsigned& ceiling) noexcept {
    ceiling=0;unsigned wounds{};
    if(!wound_total(w,health,wounds))return false;
    ceiling=100-wounds;return true;
}
// Stage the actual injury and its episode together. No overwrite on a full
// ledger, duplicate event, stale chronology or inconsistent health receipt.
template<std::size_t N>
inline constexpr bool admit_wound(WoundLedger<N>& w,unsigned& health,
        std::uint64_t pixel,std::uint64_t event,std::uint64_t tick,
        Receipt hit,unsigned raw,const RecoveryRow& row,unsigned care_level,
        std::uint32_t rule) noexcept {
    unsigned wounds{};
    if(!wound_total(w,health,wounds)||w.count==N||hit.health_before!=health||
       (w.pixel&&w.pixel!=pixel)||!later(tick,event,w.last_tick,w.last_event))return false;
    // An active event cannot be relabeled as a later injury.
    for(std::size_t i=0;i<w.count;++i)if(w.active[i].event==event)return false;
    const auto e=admit_episode(pixel,event,tick,hit,raw,row,care_level,rule);
    if(!valid_episode(e)||wounds+e.wound_points>100-hit.health_after)return false;
    w.pixel=pixel;w.last_tick=tick;w.last_event=event;
    w.active[w.count++]=e;health=hit.health_after;return true;
}
// No RNG. The caller supplies the actual scheduled die on staged state,
// reserves evidence, then commits ledger, health and receipt atomically.
// Failed recovery keeps its wound points; a successful episode alone releases
// those points. Re-admission of retired events is blocked by the watermark.
template<std::size_t N>
inline constexpr EpisodeAssessment assess_wound(WoundLedger<N>& w,unsigned& health,
        std::uint64_t pixel,std::uint64_t event,std::uint64_t tick,unsigned roll) noexcept {
    unsigned wounds{};
    if(!wound_total(w,health,wounds)||pixel!=w.pixel||tick<w.last_tick)return {};
    for(std::size_t i=0;i<w.count;++i){
        if(w.active[i].event!=event)continue;
        const auto result=assess_episode(w.active[i],pixel,tick,health,roll);
        if(!result.result.valid)return {};
        if(result.result.success){
            // Existing wound accounting guarantees the full attributed loss
            // is still missing, so a partial/cross-wound heal is invalid.
            if(result.result.restored!=w.active[i].wound_points)return {};
            for(std::size_t j=i+1;j<w.count;++j)w.active[j-1]=w.active[j];
            w.active[--w.count]={};
        }else w.active[i]=result.next;
        health=result.result.health_after;return result;
    }
    return {};
}
}
