#define PG_LAB_PERSONALITY_DEVELOPMENT_EXPERIMENT
#define PG_LAB_PERSONALITY_PARENTHOOD_EXPERIMENT
#include "../tools/lab_full_profile.hpp"
#include "../core/integrated_profile.hpp"
#include "../core/lifecycle.hpp"
#include "../tools/lab_personality_parenthood_evidence.hpp"
#include "../storage/lab_world_component.hpp"
#include <iostream>
#include <stdexcept>
#include <cstdio>

using namespace genesis;
namespace d=personality_development;
namespace p=d::parenthood;
namespace b=storage::lab_biology;
static void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
struct Capture {
    p::Batch batch{};unsigned count{},calls{};bool allow{true};
    static bool collect(void* context,const p::Batch& batch,unsigned n) noexcept{
        auto& self=*static_cast<Capture*>(context);
        ++self.calls;self.batch=batch;self.count=n;return self.allow;
    }
};
static void choose_roll(Rng& stream,unsigned lo,unsigned hi){
    for(std::uint64_t seed=1;seed<10000;++seed){
        Rng trial{seed};std::uint32_t die{};
        if(trial.bounded(10000,die)&&die>=lo&&die<hi){stream.state=seed;return;}
    }
    throw std::runtime_error("no deterministic fixture roll");
}
int main(){
    try{
        check(d::event_roll(42,3,p::source_tag|5)==87&&
              d::event_roll(42,4,p::source_tag|5)==78,"shared independent replay dice vectors");
        auto owner=std::make_unique<World>();auto& w=*owner;
        initialize(w,42);
        Capture capture{};p::context=&capture;p::sink=Capture::collect;
        w.tick=1;deliver(w,w.founders[0],w.founders[1],true);
        w.tick=2;deliver(w,w.founders[0],w.founders[1],true);
        check(w.descendant_count==2&&!capture.calls&&!p::failed,"founders excluded");
        w.tick=25*ticks_per_year;
        auto& a=w.descendants[0];auto& c=w.descendants[1];
        a.purpose=c.purpose=Purpose::gatherer;
        a.personality.fill(50);a.birth_personality=a.personality;
        c.personality.fill(50);c.birth_personality=c.personality;
        a.health=c.health=100;a.hunger=a.thirst=c.hunger=c.thirst=0;
        choose_roll(w.streams[health_events],100,10000);
        choose_roll(w.streams[parental_health_events],100,10000);
        const auto child_id=w.next_citizen_id;
        const auto decisions_before=w.streams[decisions].state;
        deliver(w,a,c);
        check(capture.calls==1&&capture.count==2&&!p::failed,"one live delivery batch");
        check(w.descendant_count==3&&w.descendants[2].id==child_id,"actual child exists");
        for(unsigned i=0;i<2;++i){
            const auto& event=capture.batch[i];
            const auto& parent=w.descendants[i];
            check(event.valid&&event.source.pixel_id==parent.id&&
                  event.source.event_id==(p::source_tag|child_id)&&event.source.tick==w.tick&&
                  event.source.experience==d::Experience::parenthood&&
                  event.roll==d::event_roll(w.seed,parent.id,event.source.event_id),
                  "actual birth identity and exact event die");
            check(parent.personality==event.after&&parent.personality_sequence==1&&
                  parent.personality_tick==w.tick&&parent.birth_personality==event.before,
                  "actual parent state matches receipt");
        }
        check(lab::parenthood_audit::complete(w,child_id,capture.batch.data(),2),
              "complete actual birth receipts reconcile");
        check(!lab::parenthood_audit::complete(w,child_id,capture.batch.data(),1),
              "missing surviving parent receipt rejected");
        auto bad=capture.batch;bad[1]=bad[0];
        check(!lab::parenthood_audit::complete(w,child_id,bad.data(),2),
              "duplicate parent receipt rejected");
        bad=capture.batch;bad[0].roll=(bad[0].roll+1)%100;
        check(!lab::parenthood_audit::complete(w,child_id,bad.data(),2),
              "incorrect event die rejected");
        bad=capture.batch;bad[0].source.event_id^=1;
        check(!lab::parenthood_audit::complete(w,child_id,bad.data(),2),
              "wrong source birth rejected");
        bad=capture.batch;bad[0].after[0]=(bad[0].after[0]+1)%101;
        check(!lab::parenthood_audit::complete(w,child_id,bad.data(),2),
              "receipt disagrees with actual traits");
        check(!lab::parenthood_audit::complete(w,w.next_citizen_id,capture.batch.data(),2),
              "unexpected receipt on no-birth tick");
        check(w.streams[decisions].state==decisions_before,"no shared decision RNG consumption");
        const auto bytes=b::encode(w);
        auto restored=b::decode(bytes,w.seed,w.tick);
        check(b::encode(*restored)==bytes,"delivery trait changes persist");
        // Fatal child delivery does not count as a live-parenthood event.
        ++w.tick;choose_roll(w.streams[health_events],0,20);
        choose_roll(w.streams[parental_health_events],100,10000);
        deliver(w,a,c);
        check(capture.calls==1&&w.archive_count==1&&!p::failed,"fatal delivery excluded");
        check(lab::parenthood_audit::complete(w,w.next_citizen_id-1,nullptr,0),
              "fatal delivery does not require parenthood receipts");
        // Simulate a rejected evidence reservation. Neither parent's traits
        // may advance; enclosing run must reject the entire segment.
        ++w.tick;choose_roll(w.streams[health_events],100,10000);
        choose_roll(w.streams[parental_health_events],100,10000);
        capture.allow=false;const auto old_a=a.personality,old_c=c.personality;
        deliver(w,a,c);
        check(p::failed&&capture.calls==2&&a.personality==old_a&&c.personality==old_c&&
              a.personality_sequence==1&&c.personality_sequence==1,"failed batch is atomic for traits");
        p::sink=nullptr;p::context=nullptr;p::failed=false;
        std::cout<<"PASS actual parenthood personality, deterministic dice, persistence and evidence refusal\n";
        return 0;
    }catch(const std::exception& error){
        p::sink=nullptr;p::context=nullptr;
        std::cerr<<"FAIL parenthood personality: "<<error.what()<<'\n';return 1;
    }
}
