#define PG_DISPOSABLE_SCALE_PROBE
#define PG_ANNUAL_SENESCENCE_PROBE
#define PG_LAB_PRIMITIVE_MORTALITY
#include "../core/mortality.hpp"
#include <cmath>
#include <iostream>
#include <memory>
#include <stdexcept>
using namespace genesis;
namespace m=natural_balance_mortality;
static void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
int main(){
    try{
        constexpr auto median=m::primitive_lab_median;
        long double survival=1;
        for(unsigned age=1;age<=median;++age)
            survival*=1.0L-static_cast<long double>(m::risk(age,median))/m::scale;
        // Reuse the existing calibrated shape; shifting it to a younger
        // age may omit an extremely small negative-age tail.
        check(std::abs(survival-0.5L)<0.00001L,"primitive biological median");
        auto w=std::make_unique<World>();initialize(*w,43);
        Citizen c{};c.birth_tick=1;
        unsigned reached45=0,reached60=0,reached70=0;
        ExistingOldAge actual{};
        constexpr unsigned sample=100000;
        for(std::uint64_t id=3;id<sample+3;++id){
            c.id=id;
            for(unsigned age=1;age<=70;++age){
                w->tick=c.birth_tick+age*ticks_per_year;
                const bool result=actual(*w,c);
                check(result==m::due(w->seed,id,c.birth_tick,w->tick,ticks_per_year,median,true),
                      "actual policy matches shared Garden birthday law");
                if(result)break;
                if(age==45)++reached45;
                if(age==60)++reached60;
                if(age==70)++reached70;
            }
        }
        check(reached45>49000&&reached45<51000,"empirical primitive median");
        check(reached60>1200&&reached60<2100&&reached70<40,"rare primitive elders");
        check(!actual(*w,w->founders[0])&&!actual(*w,w->founders[1]),"Watchers exempt");
        c.id=3;w->tick=c.birth_tick+median*ticks_per_year+1;
        check(!actual(*w,c),"no daily re-roll");
        // Actual mortality transaction and archived cause, with unchanged RNG.
        std::uint64_t dead=3;
        while(m::roll(w->seed,dead,median)>=m::risk(median,median))++dead;
        c.id=dead;c.lifespan_years=80;
        w->tick=c.birth_tick+median*ticks_per_year;
        w->descendants[0]=c;w->descendant_count=1;
        const auto streams=w->streams;
        update_mortality(*w);
        check(w->archive_count==1&&!w->descendant_count&&
              w->archive[0].cause==DeathCause::old_age&&w->archive[0].citizen.id==dead,
              "actual archive of primitive age death");
        for(unsigned i=0;i<stream_count;++i)
            check(w->streams[i].state==streams[i].state,"no shared RNG consumption");
        // Synthetic effect magnitudes test direction and cancellation only;
        // they are not technology or pollution calibration values.
        constexpr m::LongevityEffects benefit{20,0},harm{0,10},offset{20,20};
        check(m::effective_median()==median&&m::effective_median(benefit)==65&&
              m::effective_median(harm)==35&&m::effective_median(offset)==median,
              "causal longevity inputs and cancellation");
        check(m::effective_median({0,100})==1&&
              m::effective_median({std::numeric_limits<unsigned>::max(),0})==
                  std::numeric_limits<unsigned>::max(),"median arithmetic bounds");
        // Identical seed, Pixel and birthday: benefit cannot add a fatality;
        // harmful exposure cannot prevent one. Exercise real mortality owner.
        w->tick=c.birth_tick+median*ticks_per_year;
        c.health=100;c.hunger=c.thirst=0;
        for(std::uint64_t id=3;id<10003;++id){
            c.id=id;
            const bool baseline=actual(*w,c);
            check((!natural_old_age(*w,c,benefit)||baseline)&&
                  (!baseline||natural_old_age(*w,c,harm))&&
                  natural_old_age(*w,c,offset)==baseline,"matched birthday ordering");
        }
        std::uint64_t protected_id=3;
        c.id=protected_id;
        while(!actual(*w,c)||natural_old_age(*w,c,benefit))c.id=++protected_id;
        w->archive_count=0;w->descendant_count=1;w->descendants[0]=c;
        const auto treated=[&](const World& world,const Citizen& actor) noexcept {
            return natural_old_age(world,actor,benefit);
        };
        check(update_mortality(*w,NoRecoveryBonus{},treated)&&w->descendant_count==1&&
              !w->archive_count,"actual mortality uses supplied individual benefit");
        check(m::risk(80,80)<m::risk(80,median)&&m::risk(200,median)<m::scale,
              "future longevity shift and no hard maximum");
        std::cout<<"PASS primitive mortality policy cohort age45="<<reached45
                 <<" age60="<<reached60<<" age70="<<reached70<<'\n';return 0;
    }catch(const std::exception& ex){std::cerr<<"FAIL "<<ex.what()<<'\n';return 1;}
}
