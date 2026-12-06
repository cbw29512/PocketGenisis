#define PG_LAB_CAREER_TIME_EXPERIMENT
#include "../tools/lab_full_profile.hpp"
#include "../core/integrated_profile.hpp"
#include "../storage/lab_world_component.hpp"
#include "../core/lifecycle.hpp"
#include <iostream>
#include <stdexcept>
using namespace genesis;
namespace b=storage::lab_biology;
static void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
template<class F> static void rejects(F f,const char* why){
    try{f();}catch(const std::exception&){return;}
    throw std::runtime_error(why);
}
static void checksum(storage::Bytes& bytes){
    const auto end=bytes.size()-4;const auto crc=storage::crc32(bytes,end);
    for(unsigned i=0;i<4;++i)bytes[end+i]=static_cast<std::uint8_t>(crc>>(8*i));
}
int main(){
    try{
        auto owner=std::make_unique<World>();auto& w=*owner;initialize(w,42);
        auto zero=b::decode(b::encode(w),42,0);
        check(b::encode(*zero)==b::encode(w),"founder-only roundtrip");
        // Controlled valid fixture with real state in each optional Citizen
        // field; no artificial claim about natural simulation frequency.
        w.tick=30*ticks_per_year;w.next_citizen_id=6;
        w.descendant_count=2;w.archive_count=1;
        for(unsigned i=0;i<2;++i){
            auto& c=w.descendants[i];c=Citizen{};c.id=4+i;
            c.parent1=1;c.parent2=2;c.birth_tick=5*ticks_per_year;
            c.x=10;c.y=10;c.purpose=Purpose::gatherer;
        }
        auto& p=w.descendants[0];
        p.personality={11,22,33,44,55,66};
        p.endurance=31;p.perception=42;p.constitution=53;p.strength=64;p.intelligence=75;
        p.parental_aptitude={-5,-2,0,3,5};p.childhood_meals=1025;
        p.food_exposure=123;p.water_exposure=56;p.recovery_ticks=3;
        check(skills::award(p.skills,skills::Id::gathering,25000),"skill fixture");
        check(career::work_time::credit(p.career_time,4,w.tick-2),"paid farm tick");
        check(!career::work_time::credit(p.career_time,7,w.tick-2),"no double paid tick");
        check(career::work_time::credit(p.career_time,7,w.tick-1),"paid storage tick");
        p.skills[0].remainder=7;p.hunger=12;p.thirst=13;
        p.remembered={111,222};p.carried={w.tick+100,1,1};
        p.fatigue=18;p.rest_intent=1;p.reproductive_drive=67;
        p.farming_lessons=3;p.maintenance_learned=1;p.action=Action::rest;
        p.health=88;p.lifespan_years=77;p.birth_outcome=BirthOutcome::complicated;
        p.diseases[0]={0,12,43};p.diseases[1]={2,0,56};
        auto& dead=w.archive[0];dead.citizen.id=3;dead.citizen.parent1=1;dead.citizen.parent2=2;
        dead.citizen.birth_tick=1;dead.citizen.health=0;dead.citizen.thirst=100;
        dead.citizen.carried={w.tick+50,1,0};dead.citizen.skills=p.skills;
        dead.death_tick=w.tick-1;dead.cause=DeathCause::dehydration;
        check(career::work_time::credit(dead.citizen.career_time,6,w.tick-2),"archived paid tick");
        w.supplies={8,6,5,5,2,1,1};
        w.pregnancy_count=1;w.pregnancies[0]={4,5,w.tick+gestation_ticks};
        w.lost_gestations=2;w.tiles[0]={13,25,37,49};w.streams[research].next();
        check(b::valid(w),"complete nondefault fixture is valid");
        const auto bytes=b::encode(w);
        auto loaded=b::decode(bytes,w.seed,w.tick);
        check(b::encode(*loaded)==bytes,"exact biological roundtrip");
        const auto& q=loaded->descendants[0];
        check(q.career_time.ticks==p.career_time.ticks&&q.career_time.last_tick==p.career_time.last_tick&&
              loaded->archive[0].citizen.career_time.ticks==dead.citizen.career_time.ticks,"career time roundtrip through death archive");
        check(q.personality==p.personality&&q.endurance==31&&q.perception==42&&
              q.constitution==53&&q.strength==64&&q.intelligence==75&&
              q.parental_aptitude==p.parental_aptitude&&q.childhood_meals==1025&&
              q.food_exposure==123&&q.water_exposure==56&&q.recovery_ticks==3,
              "attributes and deprivation retained");
        check(q.skills[0].xp==25000&&q.skills[0].remainder==7&&q.remembered.food==111&&
              q.remembered.water==222&&q.carried.food_until==w.tick+100&&
              q.carried.food==1&&q.carried.water==1&&q.fatigue==18&&q.rest_intent==1&&
              q.reproductive_drive==67&&q.farming_lessons==3&&q.maintenance_learned==1&&
              q.diseases[1].illness==2&&q.diseases[0].immunity==12,
              "skills, supplies, drive and disease retained");
        check(loaded->archive[0].citizen.carried.food==1&&
              loaded->archive[0].citizen.skills[0].xp==25000&&
              loaded->archive[0].cause==DeathCause::dehydration&&loaded->next_citizen_id==6&&
              loaded->lost_gestations==2&&loaded->pregnancies[0].due_tick==w.tick+gestation_ticks,
              "historical records and pending pregnancy retained");
        check(loaded->tiles[0].stone==49&&loaded->tiles[0].food==13&&
              loaded->supplies.gathered_food==8&&loaded->supplies.shared_food==2,
              "physical stocks and ledger retained");
        for(unsigned i=0;i<stream_count;++i)
            check(w.streams[i].state==loaded->streams[i].state,"all RNG streams retained");
        rejects([&]{(void)b::decode(bytes,43,w.tick);},"foreign seed rejected");
        rejects([&]{(void)b::decode(bytes,42,w.tick+1);},"wrong clock rejected");
        auto bad=bytes;bad.back()^=1;
        rejects([&]{(void)b::decode(bad,42,w.tick);},"bad CRC rejected");
        bad=bytes;bad[4]=99;checksum(bad);
        rejects([&]{(void)b::decode(bad,42,w.tick);},"unknown schema rejected");
        bad=bytes;bad[12]^=1;checksum(bad);
        rejects([&]{(void)b::decode(bad,42,w.tick);},"capacity mismatch rejected");
        bad=bytes;bad.pop_back();
        rejects([&]{(void)b::decode(bad,42,w.tick);},"truncated bytes rejected");
        ++w.supplies.gathered_food;
        rejects([&]{(void)b::encode(w);},"unbalanced supplies rejected");
        --w.supplies.gathered_food;
        const auto saved=p.career_time;
        p.career_time.last_tick=w.tick+1;
        rejects([&]{(void)b::encode(w);},"future paid tick rejected");
        p.career_time=saved;
        // Run the actual pending gestation transaction in both worlds.
        // No regenerated map, fabricated new ID or additional RNG draw.
        w.tick=w.pregnancies[0].due_tick;loaded->tick=loaded->pregnancies[0].due_tick;
        update_lifecycle(w);update_lifecycle(*loaded);
        check(w.next_citizen_id==7&&loaded->next_citizen_id==7,"actual delivery resolved");
        check(b::encode(w)==b::encode(*loaded),"identical post-delivery state and history");
        std::cout<<"PASS full-lab biological component roundtrip bytes="<<bytes.size()<<'\n';
        return 0;
    }catch(const std::exception& ex){std::cerr<<"FAIL "<<ex.what()<<'\n';return 1;}
}
