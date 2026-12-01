#include "../../core/climate_projection.hpp"
using namespace genesis::climate;
static_assert(zone(0,60)==Zone::polar);
static_assert(zone(29,60)==Zone::tropical);
static_assert(zone(59,60)==Zone::polar);
static_assert(ambient(0,60,0,1)==ambient(59,60,0,3));
static_assert(ambient(0,60,0,1)>ambient(0,60,0,3));
static_assert(ambient(29,60,255,0)<ambient(29,60,0,0));
static_assert(ambient(29,60,0,0)>ambient(0,60,0,0));
static_assert(seasonal_wave(0)==0);
static_assert(seasonal_wave(10800)==1000);
static_assert(seasonal_wave(32400)==-1000);
static_assert(seasonal_wave(43200)==0);
static_assert(local_season(10800,0,60)==1);
static_assert(local_season(10800,59,60)==3);
static_assert(ambient_at_tick(0,60,0,10800)==ambient_at_tick(59,60,0,32400));
static_assert(absolute(ambient_at_tick(0,60,0,10799)-ambient_at_tick(0,60,0,10800))<=1);
static_assert(ambient_at_tick(0,60,0,43200)==ambient_at_tick(0,60,0,0));
int main(){return 0;}
