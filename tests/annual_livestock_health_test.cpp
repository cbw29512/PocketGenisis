#define PG_HOUSING_PROBE
#define PG_AGRICULTURE_PROBE
#define PG_IRRIGATION_PROBE
#define PG_MULTI_FIELD_PROBE
#define PG_CROP_LOSS_PROBE
#define PG_LIVESTOCK_PROBE
#define PG_ANNUAL_WORLD_EVENT_PROBE
#include "../core/livestock.hpp"
#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>
using namespace genesis;
namespace a=annual_world;
namespace h=livestock;
static void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
int main(){
    try{
        std::uint64_t seed=0;
        a::Event e{};
        for(;seed<1000000;++seed){
            e=a::schedule(seed,1);
            if(std::string(a::selected(e.roll).id)=="livestock_disease"&&e.tick<ticks_per_year/2&&
               std::string(a::selected(a::schedule(seed,2).roll).id)!="livestock_disease")break;
        }
        check(seed<1000000,"find actual event");
        auto w=std::make_unique<World>();
        initialize(*w,seed);
        construction::State sites{};
        auto& pen=sites.sites[construction::enclosure];
        pen.stage=construction::Stage::complete;
        const auto tick=(e.tick+599)/600*600;
        std::uint64_t normal=0,affected=0,recovered=0;
        for(unsigned i=0;i<1000;++i){
            pen.tile=static_cast<std::uint16_t>(i);
            for(unsigned phase=0;phase<3;++phase){
                h::State state{};
                state.groups[0].count=4;state.groups[0].captured=4;
                state.groups[1].count=4;state.groups[1].captured=4;
                auto& stock=w->tiles[i];stock.food=stock.water=100;
                w->tick=phase==0?tick:phase==1?tick:tick+ticks_per_year;
                w->seed=seed;
                if(phase==0){
                    w->seed=0;
                    while(a::rates_at(w->seed,w->tick).livestock_births!=100)++w->seed;
                }
                h::pulse(*w,sites,state);
                const auto births=state.groups[0].births+state.groups[1].births;
                check(h::valid(state)&&h::population(state)==8+births,"actual herd conservation");
                check(stock.food==92u-births&&stock.water==92u-births,"all recruits pay resources");
                if(!phase)normal+=births;
                else if(phase==1)affected+=births;
                else recovered+=births;
                h::pulse(*w,sites,state);
                check(state.groups[0].births+state.groups[1].births==births,"no duplicate pulse");
            }
        }
        check(normal==2000&&affected<normal&&affected>0&&recovered==normal,
              "lower births during pressure and baseline after expiration");
        w->seed=seed;w->tick=tick;pen.tile=0;
        h::State empty{};w->tiles[0].food=w->tiles[0].water=100;
        h::pulse(*w,sites,empty);check(!h::population(empty)&&h::valid(empty),"no spontaneous animals");
        h::State hungry{};hungry.groups[0].captured=hungry.groups[0].count=4;
        w->tiles[0].food=w->tiles[0].water=4;
        h::pulse(*w,sites,hungry);
        check(!hungry.groups[0].births&&h::population(hungry)==4&&h::valid(hungry),
              "no resource-free births");
        std::cout<<"PASS annual livestock health pressure and expiry\n";return 0;
    }catch(const std::exception& ex){std::cerr<<"FAIL "<<ex.what()<<'\n';return 1;}
}
