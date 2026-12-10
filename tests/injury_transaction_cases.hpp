#pragma once
#include "../core/injury_episode_transaction.hpp"
#include "../core/hazard_fatality_owner.hpp"
#include <memory>

namespace injury_transaction_cases {
template<class Check> inline void run(const Check& check){
    using namespace genesis;
    using namespace genesis::injury;
    auto world=std::make_unique<World>();auto& w=*world;
    initialize(w,42);const auto start=20*ticks_per_year;w.tick=start;w.descendant_count=1;w.next_citizen_id=4;
    auto& c=w.descendants[0];c.id=3;c.birth_tick=1;c.parent1=1;c.parent2=2;
    c.x=10;c.y=10;c.health=100;
    auto proof=std::make_unique<hazard_death::HazardFatalities>();
    WoundLedger<3> ledger{};
    RecoveryRow row{};row.fill({20,500});
    bool permit=false;unsigned admissions=0;
    const auto reserve=[&](const RecoveryEpisode& e) noexcept {
        if(!permit||!valid_episode(e))return false;
        ++admissions;return true;
    };
    const WoundAdmission<3,decltype(reserve)> admit{ledger,305,0,1,row,reserve};
    check(!proof->apply(w,0,11,Source::wildlife,20,true,nullptr,admit)&&
          c.health==100&&!ledger.count&&!admissions,"actual hazard admission refusal");
    permit=true;
    founder_policy::Sanctuary eden{10,10,1,1};
    check(!proof->apply(w,0,11,Source::wildlife,20,true,&eden,admit)&&
          c.health==100&&!ledger.count&&!admissions,"Eden never admits a wound");
    check(proof->apply(w,0,11,Source::wildlife,20,true,nullptr,admit)&&
          c.health==80&&ledger.count==1&&admissions==1&&!proof->has(0),
          "actual nonfatal hazard creates one episode");
    check(!proof->apply(w,0,11,Source::wildlife,20,true,nullptr,admit)&&
          c.health==80&&admissions==1,"duplicate hazard cannot injure again");
    w.tick=start+1;
    check(!proof->apply(w,0,11,Source::wildlife,20,true,nullptr,admit)&&
          c.health==80,"active identity cannot be reused at later tick");
    unsigned ceiling{};
    check(healing_ceiling(ledger,c.health,ceiling)&&ceiling==80,"actual injury ceiling");
    const auto raw=assessment_face(w.seed,ledger.active[0]);
    const auto stream=w.streams[health_events].state;
    unsigned results=0;bool publish=false;
    const auto evidence=[&](const EpisodeAssessment& a) noexcept {
        if(!publish||a.next.assessment_roll!=raw)return false;
        ++results;return true;
    };
    check(!commit_assessment(ledger,c,w.seed,11,start+19,evidence)&&!results,"no early roll");
    check(!commit_assessment(ledger,c,w.seed,11,start+20,evidence)&&
          c.health==80&&ledger.active[0].status==EpisodeStatus::pending,
          "assessment evidence refusal is nonmutating");
    publish=true;
    check(commit_assessment(ledger,c,w.seed,11,start+20,evidence)&&results==1&&
          c.health==(raw<500?100:80)&&w.streams[health_events].state==stream,
          "scheduled actual assessment uses isolated deterministic face");
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    check(c.permanent_wound_points==(raw<500?0:20),
          "only an actual failed recovery permanently limits capabilities");
    auto healthy=c;healthy.permanent_wound_points=0;
    check(effective_score(c,80,start+20,Capability::strength)==
          effective_score(healthy,80,start+20,Capability::strength)*(raw<500?100:80)/100&&
          effective_score(c,80,start+20,Capability::intelligence)==
          effective_score(healthy,80,start+20,Capability::intelligence),
          "permanent injury modifies physical capability without changing intelligence");
#endif
    check(!commit_assessment(ledger,c,w.seed,11,start+21,evidence)&&results==1,
          "no assessment replay after commit");
}
}
