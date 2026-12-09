#pragma once
#include "../core/injury_episode_transaction.hpp"
#include <memory>

namespace work_accident_recovery_cases {
template<class Check> inline void run(const Check& check){
    using namespace genesis;
    auto w=std::make_unique<World>();initialize(*w,42);
    auto knowledge=std::make_unique<discovery::State>();
    w->tick=20*ticks_per_year;w->descendant_count=1;w->next_citizen_id=4;
    auto& c=w->descendants[0];c.id=3;c.birth_tick=1;c.parent1=1;c.parent2=2;
    c.x=10;c.y=10;c.health=100;c.personality.fill(50);
    construction::State sites{};storage::State reserve{};
    const auto tile=construction::location(c);
    sites.sites[construction::store].stage=construction::Stage::complete;
    sites.sites[construction::store].tile=tile;w->tiles[tile].food=50;
    reserve.target=10;reserve.refilling=true;
    auto* holder=discovery::insert_holder(*knowledge,c.id);
    check(holder!=nullptr,"recovery worker holder");
    holder->community=0;knowledge->community_count=1;knowledge->communities[0].id=7;
    knowledge->communities[0].annual[discovery::food_storage].level=1;
    bool found=false;
    for(unsigned seed=1;seed<100000;++seed){
        w->seed=seed;
        const auto r=work_accident::propose(*w,c,{w->tick,c.id,7,c.x,c.y});
        if(r.damage&&r.after){found=true;break;}
    }
    check(found,"deterministic nonfatal work fixture");
    const auto expected=work_accident::propose(*w,c,{w->tick,c.id,7,c.x,c.y});
    injury::WoundLedger<2> ledger{};injury::RecoveryRow row{};row.fill({20,500});
    unsigned admissions=0;
    const auto evidence=[&](const injury::RecoveryEpisode& e) noexcept {
        ++admissions;return e.severity==expected.severity();
    };
    const auto admit=[&](const World& world,const Citizen& patient,std::uint64_t id,
                         const injury::Receipt& hit,unsigned raw) noexcept {
        return injury::WoundAdmission<2,decltype(evidence)>{ledger,raw,0,1,row,evidence}
            (world,patient,id,hit);
    };
    bool fatality=false;
    work_accident::Capture capture;
    check(storage::deposit(*w,sites,reserve,c,knowledge.get())&&
          w->tiles[tile].food==49,"actual paid work before recovery");
    check(work_accident::finish(*w,capture.pending(),nullptr,fatality,admit)&&
          !fatality&&admissions==1&&ledger.count==1&&
          ledger.active[0].event==expected.event&&
          ledger.active[0].wound_points==expected.damage&&c.health==expected.after,
          "real work injury feeds wound ledger");
}
}
