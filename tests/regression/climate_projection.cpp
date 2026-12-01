#include "../../core/climate_projection.hpp"
using namespace genesis::climate;
static_assert(zone(0,60)==Zone::polar);
static_assert(zone(29,60)==Zone::tropical);
static_assert(zone(59,60)==Zone::polar);
static_assert(ambient(0,60,0,1)==ambient(59,60,0,3));
static_assert(ambient(0,60,0,1)>ambient(0,60,0,3));
static_assert(ambient(29,60,255,0)<ambient(29,60,0,0));
static_assert(ambient(29,60,0,0)>ambient(0,60,0,0));
int main(){return 0;}
