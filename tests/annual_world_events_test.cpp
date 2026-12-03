#define PG_HOUSING_PROBE
#define PG_AGRICULTURE_PROBE
#define PG_IRRIGATION_PROBE
#define PG_MULTI_FIELD_PROBE
#define PG_CROP_LOSS_PROBE
#define PG_LIVESTOCK_PROBE
#define PG_ANNUAL_WORLD_EVENT_PROBE
#include "../core/terrain_renewal.hpp"
#include "../core/exceptional_fall.hpp"
#include <memory>
#include <iostream>
#include <stdexcept>
#include <set>
#include <string>
using namespace genesis;
namespace a=annual_world;
static void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
static std::uint64_t seed_for(a::Kind kind){
    for(std::uint64_t seed=0;seed<1000000;++seed)
        if(a::schedule(seed,1).kind==kind)return seed;
    throw std::runtime_error("no event fixture");
}
int main(){
    try{
        auto w=std::make_unique<World>();
        for(auto kind:{a::Kind::normal,a::Kind::sky_display,a::Kind::mild,
                       a::Kind::harsh,a::Kind::fragment,a::Kind::damaging_fall}){
            initialize(*w,seed_for(kind));
            const auto e=a::schedule(w->seed,1);
            check(a::valid(e)&&e.tick>0&&e.tick<=ticks_per_year,"valid random date");
            exceptional::State state{};exceptional::Event fall{};
            const auto before=w->tiles;const auto rng=w->streams;
            for(std::uint64_t tick=1;tick<=e.tick;++tick){
                w->tick=tick;
                check(exceptional::advance(*w,state,fall),"annual advance");
                if(tick<e.tick)check(!state.evaluated_year,"no early evaluation");
            }
            check(state.evaluated_year==1&&exceptional::valid(state,w->tick),"one evaluated year");
            if(kind!=a::Kind::fragment&&kind!=a::Kind::damaging_fall){
                check(!state.events&&!state.delivered,"no invented mineral delivery");
                for(std::size_t i=0;i<w->tiles.size();++i)
                    check(w->tiles[i].food==before[i].food&&w->tiles[i].wood==before[i].wood&&
                          w->tiles[i].water==before[i].water&&w->tiles[i].stone==before[i].stone,
                          "existing stocks unchanged");
            }else{
                const auto legacy=exceptional::propose(w->seed,1);
                check(fall.tile==legacy.tile&&fall.delivered==legacy.delivered,"meteor outcome preserved");
            }
            check(exceptional::advance(*w,state,fall)&&fall.kind==exceptional::Kind::none,"no double event");
            for(unsigned i=0;i<rng.size();++i)check(rng[i].state==w->streams[i].state,"shared RNG unchanged");
            regional_weather::Cache weather(w->seed);
            check(weather.annual_food_percent(e.tick-1)==100&&
                  weather.annual_food_percent(e.tick)==a::food_percent(kind),"active date modifier");
            check(weather.annual_food_percent(ticks_per_year+1)==
                  a::active_food_percent(a::schedule(w->seed,2),ticks_per_year+1),"next year resets");
        }
        // Names are deterministic, varied and read-only. Never change event
        // probabilities or add a second gameplay draw for the Chronicle.
        for(auto kind:{a::Kind::normal,a::Kind::sky_display,a::Kind::mild,
                       a::Kind::harsh,a::Kind::fragment,a::Kind::damaging_fall}){
            std::set<std::string> names;
            for(std::uint64_t year=1;year<=128;++year){
                a::Event e{};e.year=year;e.kind=kind;
                const std::string first=a::headline(42,e);
                check(!first.empty()&&first==a::headline(42,e),"headline replay");
                check(first.find(',')==std::string::npos,"CSV-safe headline");
                names.insert(first);
            }
            check(names.size()==4,"all headline variations reachable");
        }
        unsigned potential[3]{};
        for(unsigned j=0;j<3;++j){
            const unsigned percent=j==0?95:j==1?100:105;
            for(unsigned n=1;n<=10000;++n)
                potential[j]+=terrain_renewal::food_growth(2,90,n*60,0,percent);
        }
        check(potential[0]==17100&&potential[1]==18000&&potential[2]==18900,"fractional growth");
        auto terrain=std::make_unique<terrain_probe::State>();
        auto wild=std::make_unique<wildlife::Wildlife>();
        terrain->cells[0].biome=terrain_probe::Biome::forest;
        construction::State sites{};
        for(auto kind:{a::Kind::mild,a::Kind::harsh}){
            regional_weather::Cache weather(seed_for(kind));
            const auto e=a::schedule(weather.seed,1);
            const terrain_renewal::Policy policy{*terrain,{sites},*wild,&weather};
            Production total{};Tile stock{};
            for(auto tick=e.tick;tick<=ticks_per_year;++tick){
                if(tick%60)continue;
                weather.epoch=tick/regional_weather::interval;
                weather.regions.fill(regional_weather::Kind::normal);
                stock.food=0;
                const auto before=total.food;
                terrain_renewal::renew_tile(stock,total,0,tick,2,0,0,policy);
                const auto expected=terrain_renewal::food_growth(2,90,tick,0,a::food_percent(kind));
                check(total.food-before==stock.food&&stock.food==expected,"actual stock credit");
            }
            stock.food=100;Production winter{};
            terrain_renewal::renew_tile(stock,winter,0,e.tick,0,0,0,policy);
            check(stock.food==100&&!winter.food,"winter zero and existing stock preserved");
        }
        std::cout<<"PASS annual world events, timing, growth and conservation\n";return 0;
    }catch(const std::exception& ex){std::cerr<<"FAIL "<<ex.what()<<'\n';return 1;}
}
