#include "../../core/climate_projection.hpp"
#include <initializer_list>
using namespace genesis::climate;
constexpr unsigned count_rows(Zone wanted) {
    unsigned count=0;
    for(unsigned row=0;row<60;++row)count+=zone(row,60)==wanted;
    return count;
}
static_assert(count_rows(Zone::polar)==6);
static_assert(count_rows(Zone::subpolar)==12);
static_assert(count_rows(Zone::temperate)==24);
static_assert(count_rows(Zone::tropical)==18);
constexpr bool symmetric_and_gradual() {
    for(unsigned row=0;row<60;++row) {
        if(zone(row,60)!=zone(59-row,60))return false;
        if(row&&absolute(ambient(row,60,0,0)-ambient(row-1,60,0,0))>40)return false;
    }
    return true;
}
static_assert(symmetric_and_gradual());
static_assert(zone(0,60)==Zone::polar);
static_assert(zone(29,60)==Zone::tropical);
static_assert(zone(59,60)==Zone::polar);
static_assert(ambient(0,60,0,1)==ambient(59,60,0,3));
static_assert(ambient(0,60,0,1)>ambient(0,60,0,3));
static_assert(ambient(29,60,255,0)<ambient(29,60,0,0));
static_assert(ambient(29,60,0,0)>ambient(0,60,0,0));
static_assert(seasonal_wave(0)==-500);
static_assert(seasonal_wave(5400)==0);
static_assert(seasonal_wave(16200)==1000);
static_assert(seasonal_wave(37800)==-1000);
static_assert(seasonal_wave(43200)==-500);
static_assert(local_season(10800,0,60)==1);
static_assert(local_season(10800,59,60)==3);
static_assert(ambient_at_tick(0,60,0,10800)==ambient_at_tick(59,60,0,32400));
static_assert(absolute(ambient_at_tick(0,60,0,10799)-ambient_at_tick(0,60,0,10800))<=1);
static_assert(ambient_at_tick(0,60,0,43200)==ambient_at_tick(0,60,0,0));
constexpr bool sanctuary_constant() {
    for(unsigned row=0;row<60;++row)
        for(unsigned season=0;season<4;++season)
            for(unsigned elevation: {0u,255u})
                if(ambient_at_tick(row,60,elevation,season*10800,true)!=220)return false;
    return true;
}
static_assert(sanctuary_constant());
static_assert(ambient_at_tick(0,60,0,0,false)==ambient_at_tick(0,60,0,0));
static_assert(ambient_at_tick(60,60,0,0,true)==0);
int main(){return 0;}
