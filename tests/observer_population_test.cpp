#include "../benchmarks/elecrow/observer_population.hpp"
#include <iostream>
#include <memory>
#include <stdexcept>
using namespace genesis;
using namespace genesis::observer;
static void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
int main(){
    try{
        auto w=std::make_unique<World>();initialize(*w,42);
        auto p=population_stats(*w);
        check(p.founders==2&&!p.descendants&&!p.stages[3],"founders not mortal adults");
        check(death_pages(0)==1&&!death_at(*w,0,0),"empty archive");
        w->tick=9*ticks_per_year;
        w->descendant_count=2;
        w->descendants[0].id=3;w->descendants[0].birth_tick=w->tick-100;
        w->descendants[1].id=4;w->descendants[1].birth_tick=ticks_per_year;
        w->archive_count=7;w->lost_gestations=3;w->pregnancy_count=1;
        for(unsigned i=0;i<7;++i){
            w->archive[i].citizen.id=5+i;
            w->archive[i].cause=static_cast<DeathCause>(i<6?i+1:1);
        }
        // Record ages at death, not current ages. Fatal births are separate.
        w->archive[0].citizen.birth_tick=100;w->archive[0].death_tick=200;
        w->archive[1].citizen.birth_tick=100;w->archive[1].death_tick=200;
        w->archive[2].citizen.birth_tick=100;w->archive[2].death_tick=70*ticks_per_year+100;
        w->archive[3].citizen.birth_tick=100;w->archive[3].death_tick=100;
        w->archive[4].citizen.birth_tick=100;w->archive[4].death_tick=5*ticks_per_year+100;
        w->archive[5].citizen.birth_tick=100;w->archive[5].death_tick=25*ticks_per_year+100;
        w->archive[6].citizen.birth_tick=100;w->archive[6].death_tick=15*ticks_per_year+100;
        p=population_stats(*w);
        check(p.death_stages==std::array<unsigned,5>{2,1,1,1,1},"live-born death cohorts exclude fatal birth");
        check(p.infant_starvation==1&&p.infant_dehydration==1,"infant specific causes");
        check(p.founders==2&&p.descendants==2&&p.stages[0]==1&&p.stages[1]==1&&!p.stages[3],"mortal age stages");
        check(p.deaths==7&&p.causes[0]==2&&p.causes[1]==1&&p.causes[2]==1&&p.causes[3]==1&&p.causes[4]==1&&p.causes[5]==1,"all cause buckets");
        check(p.live_births==8&&p.fatal_births==1&&p.lost_gestations==3&&p.pregnancies==1,"distinct birth outcomes");
        check(death_pages(7)==2&&death_at(*w,0,0)->citizen.id==11&&death_at(*w,1,1)->citizen.id==5,"newest first");
        check(!death_at(*w,1,2)&&!death_at(*w,2,0)&&!death_at(*w,0,5),"bounded archive page");
        check(death_by_id(*w,5)==&w->archive[0]&&!death_by_id(*w,2)&&!death_by_id(*w,12),"stable death lookup");
        w->archive[7].citizen.id=12;++w->archive_count;
        check(death_by_id(*w,5)==&w->archive[0]&&death_at(*w,0,0)->citizen.id==12,"new death does not change selected identity");
        w->archive[0].cause=static_cast<DeathCause>(255);
        check(population_stats(*w).unknown==1&&cause_label(w->archive[0].cause)[0]=='U',"unknown cause explicit");
        std::cout<<"PASS founder demographics, birth accounting and death history projection\n";return 0;
    }catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}
}
