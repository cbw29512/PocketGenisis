#include "../core/local_conflict_gates.hpp"
#include <iostream>
#include <stdexcept>
#include <limits>
using namespace genesis::local_conflict::gates;
static void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
int main(){
    try{
        Context c{};c.eligible=true;
        check(joint_winning_pairs(thresholds(c))==1,"one in a million baseline");
        c.world_event={-5,-5};
        Receipt r{};
        check(evaluate(1,1,3,4,c,r)&&r.first==no_draw&&r.second==no_draw&&
              !r.escalated,"peace suppresses baseline without a draw");
        c.world_event={5,5};
        check(joint_winning_pairs(thresholds(c))==36,"war modifier");
        c.technology_bp={-50,-50};
        check(joint_winning_pairs(thresholds(c))==1,"opposite modifiers cancel");
        c.world_event={};c.technology_bp={5,5};
        check(joint_winning_pairs(thresholds(c))==1,"half-face benefit not rounded up");
        c.technology_bp={10,10};
        check(joint_winning_pairs(thresholds(c))==4,"two half-face contributions accumulate");
        c.technology_bp={-5,-5};
        check(joint_winning_pairs(thresholds(c))==0,"half-face reduction reaches zero at native boundary");
        c.technology_bp={};c.world_event={-5,-5};c.relationship={24,24};
        check(joint_winning_pairs(thresholds(c))==400,"hostility survives peaceful era");
        c.relationship={};c.world_event={};
        c.scarcity={999,999};
        check(evaluate(1,1,3,4,c,r)&&r.disputed&&r.escalated,"explicit certainty");
        c.technology_bp={0,-10000};
        check(evaluate(1,1,3,4,c,r)&&r.disputed&&!r.escalated&&r.second==no_draw,
              "zero escalation leaves disagreement possible");
        c.scarcity={};c.technology_bp={};c.personality={499,499};
        bool missed=false,disputed=false,fought=false;
        for(unsigned seed=1;seed<=1000;++seed){
            Receipt swapped{};
            check(evaluate(seed,123,3,4,c,r)&&evaluate(seed,123,4,3,c,swapped),
                  "valid encounter replay");
            check(r.first==swapped.first&&r.second==swapped.second&&
                  r.escalated==swapped.escalated,"pair order invariance");
            if(!r.disputed){missed=true;check(r.second==no_draw,"conditional second draw");}
            else if(!r.escalated)disputed=true;
            else fought=true;
        }
        check(missed&&disputed&&fought,"all gate outcomes observed");
        c.personality={std::numeric_limits<std::int32_t>::max(),
                       std::numeric_limits<std::int32_t>::min()};
        c.scarcity=c.personality;
        check(thresholds(c).dispute==1000&&thresholds(c).escalation==0,"wide clamp");
        c.eligible=false;
        check(evaluate(1,1,3,4,c,r)&&r.first==no_draw&&r.second==no_draw,
              "ineligible encounters have no dice");
        check(!evaluate(1,1,3,3,c,r),"self encounter rejected");
        std::cout<<"PASS contextual conflict gates and conditional dice\n";return 0;
    }catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}
}
