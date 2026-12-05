#define PG_GARDEN_SANCTUARY_PROBE
#define PG_HOUSING_PROBE
#define PG_AGRICULTURE_PROBE
#define PG_IRRIGATION_PROBE
#define PG_MULTI_FIELD_PROBE
#define PG_CROP_LOSS_PROBE
#include "../core/crop_loss.hpp"
#include "../core/regional_weather.hpp"
#include "../core/climate_projection.hpp"
#include <iostream>
#include <memory>
#include <stdexcept>

using namespace genesis;
namespace weather=genesis::regional_weather;
static void check(bool ok,const char* why){
    if(!ok)throw std::runtime_error(why);
}
static_assert(calendar::simulation_rules_version==2);
static_assert(calendar::simulation_season(ticks_per_year/4,0,height)==1);
static_assert(calendar::simulation_season(ticks_per_year/4,height-1,height)==3);
static_assert(calendar::simulation_season(3*ticks_per_year/4,height-1,height)==1);
int main(){
    try{
        constexpr auto summer=ticks_per_year/4;
        constexpr auto winter=3*ticks_per_year/4;
        constexpr std::size_t north=0,south=(height-1)*width;
        auto w=std::make_unique<World>();
        // Real renewal transaction, same stocks and opposite seasons.
        w->tick=summer;
        Production produced{};
        renew_natural_stocks(*w,produced,NaturalFoodRenewal{});
        check(w->tiles[north].food==2&&w->tiles[south].food==0,
              "summer and winter renewal did not follow hemisphere");
        check(w->tiles[north].water==1&&w->tiles[south].water==2,
              "water renewal did not follow hemisphere");
        w->tick=winter;
        w->tiles[north]=Tile{};w->tiles[south]=Tile{};
        renew_natural_stocks(*w,produced,NaturalFoodRenewal{});
        check(w->tiles[north].food==0&&w->tiles[south].food==2,
              "seasons did not reverse at northern winter");
        // Compare exact regional draw sequence against local classification.
        for(auto tick:{summer,winter}){
            weather::Cache actual(42),reloaded(42);
            actual.refresh(tick);reloaded.refresh(tick);
            Rng rng{std::uint64_t(42)^0x5745415448455231ULL^(tick/weather::interval)};
            for(unsigned i=0;i<actual.regions.size();++i){
                std::uint32_t roll{};rng.bounded(100,roll);
                const auto center=(i/weather::columns)*weather::region_size+weather::region_size/2;
                const auto local=climate::local_season(tick,center,height);
                check(actual.regions[i]==weather::classify(roll,local)&&
                      actual.regions[i]==reloaded.regions[i],"weather replay or hemisphere mismatch");
            }
        }
        construction::State sites{};
        agriculture::State crop{};
        auto& plot=sites.sites[construction::field];
        plot.stage=construction::Stage::complete;
        for(auto tile:{north,south}){
            w->tiles[tile].food=50;w->tiles[tile].water=50;
            plot.tile=static_cast<std::uint16_t>(tile);
            check(agriculture::task(*w,sites,crop,summer)==
                  (tile==north?agriculture::Task::plant:agriculture::Task::none),
                  "crop planting does not follow local season");
            check(agriculture::task(*w,sites,crop,winter)==
                  (tile==south?agriculture::Task::plant:agriculture::Task::none),
                  "crop planting does not reverse with season");
        }
        // A dry standing crop accumulates drought only in its growing season.
        plot.tile=static_cast<std::uint16_t>(south);
        crop.stage=1;w->tiles[south].water=0;
        w->tick=summer;
        check(crop_loss::evaluate(*w,sites,crop,construction::field)==crop_loss::Cause::none&&
              crop.dry_since==0,"southern winter incorrectly accumulated drought");
        w->tick=winter;
        check(crop_loss::evaluate(*w,sites,crop,construction::field)==crop_loss::Cause::none&&
              crop.dry_since==winter,"southern summer did not start drought clock");
        w->tick+=crop_loss::drought_limit;
        check(crop_loss::evaluate(*w,sites,crop,construction::field)==crop_loss::Cause::drought,
              "southern summer drought did not affect crop");
        std::cout<<"PASS regional calendar, weather replay, renewal and crop season\n";
        return 0;
    }catch(const std::exception& error){
        std::cerr<<"FAIL regional calendar: "<<error.what()<<'\n';
        return 1;
    }
}
