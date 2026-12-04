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
#define PG_WORLD_EVENT_SPECTRUM_PROBE
#include "terrain_renewal.hpp"
#include "world_event_spectrum_effects.hpp"
#include <array>
#include <iostream>
#include <memory>
#include <stdexcept>

using namespace genesis;
namespace s=event_spectrum;
static void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
int main(){
    try{
        auto terrain=std::make_unique<terrain_probe::State>();
        auto wild=std::make_unique<wildlife::Wildlife>();
        construction::State sites{};
        terrain->cells[0].biome=terrain_probe::Biome::forest;
        terrain->cells[0].moisture=140;
        regional_weather::Cache weather(42);
        const annual_world::Rates baseline{};
        const std::array<annual_world::Rates,3> winter_rates{
            s::modifier(11).rates,baseline,s::modifier(901).rates};
        const std::array<annual_world::Rates,3> summer_rates{
            s::modifier(907).rates,baseline,s::modifier(21).rates};
        std::array<std::uint64_t,3> forage{},evaporation{};
        for(unsigned phase=0;phase<3;++phase){
            const terrain_renewal::Policy winter{*terrain,{sites},*wild,&weather,wild.get(),nullptr,&winter_rates[phase]};
            const terrain_renewal::Policy summer{*terrain,{sites},*wild,&weather,wild.get(),nullptr,&summer_rates[phase]};
            for(std::uint64_t t=3*ticks_per_year/4;t<ticks_per_year;t+=60){
                weather.epoch=t/regional_weather::interval;
                weather.regions.fill(regional_weather::Kind::normal);
                wild->tiles[0].forage_stock=0;Tile stock{};Production p{};
                const auto before=wild->forage_grown;
                terrain_renewal::renew_tile(stock,p,0,t,0,0,0,winter);
                const auto grown=wild->forage_grown-before;
                check(grown==wild->tiles[0].forage_stock&&!p.food&&!stock.food,
                      "winter browse renewal conserves actual stocks, no human food grant");
                forage[phase]+=grown;
            }
            for(std::uint64_t t=ticks_per_year/4;t<ticks_per_year/2;t+=60){
                weather.epoch=t/regional_weather::interval;
                weather.regions.fill(regional_weather::Kind::dry);
                Tile stock{};stock.water=100;Production p{};
                terrain_renewal::renew_tile(stock,p,0,t,2,0,0,summer);
                check(p.water_evaporated==100u-stock.water&&!p.water_incoming,
                      "evaporation debits actual water inventory");
                evaporation[phase]+=p.water_evaporated;
                Tile empty{};Production denied{};
                terrain_renewal::renew_tile(empty,denied,0,t,2,0,0,summer);
                check(!denied.water_evaporated&&!empty.water,"dry stock cannot evaporate below zero");
            }
        }
        check(forage[0]<forage[1]&&forage[1]<forage[2],"winter pressure changes real forage");
        check(evaporation[0]<evaporation[1]&&evaporation[1]<evaporation[2],
              "summer pressure changes real evaporation");
        std::cout<<"SPECTRUM_SEASONS forage="<<forage[0]<<":"<<forage[1]<<":"<<forage[2]
                 <<" evaporation="<<evaporation[0]<<":"<<evaporation[1]<<":"<<evaporation[2]<<"\n";
        std::cout<<"PASS seasonal renewal and water conservation\n";
        return 0;
    }catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}
}
