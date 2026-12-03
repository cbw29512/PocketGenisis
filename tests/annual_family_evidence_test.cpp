#define PG_DISPOSABLE_SCALE_PROBE
#define PG_AGE_FERTILITY_LAB_PROBE
#define PG_ANNUAL_FAMILY_PROBE
#define PG_LAB_FAMILY_EVIDENCE
#include "../core/lifecycle.hpp"
#include "../tools/lab_family_evidence.hpp"
#include <iostream>
#include <memory>
#include <sstream>
#include <stdexcept>
using namespace genesis;
namespace a=annual_family;
static void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
struct Capture {
    a::RollEvidence event{};
    unsigned count{};
    static void collect(void* context,const a::RollEvidence& e) noexcept {
        auto& c=*static_cast<Capture*>(context);c.event=e;++c.count;
    }
};
int main(){
    try{
        auto w=std::make_unique<World>();
        auto twin=std::make_unique<World>();
        unsigned success=0,failure=0;
        for(std::uint64_t seed=0;seed<128;++seed){
            initialize(*w,seed);
            constexpr std::uint64_t year=61;
            w->tick=(year-1)*ticks_per_year+a::slot(seed,3,year)*600;
            w->descendant_count=2;w->next_citizen_id=5;
            for(unsigned i=0;i<2;++i){
                auto& c=w->descendants[i];c=Citizen{};c.id=3+i;
                c.parent1=1;c.parent2=2;c.birth_tick=w->tick-25*ticks_per_year;
                c.x=10;c.y=10;
            }
            *twin=*w;
            Capture capture{};
            a::roll_context=&capture;a::roll_sink=Capture::collect;
            attempt_conception(*w);
            a::roll_sink=nullptr;a::roll_context=nullptr;
            attempt_conception(*twin);
            const auto& e=capture.event;
            check(capture.count==1&&e.initiator==3&&e.partner==4&&!e.founder_bridge,
                  "one actual annual decision recorded");
            check(e.base_faces==250&&e.fertility_bps==10000&&e.winning_faces==250&&
                  e.total_faces==1000&&e.roll==a::roll(seed,3,year),"exact decision inputs");
            check(e.success==(e.roll<e.winning_faces)&&e.success==(w->pregnancy_count==1),
                  "evidence matches committed outcome");
            check(w->pregnancy_count==twin->pregnancy_count&&
                  w->streams[reproduction].state==twin->streams[reproduction].state,
                  "observer changes no simulation state or RNG");
            std::ostringstream row;lab::FamilyEvidence::write(row,e);
            check(row.str().find(",mortal_annual,250,10000,250,1000,")!=std::string::npos,
                  "CSV records actual thresholds");
            success+=e.success;failure+=!e.success;
        }
        check(success&&failure,"both outcomes observed");
        initialize(*w,42);w->tick=600;
        w->founders[0].x=10;w->founders[0].y=10;
        w->founders[1].x=11;w->founders[1].y=10;
        Capture bridge{};a::roll_context=&bridge;a::roll_sink=Capture::collect;
        attempt_conception(*w);
        a::roll_sink=nullptr;a::roll_context=nullptr;
        check(bridge.count==1&&bridge.event.founder_bridge&&bridge.event.total_faces==4&&
              bridge.event.winning_faces==1,"founder bridge separate actual die");
        std::cout<<"PASS annual conception evidence success="<<success<<" failure="<<failure<<'\n';
        return 0;
    }catch(const std::exception& ex){
        a::roll_sink=nullptr;a::roll_context=nullptr;
        std::cerr<<"FAIL "<<ex.what()<<'\n';return 1;
    }
}
