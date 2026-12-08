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
template<unsigned Faces,std::size_t N>
static void exact_table(const std::array<unsigned,N>& weights){
    std::array<unsigned,N> observed{};
    std::size_t selected=N;
    for(unsigned roll=0;roll<Faces;++roll){
        check(genesis::probability::select_face<Faces>(weights,roll,selected)&&
              selected<N,"unassigned generic table face");
        ++observed[selected];
    }
    check(observed==weights,"generic face conservation");
    check(!genesis::probability::select_face<Faces>(weights,Faces,selected)&&selected==N,
          "out-of-range generic die");
    auto invalid=weights;invalid[0]=Faces+1;
    check(!genesis::probability::select_face<Faces>(invalid,0,selected)&&selected==N,
          "invalid table rejected before lookup");
}
int main(){
    try{
        // D1000 hazard gate -> D100 category -> D10 severity. Conditional
        // rows are independent allocations, not additional hazard chances.
        exact_table<1000>(std::array<unsigned,2>{995,5});
        exact_table<100>(std::array<unsigned,4>{40,30,0,30});
        exact_table<10>(std::array<unsigned,10>{1,1,1,1,1,1,1,1,1,1});
        std::size_t gate=2,category=4,severity=10;
        check(genesis::probability::select_face<1000>(std::array<unsigned,2>{995,5},997,gate)&&gate==1&&
              genesis::probability::select_face<100>(std::array<unsigned,4>{40,30,0,30},65,category)&&category==1&&
              genesis::probability::select_face<10>(std::array<unsigned,10>{1,1,1,1,1,1,1,1,1,1},6,severity)&&severity==6,
              "conditional table path, severity face 7");
        // Empty eligible mass must be handled by the owner, never rerolled.
        check(!genesis::probability::select_face<10>(std::array<unsigned,2>{0,0},0,gate),
              "empty table rejected");
        // Variable tickets are deliberately not rounded to a D100/D1000.
        const std::array<std::uint16_t,5> tickets{{17,0,2,1000,3}};
        std::array<unsigned,5> observed{};
        for(unsigned roll=0;roll<1022;++roll){
            std::size_t chosen{};
            check(genesis::probability::select_ticket(tickets,1022,roll,chosen)&&chosen<5,
                  "variable ticket selection");
            ++observed[chosen];
        }
        check(observed==std::array<unsigned,5>{17,0,2,1000,3},"exact variable weights");
        std::size_t invalid_ticket{};
        check(!genesis::probability::select_ticket(tickets,1021,0,invalid_ticket)&&invalid_ticket==5,
              "invalid suffix cannot publish an earlier choice");
        check(!genesis::probability::select_ticket(tickets,1023,0,invalid_ticket)&&invalid_ticket==5,
              "incomplete ticket range rejected");
        check(!genesis::probability::select_ticket(tickets,0,0,invalid_ticket),
              "zero ticket range rejected");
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
