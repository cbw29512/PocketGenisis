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
    std::array<DiseaseRollEvidence,16> rolls{};
    std::size_t roll_size{};
    static void receive_roll(void* context,const DiseaseRollEvidence& r) noexcept {
        auto& c=*static_cast<Capture*>(context);
        if(c.roll_size==c.rolls.size()){c.overflow=true;return;}
        c.rolls[c.roll_size++]=r;
    }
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
        disease_roll_sink_context=&capture;disease_roll_sink=Capture::receive_roll;
        Rng expected_rng{observed.streams[disease_events].state};
        std::uint32_t expected_roll{};expected_rng.bounded(10000,expected_roll);
        advance_diseases(observed);
        disease_roll_sink=nullptr;disease_roll_sink_context=nullptr;
        disease_sink=nullptr;disease_sink_context=nullptr;
        advance_diseases(control);
        check(capture.roll_size==1&&capture.rolls[0].kind==DiseaseRollKind::contact_exposure&&
              capture.rolls[0].id==2&&capture.rolls[0].success&&capture.rolls[0].chance>0,
              "record actual contact threshold and result");
        check(capture.rolls[0].roll==expected_roll&&expected_roll<capture.rolls[0].chance,
              "actual draw recorded without extra RNG");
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
        // Find a deterministic stream with two failed introduction gates.
        std::uint64_t failed_seed=0;bool found=false;
        for(std::uint64_t seed=0;seed<100000;++seed){
            Rng rng{seed};std::uint32_t a{},b{};
            rng.bounded(10000,a);rng.bounded(10000,b);
            if(a>=5&&b>=5){failed_seed=seed;found=true;break;}
        }
        check(found,"missing failed introduction fixture");
        setup(observed);setup(control);capture=Capture{};
        for(auto* w:{&observed,&control}){
            w->tick=3600;w->founders[0].diseases[0].illness=0;
            w->descendants[0].health=100;
            w->streams[disease_events].state=failed_seed;
        }
        disease_roll_sink_context=&capture;disease_roll_sink=Capture::receive_roll;
        advance_diseases(observed,true);
        disease_roll_sink=nullptr;disease_roll_sink_context=nullptr;
        advance_diseases(control,true);
        check(capture.roll_size==disease_count&&!capture.overflow,"failed gates count as real draws");
        for(std::size_t k=0;k<disease_count;++k){
            const auto& roll=capture.rolls[k];
            check(roll.tick==3600&&roll.id==0&&roll.strain==k&&
                  roll.kind==DiseaseRollKind::introduction_gate&&roll.chance==5&&!roll.success&&roll.roll>=roll.chance&&roll.roll<10000,
                  "failed gate records exact effective odds");
        }
        check(!is_ill(observed.descendants[0])&&
              observed.streams[disease_events].state==control.streams[disease_events].state,
              "failed introduction observer does not change world or RNG");
        capture=Capture{};observed.descendant_count=0;
        disease_roll_sink_context=&capture;disease_roll_sink=Capture::receive_roll;
        advance_diseases(observed,true);
        disease_roll_sink=nullptr;disease_roll_sink_context=nullptr;
        check(capture.roll_size==0,"no environmental draw with only protected Watchers");
        // A successful introduction gate can select a protected Garden child.
        // The selection consumes its existing RNG draw, but no exposure roll.
        std::uint64_t gate_seed=0;found=false;
        for(std::uint64_t seed=0;seed<100000;++seed){
            Rng rng{seed};std::uint32_t gate{},selected{},exposure{},next_gate{};
            rng.bounded(10000,gate);rng.bounded(1,selected);
            rng.bounded(10000,exposure);rng.bounded(10000,next_gate);
            if(gate<5&&exposure>=2000&&next_gate>=5){gate_seed=seed;found=true;break;}
        }
        check(found,"missing successful gate fixture");
        auto configure_gate=[&](World& w,bool adult){
            setup(w);w.tick=adult?19*ticks_per_year:3600;
            for(auto& f:w.founders) for(auto& disease:f.diseases) disease={};
            auto& target=w.descendants[0];target.health=100;
            // Value initialization restores resistance=50; this fixture deliberately
            // uses zero resistance to exercise the exact 2000/10000 boundary.
            for(auto& disease:target.diseases) {disease={};disease.resistance=0;}
            w.streams[disease_events].state=gate_seed;
        };
        for(bool adult:{false,true}){
            configure_gate(observed,adult);configure_gate(control,adult);capture=Capture{};
            disease_roll_sink_context=&capture;disease_roll_sink=Capture::receive_roll;
            advance_diseases(observed,true);
            disease_roll_sink=nullptr;disease_roll_sink_context=nullptr;
            advance_diseases(control,true);
            check(capture.roll_size==3&&!capture.overflow,"gate, selection outcome and second strain gate");
            const auto& gate=capture.rolls[0];const auto& exposure=capture.rolls[1];
            check(gate.kind==DiseaseRollKind::introduction_gate&&gate.success&&
                  gate.skip==DiseaseSkipReason::none,"successful gate recorded");
            check(exposure.kind==DiseaseRollKind::introduction_exposure&&exposure.id==3&&!exposure.success,
                  "selected citizen exposure outcome");
            check(adult?(exposure.skip==DiseaseSkipReason::none&&exposure.chance==2000):
                  (exposure.skip==DiseaseSkipReason::protected_citizen&&exposure.chance==0&&exposure.roll==10000),
                  "failed real draw distinguished from protected target skip");
            check(!is_ill(observed.descendants[0])&&
                  observed.streams[disease_events].state==control.streams[disease_events].state,
                  "rejection observer preserves disease RNG and outcome");
            check(exposure.chance==(adult?exposure_risk(1,observed.descendants[0].diseases[0].resistance):0u),
                  "recorded odds match the actual fixture resistance");
        }
        std::cout<<"PASS: disease transition and roll evidence, locality and observer replay equivalence\n";
        return 0;
    }catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<'\n';return 1;}
}
