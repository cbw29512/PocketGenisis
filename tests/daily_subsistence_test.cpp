#define PG_AGE_NUTRITION_PROBE
#define PG_DAILY_SUBSISTENCE_PROBE
#include "../core/care.hpp"
#include <iostream>
#include <memory>
#include <stdexcept>
using namespace genesis;
static void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
int main(){
    try{
        using namespace daily_subsistence;
        for(auto id:{1u,2u,3u,999u}){
            for(unsigned rate:{2u,3u,4u}){
                unsigned sum=0;
                for(std::uint64_t t=0;t<period;++t)sum+=increment(rate,t,id);
                check(sum==annual_adult_points*rate,"exact four-year fractional demand");
            }
        }
        auto w=std::make_unique<World>();initialize(*w,42);
        auto& a=w->founders[0];
        auto& t=w->tiles[std::size_t(a.y)*width+a.x];
        t.food=t.water=2000;
        unsigned eaten=0,drunk=0;
        for(std::uint64_t tick=0;tick<ticks_per_year;++tick){
            accrue_needs(a,tick);
            // Test stock debits separately from action scheduling.
            if(a.hunger>=12){check(consume_resource(*w,a,a.x,a.y,false),"paid food");++eaten;}
            if(a.thirst>=12){check(consume_resource(*w,a,a.x,a.y,true),"paid water");++drunk;}
        }
        check(eaten==1095&&drunk==1095&&a.hunger==0&&a.thirst==0,"exact adult annual demand");
        check(t.food==905&&t.water==905,"actual stock conservation");
        t.food=0;a.hunger=12;
        check(!consume_resource(*w,a,a.x,a.y,false)&&a.hunger==12,"no free meal");
        Citizen child{};child.id=3;child.birth_tick=0;
        const auto rates=nutrition::demand(child,0);
        check(rates.food==2&&rates.water==3,"existing provisional age demand");
        std::cout<<"PASS daily adult demand, age ratios, paid portions and no free food\n";
        return 0;
    }catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}
}
