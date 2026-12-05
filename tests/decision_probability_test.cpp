#include "../core/decision_probability.hpp"
#include <iostream>
#include <stdexcept>

namespace d=genesis::decision_probability;
static void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
template<std::size_t N> static void exact(const d::Distribution<N>& distribution){
    check(distribution.valid,"invalid distribution");
    std::array<unsigned,N> actual{};
    for(unsigned roll=0;roll<100;++roll){
        std::size_t choice=N;
        check(d::select(distribution,roll,choice)&&choice<N,"unassigned face");
        ++actual[choice];
    }
    check(actual==distribution.count,"face weights differ from actual selection");
}
int main(){
    try{
        d::ChoiceWeights<4> w{{30,30,25,15},{100,100,100,100},{true,true,true,true}};
        const auto neutral=d::allocate(w);exact(neutral);
        for(unsigned trait=0;trait<=100;++trait){
            w.factor={d::trait_factor(trait,false),100,d::trait_factor(trait),d::trait_factor(trait)};
            const auto p=d::allocate(w);exact(p);
            for(auto count:p.count)check(count>0&&count<100,"personality forced or erased a choice");
        }
        w.factor={150,100,50,50};const auto cautious=d::allocate(w);
        w.factor={50,100,150,150};const auto bold=d::allocate(w);
        check(cautious.count[0]>bold.count[0]&&bold.count[3]>cautious.count[3],
              "personality fails to shift odds");
        w.eligible[3]=false;w.baseline[2]=0;
        const auto limited=d::allocate(w);exact(limited);
        check(!limited.count[2]&&!limited.count[3],"ineligible or zero baseline acquired faces");
        w.eligible={true,false,false,false};
        const auto single=d::allocate(w);exact(single);
        check(single.count[0]==100,"single eligible action");
        w.eligible.fill(false);check(!d::allocate(w).valid,"empty choice set admitted");
        w.eligible.fill(true);w.factor[0]=151;check(!d::allocate(w).valid,"invalid multiplier");
        w.factor[0]=100;w.baseline[0]=101;check(!d::allocate(w).valid,"invalid baseline");
        std::size_t result=0;
        check(!d::select(neutral,100,result)&&result==4,"invalid die");
        auto corrupt=neutral;corrupt.count[0]=101;
        check(!d::select(corrupt,0,result),"invalid face total");
        d::ChoiceWeights<100> many{};many.baseline.fill(1);many.factor.fill(100);many.eligible.fill(true);
        exact(d::allocate(many));
        std::cout<<"PASS d100 decision face conservation, bounded personality and eligibility\n";
        return 0;
    }catch(const std::exception& error){
        std::cerr<<"FAIL decision probability: "<<error.what()<<'\n';return 1;
    }
}
