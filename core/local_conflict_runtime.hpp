#pragma once
#if !defined(PG_LAB_SHARED_HAZARD_EXPERIMENT) || !defined(PG_LAB_WILDLIFE_FATALITY_EXPERIMENT) || !defined(PG_GARDEN_SANCTUARY_PROBE) || !defined(PG_LAB_GENESIS_ORIGIN_EXPERIMENT)
#error "Conflict runtime requires isolated full Genesis shared hazard profile"
#endif
#ifdef PG_LAB_COMBINED_CONFLICT_EXPERIMENT
#if !defined(PG_LAB_COMBINED_HAZARD_EXPERIMENT) || !defined(PG_LAB_PREDATOR_RUNTIME_EXPERIMENT) || !defined(PG_LAB_WORK_ACCIDENT_EXPERIMENT)
#error "Combined conflict requires both existing hazard sources"
#endif
#elif defined(PG_LAB_WORK_ACCIDENT_EXPERIMENT) || defined(PG_LAB_PREDATOR_RUNTIME_EXPERIMENT)
#error "Combined conflict must be selected explicitly"
#endif
#if !defined(PG_CONFLICT_GATE_FACES) || !defined(PG_CONFLICT_ESCALATION_FACES) || !defined(PG_CONFLICT_MAX_DAMAGE)
#error "Explicit experimental conflict coefficients required"
#endif
#include "local_conflict_execution.hpp"
#include "local_conflict_observation.hpp"
#include "land_movement.hpp"
#include <memory>
#include <stdexcept>

namespace genesis::local_conflict::runtime {
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
inline constexpr unsigned version=3;
#else
inline constexpr unsigned version=1;
#endif
inline constexpr std::uint64_t interval=observation::interval;
inline constexpr PhysicalPolicy rules{{PG_CONFLICT_GATE_FACES,{30,30,30}},
    PG_CONFLICT_ESCALATION_FACES,PG_CONFLICT_MAX_DAMAGE};
static_assert(rules.decisions.winning_faces>0&&rules.decisions.winning_faces<faces);
static_assert(rules.escalation_faces>0&&rules.escalation_faces<faces);
static_assert(rules.maximum_damage>0&&rules.maximum_damage<=100);
inline constexpr std::uint64_t identity_parameters[]={version,interval,
    domain,response_domain,pair_domain,1,
    rules.decisions.winning_faces,rules.escalation_faces,rules.maximum_damage,30,30,30
#ifdef PG_LAB_COMBINED_CONFLICT_EXPERIMENT
    ,event_namespace,event_payload_max
#endif
};
using Sink=bool(*)(void*,const EncounterReceipt*,std::size_t) noexcept;
class Binding;
inline Binding* active=nullptr;
// Segment owner allocates scratch once. Tick remains allocation-free.
class Binding {
    std::unique_ptr<Phase> phase_=std::make_unique<Phase>();
    observation::Pulse pulse_{};
    void* context_;
    Sink sink_;
public:
    Binding(void* context,Sink sink):context_(context),sink_(sink){
        if(active||observation::active||!context||!sink)throw std::runtime_error("invalid conflict evidence binding");
        active=this;observation::active=&pulse_;
    }
    Binding(const Binding&)=delete;
    Binding& operator=(const Binding&)=delete;
    ~Binding(){observation::active=nullptr;active=nullptr;}
    observation::Pulse& pulse() noexcept{return pulse_;}
    Phase& phase() noexcept{return *phase_;}
    bool reserve(const EncounterReceipt* r,std::size_t n) const noexcept{
        return sink_(context_,r,n);
    }
};
// Remaining idle adults after survival and work. Reachable alternate
// natural stock excludes confrontation. Unified profile handles both
// resource kinds through the same disjoint-pair scheduler.
inline std::array<bool,count> available(const World& w,Pair p,std::uint64_t id) noexcept {
    const auto* c=live_citizen(w,id);
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    if(!c||unsigned(p.resource)>unsigned(Resource::water))return {};
#else
    if(!c||p.resource!=Resource::water)return {};
#endif
    constexpr int dx[]={-1,1,0,0},dy[]={0,0,-1,1};
    bool exit=false;
    for(unsigned i=0;i<4;++i){
        const int x=int(c->x)+dx[i],y=int(c->y)+dy[i];
        exit|=land_walkable(w,x,y)&&sanctuary_step_allowed(w,c->x,c->y,x,y);
    }
    const bool alternate=find_resource(w,*c,p.resource==Resource::water).found;
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    return {exit,exit,!alternate};
#else
    return {exit,true,!alternate};
#endif
}
template<class Admit=hazard_death::NoRawWoundAdmission>
inline bool finish(World& w,const founder_policy::Sanctuary* sanctuary,bool& fatalities,
                   const Admit& admit={}) noexcept {
    fatalities=false;
    if(!w.tick||w.tick%interval)return true;
    if(!active||!sanctuary||!founder_policy::valid(*sanctuary))return false;
    // Enforce the same directed Eden boundary even when invoked by a
    // dedicated host fixture or another qualified late-phase caller.
    const SanctuaryMovementScope boundary{w,sanctuary};
    auto& pulse=active->pulse();
    if(pulse.tick&&pulse.tick!=w.tick)return false;
    if(!execute_phase(w,active->phase(),rules,sanctuary,available,
        [](const EncounterReceipt* r,std::size_t n) noexcept{return active->reserve(r,n);},
        fatalities,
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
        false,
#else
        true,
#endif
        admit))return false;
    // Standalone consequence fixtures may omit the earlier survival phase;
    // the real segment evidence owner requires both observations.
    if(pulse.tick){
        pulse.late_pairs=active->phase().size;
        for(std::size_t i=0;i<pulse.late_pairs;++i)
            pulse.late_claimants+=active->phase().receipts[i].pair.claimant_count;
        pulse.completed=true;
    }
    return true;
}
}
