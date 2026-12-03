#define PG_HOUSING_PROBE
#define PG_AGRICULTURE_PROBE
#define PG_IRRIGATION_PROBE
#define PG_MULTI_FIELD_PROBE
#define PG_CROP_LOSS_PROBE
#define PG_LIVESTOCK_PROBE
#define PG_ANNUAL_WORLD_EVENT_PROBE
#define PG_ROOTED_FORAGE_PROBE
#define PG_LUSH_FOUNDING_PROBE
#define PG_DIFFUSE_LAND_WATER_PROBE
#define PG_LAND_WATER_BUDGET_PROBE
#include "../core/terrain_renewal.hpp"
#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>
using namespace genesis;
namespace a=annual_world;
static void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
static a::Event find(const char* id,std::uint64_t& seed){
    for(seed=0;seed<1000000;++seed){
        auto e=a::schedule(seed,1);
        if(std::string(a::selected(e.roll).id)==id&&e.tick<ticks_per_year/4)return e;
    }
    throw std::runtime_error("no event seed");
}
int main(){
    try{
        auto terrain=std::make_unique<terrain_probe::State>();
        auto wild=std::make_unique<wildlife::Wildlife>();
        construction::State sites{};
        terrain->cells[0].biome=terrain_probe::Biome::forest;
        terrain->cells[0].moisture=140;
        for(const auto* id:{"mild_winter","harsh_winter","hot_summer"}){
            std::uint64_t seed{};const auto e=find(id,seed);
            regional_weather::Cache climate(seed);
            const terrain_renewal::Policy policy{*terrain,{sites},*wild,&climate,wild.get(),nullptr};
            const auto& d=a::selected(e.roll);
            std::uint64_t actual=0,baseline=0;
            const bool winter=d.winter_forage!=100;
            const auto begin=winter?3*ticks_per_year/4:ticks_per_year/4;
            for(std::uint64_t tick=begin;tick<begin+ticks_per_year/4;tick+=60){
                climate.epoch=tick/regional_weather::interval;
                climate.regions.fill(winter?regional_weather::Kind::normal:regional_weather::Kind::dry);
                // Keep supplies available for the measured production/consumption
                // pulse. This fixture is not a live population or a stock refill policy.
                Tile t{};t.water=100;Production p{};
                wild->tiles[0].forage_stock=0;
                const auto initial=wild->forage_grown;
                terrain_renewal::renew_tile(t,p,0,tick,winter?0:2,0,0,policy);
                if(winter){
                    const auto born=wild->forage_grown-initial;
                    check(born==wild->tiles[0].forage_stock&&!p.food,"winter browse only");
                    actual+=born;baseline+=terrain_renewal::growth(1,35,tick,0);
                }else{
                    check(p.water_evaporated==100u-t.water&&!p.water_incoming,"real conserved evaporation");
                    actual+=p.water_evaporated;baseline+=terrain_renewal::growth(1,40,tick,0);
                }
            }
            // Use the actual producer transaction, not the configured rate,
            // to verify the direction of change across a complete season.
            check(baseline>0&&(d.winter_forage==95?actual<baseline:actual>baseline),
                  "seasonal effect changes actual resource flow");
            check(!a::ongoing(e,a::expiry_tick(e)),"modifier expires");
        }
        std::cout<<"PASS seasonal forage and evaporation transactions\n";return 0;
    }catch(const std::exception& ex){std::cerr<<"FAIL "<<ex.what()<<'\n';return 1;}
}
