#include "ecology.hpp"
#include <iostream>
#include <memory>
#include <stdexcept>
using namespace genesis;

static void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
static void setup(World& w){
    initialize(w,42);w.tick=60;w.descendant_count=1;w.next_citizen_id=4;
    auto& c=w.descendants[0];c.id=3;c.parent1=1;c.parent2=2;c.birth_tick=1;
    c.health=1;c.diseases[0].illness=6;
}
int main(){
    try {
        auto w=std::make_unique<World>();setup(*w);
        auto& c=w->descendants[0];c.health=0;
        check(!update_mortality(*w)&&w->archive_count==0&&w->descendant_count==1,
              "unowned zero health rejected even with concurrent illness");
        DiseaseFatalities proof;
        setup(*w);
        advance_diseases(*w,false,&proof);
        check(proof.test(0)&&!c.health,"actual fatal damage records stable slot");
        check(update_mortality(*w,NoRecoveryBonus{},ExistingOldAge{},false,&proof),
              "verified fatal disease accepted");
        check(w->archive_count==1&&!w->descendant_count&&w->archive[0].cause==DeathCause::disease,
              "exactly one correctly attributed death");
        setup(*w);proof.reset();proof.set(0);
        check(!update_mortality(*w,NoRecoveryBonus{},ExistingOldAge{},false,&proof)
              &&w->archive_count==0&&c.health==1,"receipt cannot kill living Pixel");
        setup(*w);w->tick=61;
        advance_diseases(*w,false,&proof);
        check(proof.none(),"no disease pulse means no stale fatal proof");
        setup(*w);w->tick=59;Production p{};
        check(step_world(*w,p)&&w->archive_count==1&&w->archive[0].cause==DeathCause::disease,
              "ordered shared world tick routes fatal disease");
        std::cout<<"PASS: explicit fatal attribution, invalid source rejection and shared tick\n";
        return 0;
    }catch(const std::exception& error){
        std::cerr<<"FAIL: "<<error.what()<<'\n';return 1;
    }
}
