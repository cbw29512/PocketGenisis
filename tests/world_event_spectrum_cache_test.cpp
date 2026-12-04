#define PG_HOUSING_PROBE
#define PG_AGRICULTURE_PROBE
#define PG_IRRIGATION_PROBE
#define PG_MULTI_FIELD_PROBE
#define PG_CROP_LOSS_PROBE
#define PG_LIVESTOCK_PROBE
#define PG_ANNUAL_WORLD_EVENT_PROBE
#define PG_WORLD_EVENT_SPECTRUM_PROBE
#include "livestock.hpp"
#include "world_event_spectrum_cache.hpp"
#include <iostream>
#include <memory>
#include <stdexcept>
using namespace genesis;
namespace s=event_spectrum;
static void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
static s::Proposal proposal(unsigned face,std::uint64_t year,std::uint64_t tick){
    auto p=s::classify(face);p.year=year;p.tick=tick;return p;
}
int main(){
    try{
        const auto y=ticks_per_year;
        const auto frost=proposal(11,1,y-10),gentle=proposal(901,2,y+10);
        check(s::combine(gentle,frost,y).winter_forage==95,"old effect crosses calendar");
        check(s::combine(gentle,frost,y+10).winter_forage==100,"opposite effects cancel");
        check(s::combine(gentle,frost,2*y-10).winter_forage==105,"older effect expires independently");
        check(s::combine(gentle,frost,2*y+10).winter_forage==100,"both expire");
        const auto repeat=proposal(916,2,y+10);
        const auto first=proposal(901,1,y-10);
        check(s::combine(repeat,first,y+10).winter_forage==110,"same effects stack once each");
        unsigned checks=0;
        s::RateCache cached;
        // Sample every boundary and the preceding tick across repeated seed
        // changes, reverse reads, and years beyond a 32-bit tick counter.
        for(std::uint64_t seed:{1ULL,42ULL,43ULL,47ULL}){
            for(std::uint64_t year:{1ULL,2ULL,100ULL,35040ULL,175200ULL}){
                auto p=s::schedule(seed,year);
                const auto previous=year>1?s::schedule(seed,year-1):s::Proposal{};
                const std::array<std::uint64_t,6> times{(year-1)*y,p.tick-1,p.tick,
                    year*y,p.tick+y-1,p.tick+y};
                for(auto tick:times){
                    const auto yr=annual_world::year_at(tick);
                    const auto now=yr?s::schedule(seed,yr):s::Proposal{};
                    const auto prior=yr>1?s::schedule(seed,yr-1):s::Proposal{};
                    const auto expected=s::combine(now,prior,tick);
                    s::RateCache restarted;
                    check(s::same_rates(cached.at(seed,tick),expected)&&
                          s::same_rates(restarted.at(seed,tick),expected),"cache and restart agree");
                    check(s::same_rates(cached.at(seed,tick),expected),"same tick stable");
                    ++checks;
                }
            }
        }
        auto w=std::make_unique<World>();initialize(*w,42);
        construction::State sites{};auto& pen=sites.sites[construction::enclosure];
        pen.stage=construction::Stage::complete;
        const auto adverse=s::modifier(16).rates,good=s::modifier(903).rates;
        const annual_world::Rates normal{};
        std::array<unsigned,3> totals{};
        for(unsigned tile=0;tile<1000;++tile){
            pen.tile=static_cast<std::uint16_t>(tile);w->tick=600;
            for(unsigned phase=0;phase<3;++phase){
                const auto& rates=phase==0?adverse:phase==1?normal:good;
                livestock::State h{};
                for(auto& g:h.groups){g.count=4;g.captured=4;}
                auto& stock=w->tiles[tile];stock.food=stock.water=100;
                livestock::pulse(*w,sites,h,wildlife::original_cadence,false,&rates);
                const auto births=h.groups[0].births+h.groups[1].births;
                check(livestock::valid(h)&&livestock::population(h)==8+births,"herd conservation");
                check(stock.food==92-births&&stock.water==92-births,"all recruits consume supplies");
                totals[phase]+=static_cast<unsigned>(births);
                livestock::pulse(*w,sites,h,wildlife::original_cadence,false,&rates);
                check(h.groups[0].births+h.groups[1].births==births,"no duplicate births");
            }
        }
        check(totals[0]<totals[1]&&totals[1]<totals[2],"actual herd recruitment response");
        pen.tile=0;auto& stock=w->tiles[0];stock.food=stock.water=4;
        livestock::State hungry{};hungry.groups[0].count=hungry.groups[0].captured=4;
        livestock::pulse(*w,sites,hungry,wildlife::original_cadence,false,&good);
        check(!hungry.groups[0].births&&livestock::valid(hungry),"no free births in scarcity");
        livestock::State empty{};stock.food=stock.water=100;
        livestock::pulse(*w,sites,empty,wildlife::original_cadence,false,&good);
        check(!livestock::population(empty)&&livestock::valid(empty),"no spontaneous herds");
        std::cout<<"SPECTRUM_HERDS adverse="<<totals[0]<<" baseline="<<totals[1]<<" favorable="<<totals[2]
                 <<" cache_checks="<<checks<<"\n";
        std::cout<<"PASS cross-year cache, restart, paid livestock recruitment and scarcity guards\n";
        return 0;
    }catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}
}
