#define PG_LAB_GENESIS_ORIGIN_EXPERIMENT
#define PG_LAB_OLD_AGE_THRESHOLD_EXPERIMENT
#include "../tools/lab_full_statistics.hpp"
#include "../core/genesis_cohort_transaction.hpp"
#include "../core/population_statistics.hpp"
#include "../tools/lab_hall.hpp"
#include <iostream>
#include <memory>
#include <stdexcept>

using namespace genesis;
namespace a=annual_family;
static void check(bool ok,const char* msg){if(!ok)throw std::runtime_error(msg);}
struct Evidence {unsigned draws{},fertility{};};
static void draw(void* ctx,const a::RollEvidence& e) noexcept {
    auto& seen=*static_cast<Evidence*>(ctx);
    ++seen.draws;seen.fertility=e.fertility_bps;
}
int main(){
    try{
        auto sim=std::make_unique<integrated::Simulation>();
        check(sim->create(1),"Genesis admission failed");
        auto w=std::make_unique<World>(sim->state().world);
        auto& first=w->descendants[0];auto& second=w->descendants[1];
        check(age_fertility::for_citizen(first,0)==8000&&
              age_fertility::for_citizen(first,7*ticks_per_year)==10000&&
              age_fertility::for_citizen(first,37*ticks_per_year)==0,"created adult fertility curve");
        // Actual selected mortality policy recognizes biological age for
        // created adults and never treats their creation as age zero.
        w->tick=26*ticks_per_year;
        check(!ExistingOldAge{}(*w,first),"created adult below old-age onset");
        w->tick=77*ticks_per_year; // biological age 95
        check(ExistingOldAge{}(*w,first)==
              (senescence::roll(w->seed,first.id,95)<500),"candidate policy bound to actual owner");
        check(natural_old_age(*w,first,{10,0})==
              (senescence::roll(w->seed,first.id,95)<250),"actual owner shifts risk with gain");
        w->tick=0;
        Citizen infant{};infant.id=23;infant.birth_tick=1;
        check(age_fertility::for_citizen(infant,1)==0&&
              age_fertility::for_citizen(infant,1+18*ticks_per_year)==8000,
              "ordinary biological age curve changed");
        PopulationStatistics statistics{};
        check(population_statistics(*w,statistics)&&statistics.oldest_living_ticks==18*ticks_per_year,
              "initial longevity statistic omitted initial age");
        lab::hall::Record record{};lab::hall::consider(record,first,600);
        check(record.age==18*ticks_per_year+600,"Hall age omitted initial age");
        // Controlled opportunity fixture; use actual generated adults and
        // a reachable land tile. Provide access, not a guaranteed conception.
        second.x=first.x;second.y=first.y;
        auto& stock=w->tiles[std::size_t(first.y)*width+first.x];
        stock.food=stock.water=100;
        first.reproductive_drive=second.reproductive_drive=50;
#ifdef PG_LAB_FAMILY_WINDOW_EXPERIMENT
        w->tick=a::window_start(w->seed,first.id,1)*a::interval;
#else
        w->tick=a::slot(w->seed,first.id,1)*a::interval;
#endif
        Evidence seen{};a::roll_context=&seen;a::roll_sink=draw;
        a::attempt(*w,[](const Citizen& c) noexcept {return c.id==3||c.id==4;},
                      [](const Citizen&,std::uint64_t) noexcept {return true;});
        a::roll_sink=nullptr;a::roll_context=nullptr;
        check(seen.draws>0&&seen.fertility==8000,
              "eligible created adult did not reach a real first-year conception roll");
        std::cout<<"PASS Genesis adults receive first-year conception opportunity and biological longevity\n";
        return 0;
    }catch(const std::exception& e){
        a::roll_sink=nullptr;a::roll_context=nullptr;
        std::cerr<<"FAIL Genesis fertility: "<<e.what()<<'\n';return 1;
    }
}
