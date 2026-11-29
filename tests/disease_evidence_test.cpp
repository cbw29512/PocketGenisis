#define PG_LAB_DISEASE_EVIDENCE
#include "ecology.hpp"
#include <array>
#include <iostream>
#include <stdexcept>
using namespace genesis;

struct Capture {
    std::array<DiseaseEvent,16> events{};
    std::size_t size{};
    bool overflow{};
    static void receive(void* context,const DiseaseEvent& e) noexcept {
        auto& c=*static_cast<Capture*>(context);
        if(c.size==c.events.size()){c.overflow=true;return;}
        c.events[c.size++]=e;
    }
};
static void check(bool ok,const char* message){
    if(!ok)throw std::runtime_error(message);
}
static void setup(World& w){
    initialize(w,42);w.tick=60;
    w.founders[0].x=50;w.founders[0].y=30;
    w.founders[1].x=51;w.founders[1].y=30;
    w.founders[0].diseases[0].illness=6;
    w.founders[1].diseases[0].resistance=0;
    w.descendant_count=1;w.next_citizen_id=4;
    auto& c=w.descendants[0];c.id=3;c.parent1=1;c.parent2=2;
    c.birth_tick=1;c.x=52;c.y=30;c.diseases[0].resistance=0;
    for(std::uint64_t seed=0;seed<100000;++seed){
        Rng r{seed};std::uint32_t roll{};r.bounded(10000,roll);
        if(roll<2000){w.streams[disease_events].state=seed;return;}
    }
    throw std::runtime_error("missing RNG fixture");
}
int main(){
    try{
        World observed{},control{};setup(observed);setup(control);
        Capture capture{};
        disease_sink_context=&capture;disease_sink=Capture::receive;
        advance_diseases(observed);
        disease_sink=nullptr;disease_sink_context=nullptr;
        advance_diseases(control);
        check(!capture.overflow&&capture.size==1,"one actual transmission event");
        const auto& e=capture.events[0];
        check(e.kind==DiseaseEventKind::transmission&&e.tick==60&&e.id==2&&
              e.strain==0&&e.contacts==1&&e.x==51,"exact transmission provenance");
        check(!observed.descendants[0].diseases[0].illness,"no same-pulse cascade");
        check(observed.streams[disease_events].state==control.streams[disease_events].state,
              "observer consumes no randomness");
        for(std::size_t i=0;i<3;++i){
            auto& a=disease_citizen(observed,i);auto& b=disease_citizen(control,i);
            check(a.health==b.health,"health unchanged by observer");
            for(std::size_t k=0;k<disease_count;++k)
                check(a.diseases[k].illness==b.diseases[k].illness&&
                      a.diseases[k].immunity==b.diseases[k].immunity,
                      "disease state unchanged by observer");
        }
        setup(observed);capture=Capture{};
        observed.founders[0].diseases[0].illness=1;
        observed.founders[1].diseases[0].immunity=1;
        auto& c=observed.descendants[0];c.health=1;c.diseases[1].illness=5;
        disease_sink_context=&capture;disease_sink=Capture::receive;
        advance_diseases(observed);
        disease_sink=nullptr;disease_sink_context=nullptr;
        check(!capture.overflow&&capture.size==3,"recovery, expiry and fatal transition");
        check(capture.events[0].kind==DiseaseEventKind::recovery&&
              capture.events[0].id==1,"record recovery");
        check(capture.events[1].kind==DiseaseEventKind::immunity_expired&&
              capture.events[1].id==2,"record expiry");
        check(capture.events[2].kind==DiseaseEventKind::fatal&&
              capture.events[2].id==3&&capture.events[2].health==0,"record actual fatal injury");
        std::cout<<"PASS: disease transition evidence, locality and observer replay equivalence\n";
        return 0;
    }catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<'\n';return 1;}
}
