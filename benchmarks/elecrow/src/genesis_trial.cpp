#include <Arduino.h>
#include <esp_heap_caps.h>
#include <esp_timer.h>
#include <memory>
#include <sstream>
#include <stdexcept>
#include "../persistent_view.hpp"
#include "../trial_engine.hpp"
#include "../../../tools/lab_hall.hpp"
#include "../../../core/admission_headroom.hpp"

namespace {
using namespace genesis;
constexpr std::uint64_t cadence=60;
std::unique_ptr<integrated::Simulation> sim;
// Match the previously working persistent observer: RGB control object
// lives in static internal memory; observer caches and world use PSRAM.
GenesisPanel trial_panel;
std::unique_ptr<observer::PersistentView> view;
std::unique_ptr<lab::identity::Registry> names;
observer::TickPacer pacer;
observer::Diagnostics diagnostics;
observer::PerformanceWindow performance;
std::uint64_t next_identity{},last_report{};
bool ready{},attempted{};
std::uint64_t now(){return static_cast<std::uint64_t>(esp_timer_get_time());}
void fail(const char* reason){
    ready=false;
    Serial.printf("TRIAL_STOP %s\n",reason);
    if(view)view->status(reason);
}
void report(){
    const auto& s=sim->state();
    Serial.printf("TRIAL tick=%llu population=%u deaths=%u psram=%u heap=%u stack=%u\n",
        (unsigned long long)s.world.tick,unsigned(s.world.descendant_count+2),
        unsigned(s.world.archive_count),unsigned(ESP.getFreePsram()),
        unsigned(ESP.getFreeHeap()),unsigned(uxTaskGetStackHighWaterMark(nullptr)));
    std::ostringstream out;
    lab::hall::snapshot(out,s.world,s.knowledge,*names);
    Serial.print("HALL_V1\n");Serial.print(out.str().c_str());
}
void start(){
    attempted=true;
    sim.reset(observer::trial::create(43));
    names=std::make_unique<lab::identity::Registry>(sim->state().world.seed);
    names->rebuild(sim->state().world);
    observer::trial_names=names.get();
    next_identity=sim->state().world.next_citizen_id;
    report();last_report=now();
    performance.arm(now(),0);
    pacer.arm(now(),view->ticks_per_second());
    view->update(sim->state(),true);ready=true;
}
}
void setup(){
    Serial.begin(115200);delay(3000);
    Serial.println("POCKET GENESIS RAM TRIAL; NO SD; NO OFFICIAL WORLD");
    try{
        if(!psramFound())throw std::runtime_error("PSRAM unavailable");
        heap_caps_malloc_extmem_enable(4096);
        view=std::make_unique<genesis::observer::PersistentView>(trial_panel);
        view->begin();
        view->status("RAM trial. USB N starts Year 0. Reboot loses progress.");
        Serial.println("TRIAL_READY type N to create fresh test world; D tests LCD colors");
    }catch(const std::exception& e){attempted=true;fail(e.what());}
}
void loop(){
    try{
        if(!attempted&&Serial.available()){
            const auto command=Serial.read();
            if(command=='N')start();
            else if(command=='D'&&view)view->test_colors();
        }
        if(ready){
            for(unsigned n=0;n<4&&pacer.due(now(),view->ticks_per_second());++n){
                const auto begin=now();
                if(!observer::trial::step(*sim,cadence))throw std::runtime_error("Simulation step rejected");
                performance.step(now()-begin);
                const auto& w=sim->state().world;
                if(w.next_citizen_id!=next_identity){
                    names->rebuild(w);next_identity=w.next_citizen_id;
                }
                const auto h=genesis::admission_headroom(w);
                if(!h.valid||!h.active_remaining||!h.history_remaining){
                    report();throw std::runtime_error("Trial capacity reached");
                }
            }
            if(performance.sample(now(),sim->state().world.tick,diagnostics)){
                diagnostics.free_heap=ESP.getFreeHeap();diagnostics.free_psram=ESP.getFreePsram();
                diagnostics.minimum_heap=ESP.getMinFreeHeap();
                diagnostics.stack_watermark=uxTaskGetStackHighWaterMark(nullptr);
                diagnostics.uptime_us=now();view->diagnostics(diagnostics);
            }
            if(now()-last_report>=60000000ULL){
                if(!observer::trial::audit(*sim))throw std::runtime_error("World audit failed");
                report();last_report=now();
            }
            view->update(sim->state());
            if(view->take_reset()){
                fail("RAM trial stopped. Reboot, then N to start again.");
                Serial.println("TRIAL_RESET_REQUESTED no SD accessed");
            }
        }
    }catch(const std::exception& e){fail(e.what());}
    delay(10);
}
