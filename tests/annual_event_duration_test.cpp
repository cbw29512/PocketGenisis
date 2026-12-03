#include "../core/annual_world_event.hpp"
#include <iostream>
#include <stdexcept>
#include <string>
using namespace genesis;
namespace a=annual_world;
static void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
static a::Event make(const char* id,std::uint64_t year,std::uint64_t tick){
    unsigned roll=0;
    for(const auto& def:a::catalog){
        if(std::string(def.id)==id){
            a::Event e{};e.year=year;e.tick=tick;e.roll=roll;e.kind=a::classify(roll);return e;
        }
        roll+=def.faces;
    }
    throw std::runtime_error("missing event");
}
int main(){
    try{
        const auto start=ticks_per_year-100;
        const auto good=make("favorable_growth",1,start);
        const auto bad=make("drought",2,ticks_per_year+100);
        check(a::valid(good)&&a::valid(bad),"valid scheduled events");
        check(!a::ongoing(good,start-1)&&a::ongoing(good,start),"start boundary");
        check(a::ongoing(good,ticks_per_year+1),"cross calendar boundary");
        check(a::ongoing(good,start+ticks_per_year-1)&&
              !a::ongoing(good,start+ticks_per_year),"exact annual expiry");
        check(a::expiry_tick(good)==start+ticks_per_year,"exclusive expiry timestamp");
        std::array<a::Event,a::max_duration_years()+1> events{};
        events[0]=good;events[1]=bad;
        check(a::combine(events,start).food==105,"favorable growth active");
        const auto overlap=a::combine(events,bad.tick);
        check(overlap.food==100&&overlap.water==95,"opposite modifiers cancel independently");
        check(a::combine(events,a::expiry_tick(good)).food==95,"only adverse remains");
        check(a::combine(events,a::expiry_tick(bad)).food==100,"both expire");
        events[1]=make("wild_food_abundance",2,ticks_per_year+100);
        check(a::combine(events,events[1].tick).food==110,"same direction stacks");
        const auto neutral=make("rainbow",1,start);
        check(!a::duration_ticks(neutral)&&!a::expiry_tick(neutral)&&!a::ongoing(neutral,start),
              "neutral event never creates a buff");
        for(std::uint64_t seed=0;seed<50;++seed){
            a::RateCache cache{};
            for(std::uint64_t now=0;now<3*ticks_per_year;now+=137){
                const auto live=cache.at(seed,now),rebuilt=a::rates_at(seed,now);
                check(live.food==rebuilt.food&&live.water==rebuilt.water&&live.wood==rebuilt.wood&&
                      live.fish_births==rebuilt.fish_births&&live.wild_births==rebuilt.wild_births,
                      "restart cache rebuild");
            }
        }
        std::cout<<"PASS whole-year expiration, overlap, neutrality and replay\n";return 0;
    }catch(const std::exception& ex){std::cerr<<"FAIL "<<ex.what()<<'\n';return 1;}
}
