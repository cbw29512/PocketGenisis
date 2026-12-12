#define PG_LAB_WILDLIFE_FATALITY_EXPERIMENT
#define PG_LAB_SHARED_HAZARD_EXPERIMENT
#include "../tools/lab_full_profile.hpp"
#include "../storage/lab_full_archive_checkpoint.hpp"
#include "../storage/lab_full_history_index.hpp"
#include "../core/late_hazard_mortality.hpp"
#include "injury_transaction_cases.hpp"
#include "../tools/lab_full_statistics_population.hpp"
#include <filesystem>
#include <iostream>
#include <memory>
#include <stdexcept>
using namespace genesis;
static void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
struct Directory {
    std::string path="/tmp/pg-hazard-history-XXXXXX";
    Directory(){if(!::mkdtemp(path.data()))throw std::runtime_error("mkdtemp failed");}
    ~Directory(){std::error_code error;std::filesystem::remove_all(path,error);}
};
static void late_hazard_fixture(){
    auto world=std::make_unique<World>();auto& w=*world;
    initialize(w,42);w.tick=20*ticks_per_year;
    w.descendant_count=3;w.next_citizen_id=7;
    for(unsigned i=0;i<3;++i){
        auto& c=w.descendants[i];c.id=i+3;c.birth_tick=1;c.parent1=1;c.parent2=2;
        c.x=10+i;c.y=10;c.health=50;c.lifespan_years=70;
    }
    // A prior lifecycle death at the same tick must remain ordered with
    // the later, explicitly attributed death from a different source.
    auto earlier=w.descendants[0];earlier.id=6;earlier.health=0;
    archive_death(w,earlier,DeathCause::starvation);
    w.descendants[1].hunger=100; // No second deprivation pass.
    w.descendants[2].lifespan_years=1; // No second aging pass.
    w.pregnancy_count=1;w.pregnancies[0]={3,4,w.tick+gestation_ticks};
    auto proof=std::make_unique<hazard_death::HazardFatalities>();
    check(proof->apply(w,0,11,injury::Source::violence,50,true,nullptr),
          "admitted late violence fixture");
    check(hazard_death::finalize_late(w,*proof),"shared late mortality");
    check(w.archive_count==2&&w.archive[0].citizen.id==3&&
          w.archive[0].cause==DeathCause::violence&&w.archive[1].citizen.id==6,
          "late death is attributed and ordered");
    check(w.descendant_count==2&&w.descendants[0].id==4&&w.descendants[0].health==50&&
          w.descendants[1].id==5&&w.descendants[1].health==50,
          "no second deprivation, aging or recovery");
    check(!w.pregnancy_count&&w.lost_gestations==1,"cancel only lost gestation");
}
int main(){
    try{
        late_hazard_fixture();
        injury_transaction_cases::run(check);
        auto sim=std::make_unique<integrated::State>();auto& w=sim->world;
        initialize(w,42);w.tick=20*ticks_per_year;w.descendant_count=5;w.next_citizen_id=8;
        for(unsigned i=0;i<5;++i){
            auto& c=w.descendants[i];c.id=i+3;c.birth_tick=1;c.parent1=1;c.parent2=2;
            c.x=10+i;c.y=10;c.health=10;c.lifespan_years=70;
        }
        auto proof=std::make_unique<hazard_death::HazardFatalities>();
        constexpr injury::Source sources[]={injury::Source::wildlife,injury::Source::accident,
            injury::Source::violence,injury::Source::warfare,injury::Source::disaster};
        check(!proof->apply(w,0,1,injury::Source::disease,100,false,nullptr),
              "disease must use its own existing proof");
        founder_policy::Sanctuary eden{11,10,1,1};
        check(!proof->apply(w,1,2,injury::Source::accident,100,false,&eden),
              "accidents respect Eden");
        check(proof->apply(w,1,3,injury::Source::accident,3,false,nullptr)&&
              w.descendants[1].health==7&&!proof->has(1),"same nonfatal injury owner");
        for(unsigned i=0;i<5;++i){
            check(proof->apply(w,i,10+i,sources[i],100,false,nullptr)&&
                  proof->matches(w,i),"one verified fatality per actual target");
            check(!proof->apply(w,i,20+i,injury::Source::disaster,100,false,nullptr),
                  "second cause cannot overwrite first");
        }
        check(update_mortality(w,NoRecoveryBonus{},ExistingOldAge{},false,nullptr,proof.get())&&
              !w.descendant_count&&w.archive_count==5,"single mortality owner archives all five");
        namespace hist=storage::lab_full_history;
        namespace checkpoint=storage::lab_full_archive_checkpoint;
        static_assert(death_cause_count==11&&checkpoint::version==5);
        const auto profile=checkpoint::profile_identity();
        hist::Segment segment{profile,w.seed,0,{}};
        for(unsigned i=0;i<5;++i){
            check(unsigned(w.archive[i].cause)==i+7,"source cause preserved");
            segment.records.push_back(w.archive[i]);
        }
        const auto encoded=hist::encode(segment);
        check(hist::encode(hist::decode(encoded,profile))==encoded,"archive roundtrip");
        Directory directory;
        auto index=hist::DiskIndex::load(directory.path,w.seed,0,w.next_citizen_id,profile);
        hist::publish_segment(directory.path,segment);index.append(segment);
        for(unsigned i=6;i<11;++i)check(index.causes()[i]==1,"external archive distinct causes");
        lab::full_engine::YearRow resident{};
        lab::full_engine::capture_population(*sim,resident);
        w.archive_count=0;
        lab::full_engine::YearRow external{};
        const lab::full_engine::HistorySummary summary{index.count(),index.causes()};
        lab::full_engine::capture_population(*sim,external,&summary);
        for(const auto* row:{&resident,&external})
            check(row->deaths==5&&row->wildlife_deaths==1&&row->accident_deaths==1&&
                  row->violence_deaths==1&&row->warfare_deaths==1&&row->disaster_deaths==1&&
                  !row->disease,"cause totals survive archive externalization");
        std::cout<<"PASS shared fatality sources, protected targets, disk archive and counts\n";
        return 0;
    }catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}
}
