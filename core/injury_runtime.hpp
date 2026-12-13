#pragma once
#if !defined(PG_LAB_COMBINED_HAZARD_EXPERIMENT) || !defined(PG_LAB_PRIMITIVE_MORTALITY) || defined(ARDUINO) || defined(ESP_PLATFORM)
#error "Recovery runtime requires the combined disposable host profile"
#endif
#include "injury_episode_transaction.hpp"
#include "injury_runtime_ledger.hpp"
#include "population.hpp"
#include "probability.hpp"
#include <algorithm>
#include <vector>

namespace genesis::injury::runtime {
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
inline constexpr unsigned version=4;
#else
inline constexpr unsigned version=3;
#endif
inline constexpr unsigned rule=1,first_aid_rule=2;
inline constexpr unsigned treatment_wood=1;
// Provisional natural recovery row from the design discussion, not a
// calibrated historical rate. No medical capability is credited yet.
// Durations are rounded upward to simulation ticks; D1000 winning faces.
inline constexpr unsigned days[]{3,7,14,30,60,90,180,270,365,730};
inline constexpr unsigned faces[]{950,850,700,550,400,250,150,100,50,10};
inline constexpr RecoveryRow natural_row=[]() constexpr {
    RecoveryRow row{};
    for(unsigned i=0;i<severity_faces;++i)
        row[i]={(std::uint64_t(days[i])*ticks_per_year+364)/365,faces[i]};
    return row;
}();
inline constexpr unsigned aid_days[]{1,3,7,14,30,45,90,135,180,365};
inline constexpr unsigned aid_faces[]{990,950,900,800,700,500,400,300,150,50};
inline constexpr RecoveryRow first_aid_row=[]() constexpr {
    RecoveryRow row{};
    for(unsigned i=0;i<severity_faces;++i)
        row[i]={(std::uint64_t(aid_days[i])*ticks_per_year+364)/365,aid_faces[i]};
    return row;
}();
// Record the paid retained level once. The existing D1000 roll remains
// uncertain, even when an already high first-aid threshold reaches its cap.
inline constexpr RecoveryPolicy first_aid_policy(unsigned severity,unsigned level) noexcept {
    auto policy=recovery_policy(first_aid_row,severity);
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    if(!level||level>5||!valid_recovery_policy(policy))return {};
    policy.winning_faces=probability::research_threshold(probability::adjusted_chance(
        static_cast<probability::BasisPoints>(policy.winning_faces*10),
        probability::operating_level(level).benefit));
#else
    if(level!=1)return {};
#endif
    return policy;
}
// Allocate episode storage only on actual injury; retain identity until death.
struct Registry {std::vector<Ledger> patients;bool service_fault{};};
enum class Kind : std::uint8_t {admitted=1,assessed=2,death_closed=3,treated=4};
struct Evidence {Kind kind{};std::uint64_t tick{};RecoveryEpisode episode{};RecoveryReceipt result{};};
using Sink=bool(*)(void*,const Evidence&) noexcept;
inline Sink sink=nullptr;
inline void* context=nullptr;
inline bool publish(const Evidence& e) noexcept {return sink&&sink(context,e);}
template<class R> inline auto find(R& r,std::uint64_t pixel) noexcept {
    return std::lower_bound(r.patients.begin(),r.patients.end(),pixel,
        [](const Ledger& l,std::uint64_t id){return l.pixel<id;});
}
inline Citizen* patient(World& w,std::uint64_t pixel) noexcept {
    const auto slot=live_slot(w,pixel);
    return slot>=2&&slot<live_capacity?&w.descendants[slot-2]:nullptr;
}
inline bool valid(const Registry& r,const World& w) noexcept {
    if(r.service_fault||w.descendant_count>descendant_capacity||r.patients.size()>w.descendant_count)return false;
    std::uint64_t previous=0;
    for(const auto& l:r.patients){
        const auto* c=live_citizen(w,l.pixel);unsigned total{};
        if(l.pixel<=previous||l.pixel<3||!c||!c->health||l.last_tick>w.tick||
           !wound_total(l,c->health,total))return false;
        for(std::size_t i=0;i<l.active.size();++i){
            const auto& e=l.active[i];
            const bool aided=e.rule==first_aid_rule;
            const auto policy=aided?first_aid_policy(e.severity,e.care_level):recovery_policy(natural_row,e.severity);
            const auto begun=aided?e.treatment_tick:e.start;
            if((!aided&&(e.rule!=rule||e.care_level))||!valid_recovery_policy(policy)||
               e.assessed_tick>w.tick||e.treatment_tick>w.tick||
               (aided?(!e.provider||e.provider>=w.next_citizen_id||!e.treatment_tick):
                       (e.provider||e.treatment_tick))||
               e.due-begun!=policy.duration_ticks||e.winning_faces!=policy.winning_faces||
               (e.status==EpisodeStatus::failed&&e.assessment_roll!=assessment_face(w.seed,e)))return false;
        }
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
        unsigned permanent=0;
        for(const auto& e:l.active)if(e.status==EpisodeStatus::failed)permanent+=e.wound_points;
        if(permanent!=c->permanent_wound_points)return false;
#endif
        previous=l.pixel;
    }
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    // A nonzero permanent summary must have a matching living episode
    // owner. Reject forged or detached summaries on save/restore.
    for(std::size_t i=0;i<w.descendant_count;++i){
        const auto& c=w.descendants[i];
        if(!c.permanent_wound_points)continue;
        const auto at=find(r,c.id);
        if(at==r.patients.end()||at->pixel!=c.id)return false;
    }
#endif
    return true;
}
struct Admit {
    Registry& registry;
    bool operator()(const World& w,const Citizen& c,std::uint64_t event,
                    const Receipt& hit,unsigned raw) const noexcept {
        auto at=find(registry,c.id);
        const bool existing=at!=registry.patients.end()&&at->pixel==c.id;
        if(!existing){
            // Reserve capacity before evidence or state changes. Allocation
            // refusal invalidates the enclosing tick, never loses a wound.
            const auto index=std::size_t(at-registry.patients.begin());
            if(registry.patients.size()>=descendant_capacity)return false;
            try{
                if(registry.patients.size()==registry.patients.capacity()){
                    const auto growth=std::max<std::size_t>(1,registry.patients.capacity()*2);
                    registry.patients.reserve(std::min<std::size_t>(descendant_capacity,growth));
                }
            }catch(...){return false;}
            at=registry.patients.begin()+index;
        }
        Ledger fresh{};auto& target=existing?*at:fresh;
        unsigned total{};
        if(!wound_total(target,c.health,total))return false;
        auto staged=stage(target);unsigned hp=c.health;
        if(!admit_wound(staged,hp,c.id,event,w.tick,hit,raw,natural_row,0,rule)||
           hp!=hit.health_after||!reserve_commit(target,staged.count)||
           !publish({Kind::admitted,w.tick,staged.active[staged.count-1],{}}))return false;
        commit_reserved(target,staged);
        if(!existing)registry.patients.insert(at,std::move(fresh));
        return true;
    }
};
struct Ceiling {
    const Registry& registry;
    unsigned operator()(const Citizen& c) const noexcept {
        const auto at=find(registry,c.id);
        if(at==registry.patients.end()||at->pixel!=c.id)return 100;
        unsigned ceiling{};
        return healing_ceiling(*at,c.health,ceiling)?ceiling:0;
    }
};
// Run once after both hazard phases and lifecycle, before the next tick.
// Only patients are visited; stable identity survives population compaction.
inline bool finish(Registry& registry,World& w) noexcept {
    if(registry.service_fault)return false;
    for(std::size_t i=0;i<registry.patients.size();){
        auto& l=registry.patients[i];auto* c=patient(w,l.pixel);
        if(!c){
            for(std::size_t j=0;j<l.active.size();++j)
                if(!publish({Kind::death_closed,w.tick,l.active[j],{}}))return false;
            registry.patients.erase(registry.patients.begin()+i);continue;
        }
        unsigned total{};
        if(!wound_total(l,c->health,total))return false;
        for(std::size_t j=0;j<l.active.size();){
            const auto e=l.active[j];
            if(e.status!=EpisodeStatus::pending||e.due>w.tick){++j;continue;}
            const auto before=l.active.size();
            auto staged=stage(l);
            if(!commit_assessment(staged,*c,w.seed,e.event,w.tick,
                [&](const EpisodeAssessment& result) noexcept {
                    return publish({Kind::assessed,w.tick,result.next,result.result});
                }))return false;
            // Assessments can only shrink or preserve the active count.
            commit_reserved(l,staged);
            if(l.active.size()==before)++j;
        }
        ++i;
    }
    return true;
}
}
