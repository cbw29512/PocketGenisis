#include "natural_balance_mortality.hpp"
#include <cmath>
#include <iostream>
#include <stdexcept>
using namespace genesis::natural_balance_mortality;
static void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
int main(){
    try{
        for(unsigned a=1;a<200;++a)
            check(risk(a,80)>=risk(a-1,80),"monotonic natural risk");
        check(risk(80,90)<risk(80,80)&&risk(80,45)>risk(80,80),"technology shift");
        check(risk(200,80)<scale,"no forced maximum");
        // Positive conditional hazard forever: the modeled survival tail
        // converges to zero without prescribing a universal death birthday.
        for(unsigned median:{45u,80u,100u}){
            const auto plateau=risk(median+60,median);
            check(plateau>0&&plateau<scale,"nonzero terminal hazard");
            long double tail=1;
            for(unsigned year=0;year<100;++year)
                tail*=1.0L-static_cast<long double>(plateau)/scale;
            check(tail<1e-50L,"negligible survival across terminal tail");
        }
        check(!due(43,1,1,121,1,80,true)&&!due(43,2,1,121,1,80,true),"founders exempt");
        check(!due(43,3,1,122,10,80,true)&&!due(43,3,1,121,10,80,false),"birthday and alive gate");
        check(roll(43,3,80)==roll(43,3,80),"deterministic roll");
        long double s=1;
        for(unsigned a=1;a<=122;++a){
            s*=1.0L-static_cast<long double>(risk(a,80))/scale;
            if(a==80)check(std::abs(s-0.5L)<0.000001L,"median");
        }
        check(s>9.8e-10L&&s<1.0e-9L,"one in a billion tail");
        std::cout<<"PASS natural balance mortality candidate, survival to 122="<<s<<"\n";
        return 0;
    }catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<'\n';return 1;}
}
