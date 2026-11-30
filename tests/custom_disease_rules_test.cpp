#include "ecology.hpp"
#include "custom_disease_reference.hpp"
#include <iostream>
#include <stdexcept>
using namespace genesis;
static void check(bool ok,const char* msg){if(!ok)throw std::runtime_error(msg);}
static void fixture(World& w){
    initialize(w,43);w.tick=60;
    w.founders[0].x=50;w.founders[0].y=30;
    w.founders[1].x=51;w.founders[1].y=30;
    w.founders[0].diseases[0].illness=6;
}
int main(){
    try{
        constexpr world_policy::Disease none{0,0},certain{0,10000},invalid{10002,0};
        static_assert(none.valid()&&certain.valid()&&!invalid.valid());
        static_assert(world_policy::Disease{}.introduction_chance()==5);
        static_assert(world_policy::Disease{}.contact_chance(1234)==1234);
        World w{};
        fixture(w);advance_diseases(w,none);
        check(!w.founders[1].diseases[0].illness&&w.founders[0].health==92,
              "zero transmission prevents new infection, not existing illness damage");
        fixture(w);advance_diseases(w,certain);
        check(w.founders[1].diseases[0].illness==6,"certainty infects eligible contact");
        fixture(w);w.founders[1].x=60;advance_diseases(w,certain);
        check(!w.founders[1].diseases[0].illness,"no contact, no transmission");
        fixture(w);w.founders[1].diseases[0].immunity=10;
        advance_diseases(w,certain);
        check(!w.founders[1].diseases[0].illness&&w.founders[1].diseases[0].immunity==9,
              "certainty does not bypass immunity");
        initialize(w,43);
        for(unsigned t=3600;t<=3600*100;t+=3600){
            w.tick=t;advance_diseases(w,none);
            check(!is_ill(w.founders[0])&&!is_ill(w.founders[1]),"no introduction under disease-free rules");
        }
        fixture(w);const auto rng=w.streams[disease_events].state;
        advance_diseases(w,invalid);
        check(w.streams[disease_events].state==rng&&w.founders[0].health==100,
              "invalid policy cannot mutate phase");
        World a{},b{};fixture(a);fixture(b);
        for(unsigned t=60;t<=7200;t+=60){
            a.tick=b.tick=t;reference_advance_diseases(a);advance_diseases(b,world_policy::Disease{});
            for(unsigned i=0;i<2;++i){
                check(a.founders[i].health==b.founders[i].health,"native health parity");
                for(unsigned k=0;k<disease_count;++k){
                    const auto& x=a.founders[i].diseases[k];const auto& y=b.founders[i].diseases[k];
                    check(x.illness==y.illness&&x.immunity==y.immunity,"native disease parity");
                }
            }
            check(a.streams[disease_events].state==b.streams[disease_events].state,"native RNG parity");
        }
        initialize(w,43);
        Production produced{};
        const auto tick=w.tick;
        check(!detail::step_world_observed(w,produced,valid_population,
              [](TickPhase) noexcept {},NoDiscretionaryWork{},NoReserveFood{},
              NoRecoveryBonus{},NaturalFoodRenewal{},invalid)&&w.tick==tick,
              "invalid policy refused before authoritative tick");
        check(detail::step_world_observed(w,produced,valid_population,
              [](TickPhase) noexcept {},NoDiscretionaryWork{},NoReserveFood{},
              NoRecoveryBonus{},NaturalFoodRenewal{},none)&&w.tick==tick+1,
              "custom policy enters shared tick");
        std::cout<<"PASS: experimental disease controls, exposure and immunity boundaries, native replay\n";
        return 0;
    }catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<'\n';return 1;}
}
