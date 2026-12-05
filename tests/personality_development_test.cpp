#include "../core/personality_development.hpp"
#include <iostream>
#include <stdexcept>
namespace p=genesis::personality_policy;
namespace d=genesis::personality_development;
static void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
int main(){
    try{
        p::Traits start{};start.fill(50);
        d::State state{645,start,start,0,0};
        d::Exposure event{645,100,43200,1,d::Experience::wildlife_survival,70,true};
        for(unsigned kind=0;kind<unsigned(d::Experience::count);++kind){
            event.experience=static_cast<d::Experience>(kind);
            unsigned unchanged=0,up=0,down=0;
            for(unsigned roll=0;roll<100;++roll){
                auto copy=state;const auto r=d::advance(copy,event,roll);
                check(r.valid&&copy.last_sequence==1&&copy.inherited==start,"valid experience");
                check(r.applied_delta>=-3&&r.applied_delta<=3,"bounded change");
                unchanged+=r.applied_delta==0;up+=r.applied_delta>0;down+=r.applied_delta<0;
                unsigned changed=0;
                for(unsigned k=0;k<p::trait_count;++k)changed+=copy.developed[k]!=start[k];
                check(changed<=1&&copy.developed==r.after,"exact change");
                check(!d::advance(copy,event,roll).valid,"duplicate sequence");
            }
            check(unchanged==70&&up==15&&down==15,"exact d100 directions");
        }
        event.experience=d::Experience::wildlife_survival;
        for(unsigned significance=1;significance<=100;++significance){
            event.significance=significance;
            const int maximum=1+int((significance-1)*3/100);
            check(d::resolve(state,event,70).requested_delta==-1&&
                  d::resolve(state,event,79).requested_delta==-maximum&&
                  d::resolve(state,event,80).requested_delta==1&&
                  d::resolve(state,event,89).requested_delta==maximum,"dice magnitude bounds");
        }
        event.significance=100;
        for(unsigned tier=0;tier<3;++tier){
            event.impact=static_cast<d::Impact>(tier);
            const auto rules=d::policy(event.impact);
            unsigned unchanged=0,up=0,down=0,largest=0;
            for(unsigned roll=0;roll<100;++roll){
                const auto receipt=d::resolve(state,event,roll);
                check(receipt.valid,"valid impact tier");
                const auto n=receipt.applied_delta;
                unchanged+=n==0;up+=n>0;down+=n<0;
                largest=std::max(largest,unsigned(n<0?-n:n));
            }
            check(unchanged==rules.unchanged&&up==down&&largest==rules.cap,
                  "impact tier distribution and magnitude");
        }
        event.impact=static_cast<d::Impact>(99);
        check(!d::resolve(state,event,80).valid,"invalid impact tier");
        event.impact=d::Impact::personal;
        event.significance=70;
        auto cautious=state,bold=state;
        check(d::advance(cautious,event,79).applied_delta==-3,"caution");
        check(d::advance(bold,event,89).applied_delta==3,"boldness");
        check(cautious.developed[p::risk_tolerance]==47&&bold.developed[p::risk_tolerance]==53,
              "same experience distinct evolution");
        check(p::factor(p::Intent::hunt,cautious.developed)<p::factor(p::Intent::hunt,bold.developed),
              "developed trait affects future preferences");
        auto later=event;later.sequence=2;later.event_id=101;++later.tick;
        check(d::advance(cautious,later,89).valid&&cautious.developed==start,"later recovery");
        auto extreme=state;extreme.developed[p::risk_tolerance]=99;
        check(d::advance(extreme,event,89).applied_delta==1&&extreme.developed[p::risk_tolerance]==100,
              "upper clamp");
        extreme=state;extreme.developed[p::risk_tolerance]=0;
        check(d::advance(extreme,event,79).valid&&!extreme.developed[p::risk_tolerance],"lower clamp");
        auto invalid=event;invalid.pixel_id=646;
        check(!d::advance(state,invalid,89).valid,"wrong identity");
        invalid=event;invalid.verified_participation=false;
        check(!d::advance(state,invalid,89).valid,"unverified exposure");
        invalid=event;invalid.sequence=2;
        check(!d::advance(state,invalid,89).valid,"sequence gap");
        invalid=event;invalid.significance=101;
        check(!d::advance(state,invalid,89).valid,"invalid magnitude");
        check(!d::advance(state,event,100).valid,"invalid roll");
        check(state.last_sequence==0&&state.developed==start,"invalid inputs do not mutate");
        check(d::advance(state,event,0).valid,"no change still recorded");
        later.tick=event.tick-1;
        check(!d::advance(state,later,89).valid,"earlier tick rejected");
        std::cout<<"PASS life experience personality: all event types and d100 faces\n";
        return 0;
    }catch(const std::exception& error){
        std::cerr<<"FAIL personality development: "<<error.what()<<'\n';return 1;
    }
}
