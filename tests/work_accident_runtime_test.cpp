#define PG_LAB_WILDLIFE_FATALITY_EXPERIMENT
#define PG_LAB_SHARED_HAZARD_EXPERIMENT
#define PG_LAB_CAREER_TIME_EXPERIMENT
#define PG_LAB_WORK_ACCIDENT_EXPERIMENT
#include "../tools/lab_full_profile.hpp"
#include "../core/integrated_world.hpp"
#include "work_accident_recovery_cases.hpp"
#include <iostream>
#include <memory>
#include <stdexcept>
using namespace genesis;
static void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
struct Evidence {
    unsigned count{};work_accident::Receipt row{};
    static bool collect(void* self,const work_accident::Receipt& r) noexcept {
        auto& e=*static_cast<Evidence*>(self);++e.count;e.row=r;return true;
    }
};
#ifdef PG_LAB_COMBINED_HAZARD_EXPERIMENT
struct PredatorEvidence {
    unsigned count{};hazards::runtime::Receipt row{};
    static bool collect(void* self,const hazards::runtime::Receipt& r) noexcept {
        auto& e=*static_cast<PredatorEvidence*>(self);++e.count;e.row=r;return true;
    }
};
#endif
int main(){
    try{
        auto w=std::make_unique<World>();initialize(*w,42);
        auto knowledge=std::make_unique<discovery::State>();
        w->tick=20*ticks_per_year;w->descendant_count=2;w->next_citizen_id=5;
        for(unsigned i=0;i<2;++i){
            auto& c=w->descendants[i];c.id=3+i;c.birth_tick=1;c.parent1=1;c.parent2=2;
            c.x=10+i;c.y=10;c.personality.fill(50);c.health=i?83:50;
        }
        auto& c=w->descendants[0];
        construction::State sites{};storage::State reserve{};
        const auto tile=construction::location(c);
        sites.sites[construction::store].stage=construction::Stage::complete;
        sites.sites[construction::store].tile=tile;
        w->tiles[tile].food=50;reserve.target=10;reserve.refilling=true;
        auto* holder=discovery::insert_holder(*knowledge,c.id);
        check(holder!=nullptr,"holder");holder->community=0;
        knowledge->community_count=1;knowledge->communities[0].id=7;
        auto& tech=knowledge->communities[0].annual[discovery::food_storage];
        Evidence observed{};work_accident::sink=Evidence::collect;work_accident::context=&observed;
        bool fatality=false;
        {
            work_accident::Capture capture;
            check(!storage::deposit(*w,sites,reserve,c,knowledge.get()),"unqualified work rejected");
            check(work_accident::finish(*w,capture.pending(),nullptr,fatality)&&!observed.count,
                  "blocked work produces no exposure");
        }
        tech.level=1;
        // Find a deterministic actual failure, never force the live draw.
        bool found=false;
#ifdef PG_LAB_COMBINED_HAZARD_EXPERIMENT
        // A third adult occupies wilderness, separate from the paid worker.
        // Select real dice that kill both on the same tick, not forced rolls.
        w->descendant_count=3;w->next_citizen_id=6;
        auto& victim=w->descendants[2];victim.id=5;victim.birth_tick=1;
        victim.parent1=1;victim.parent2=2;victim.x=12;victim.y=10;
        victim.health=1;victim.personality.fill(50);
        c.hunger=25;w->descendants[1].hunger=25; // no unrelated healing
        auto wild=std::make_unique<wildlife::Wildlife>();
        auto& animal_tile=wild->tiles[std::size_t(victim.y)*width+victim.x];
        animal_tile.count[wildlife::bear]=64;
        for(unsigned seed=1;seed<4000000;++seed){
            w->seed=seed;
            const auto slot=(seed%hazards::runtime::slots+victim.id%hazards::runtime::slots+20+17)%hazards::runtime::slots;
            w->tick=20*ticks_per_year+(slot+1)*hazards::runtime::interval;
            if(work_accident::propose(*w,c,{w->tick,c.id,7,c.x,c.y}).after)continue;
            auto rng=hazards::runtime::event_rng(seed,victim.id,w->tick);
            const auto hit=hazards::runtime::resolve(victim,animal_tile,w->tick,
                w->tick*descendant_capacity+3,rng);
            if(hit.outcome==unsigned(hazards::Outcome::fatal)){found=true;break;}
        }
        check(found,"actual same-tick two-source fixture seed");
        PredatorEvidence encounter{};
        hazards::runtime::sink=PredatorEvidence::collect;hazards::runtime::context=&encounter;
        auto proof=std::make_unique<hazard_death::WildlifeFatalities>();
        check(hazards::runtime::Wilderness{*wild,nullptr}(*w,*proof,false)&&
              proof->matches(*w,2)&&encounter.count==1,"real wilderness fatality");
        check(update_mortality(*w,NoRecoveryBonus{},
                  [](const World&,const Citizen&) noexcept {return false;},false,nullptr,proof.get())&&
              w->archive_count==1&&w->archive[0].citizen.id==5&&
              w->archive[0].cause==DeathCause::wildlife&&w->descendant_count==2,
              "early wildlife archive before late work");
        hazards::runtime::sink=nullptr;hazards::runtime::context=nullptr;
        // Controlled fixture: restore paid-work eligibility after the early
        // mortality boundary; production eligibility remains unchanged.
        c.hunger=0;
#else
        for(unsigned seed=1;seed<100000;++seed){
            w->seed=seed;
            if(work_accident::propose(*w,c,{w->tick,c.id,7,c.x,c.y}).after==0){found=true;break;}
        }
        check(found,"actual fatal fixture seed");
#endif
        w->pregnancy_count=1;w->pregnancies[0]={3,4,w->tick+gestation_ticks};
        {
            work_accident::Capture capture;
            check(storage::deposit(*w,sites,reserve,c,knowledge.get())&&
                  w->tiles[tile].food==49&&c.career_time.ticks[3]==1,"paid deposit");
            check(!storage::deposit(*w,sites,reserve,c,knowledge.get()),"duplicate paid work rejected");
            check(work_accident::finish(*w,capture.pending(),nullptr,fatality)&&fatality,
                  "actual work accident commits through shared mortality");
        }
        check(observed.row.event==work_accident::event_id(w->tick),"actual work event identity");
#ifdef PG_LAB_COMBINED_HAZARD_EXPERIMENT
        check(observed.row.event>(w->tick+1)*descendant_capacity&&
              (observed.row.event&(UINT64_C(1)<<63)),"work and wilderness event namespaces disjoint");
#else
        check(observed.row.event==w->tick*descendant_capacity+1,"isolated event identity preserved");
#endif
        check(observed.count==1&&observed.row.work.role==7&&observed.row.roll==0&&
              observed.row.damage==50,"one real exposure");
#ifdef PG_LAB_COMBINED_HAZARD_EXPERIMENT
        check(w->archive_count==2&&w->archive[1].cause==DeathCause::wildlife&&
              w->archive[1].citizen.id==5&&w->archive[0].death_tick==w->archive[1].death_tick&&
              observed.row.event!=encounter.row.event,"two sources, one ordered archive");
#else
        check(w->archive_count==1,"isolated archive count");
#endif
        check(w->archive[0].cause==DeathCause::accident&&
              w->archive[0].citizen.career_time.ticks[3]==1&&
              w->descendant_count==1&&w->descendants[0].id==4&&w->descendants[0].health==83,
              "preserve paid work and no second healing or aging");
        check(!w->pregnancy_count&&w->lost_gestations==1&&w->tiles[tile].food==49,
              "lost gestation and completed resources reconcile");
        work_accident_recovery_cases::run(check);
        work_accident::sink=nullptr;work_accident::context=nullptr;
        std::cout<<"PASS actual work accident, shared archive and lifecycle conservation\n";return 0;
    }catch(const std::exception& e){work_accident::sink=nullptr;work_accident::context=nullptr;
#ifdef PG_LAB_COMBINED_HAZARD_EXPERIMENT
        hazards::runtime::sink=nullptr;hazards::runtime::context=nullptr;
#endif
        std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}
}
