#include "../core/predator_encounter.hpp"
#include <iostream>
#include <stdexcept>
using namespace genesis::hazards;
static void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
int main(){
    try{
        Policy p{100,2000,20,100}; // fixture only, not historical calibration
        Exposure e{Predator::bear,1,true,false,false,100,100,100};
        auto r=resolve(e,p,{99,9999,0});
        check(r.outcome==Outcome::injured&&r.health_after==80&&r.survivor_milestone,"nonfatal attack milestone");
        check(resolve(e,p,{100,0,0}).outcome==Outcome::avoided,"attack roll boundary");
        r=resolve(e,p,{0,1999,9999});
        check(r.outcome==Outcome::escaped&&r.health_after==100&&r.survivor_milestone,"escape after actual attack");
        r=resolve(e,p,{0,2000,9999});
        check(r.outcome==Outcome::fatal&&!r.health_after&&!r.survivor_milestone,"fatal damage no award");
        e.immortal=true;r=resolve(e,p,{0,9999,9999});
        check(r.health_after==1&&!r.survivor_milestone,"immortal floor no mortal survival award");
        e.immortal=false;e.same_tile=false;
        check(resolve(e,p,{0,0,0}).outcome==Outcome::none,"nearby only no attack");
        e.same_tile=true;e.animals=0;
        check(resolve(e,p,{0,0,0}).outcome==Outcome::none,"no predator no attack");
        e.animals=1;e.protected_shelter=true;
        check(resolve(e,p,{0,0,0}).outcome==Outcome::none,"verified protection");
        e.protected_shelter=false;e.animals=5;e.vulnerability_pct=150;e.protection_pct=50;
        check(resolve(e,p,{9999,0,0}).attack_bp==150,"bounded weighted exposure");
        check(resolve(e,p,{10000,0,0}).outcome==Outcome::invalid,"invalid draw rejected");
        // Exhaustive roll sweep proves the configured attack weight, not a
        // claimed empirical encounter rate. Hold subsequent draws constant.
        e.animals=1;e.vulnerability_pct=100;e.protection_pct=100;
        unsigned attacks=0,avoided=0;
        for(unsigned i=0;i<10000;++i){
            r=resolve(e,p,{i,9999,0});
            attacks+=r.outcome==Outcome::injured;avoided+=r.outcome==Outcome::avoided;
        }
        check(attacks==100&&avoided==9900,"configured weighted frequency");
        std::cout<<"PASS predator exposure, escape, injury, fatality and milestone eligibility\n";
        return 0;
    }catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}
}
