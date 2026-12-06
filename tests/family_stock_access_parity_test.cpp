#define PG_LAB_FAMILY_WINDOW_EXPERIMENT
#include "../tools/lab_full_statistics.hpp"
#include "../core/family_eligibility.hpp"
#include <iostream>
#include <memory>
#include <stdexcept>
using namespace genesis;
namespace f=family_rules;

static void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
int main(){
    try {
        auto w=std::make_unique<World>();initialize(*w,42);
        w->tick=25*ticks_per_year;
        Citizen c{};c.id=3;c.birth_tick=1;c.perception=100;
        for(unsigned physical=0;physical<2;++physical){
            w->surface_rules=physical?physical_surface_rules_id:0;
            for(unsigned seed=0;seed<64;++seed){
                for(std::size_t i=0;i<w->tiles.size();++i){
                    auto& t=w->tiles[i];
                    t.surface=Surface::land;t.water_body_id=0;
                    t.food=(i*17+seed*13)%41==0?20:0;
                    t.water=(i*11+seed*7)%37==0?20:0;
                    if(physical&&i%width==11){
                        t.surface=Surface::river;t.water_body_id=1;
                        t.food=100;t.water=100;
                    }
                }
                // Include missing stocks, separate sources and an isolated bank.
                if(seed%4==0)for(auto& t:w->tiles)t.food=0;
                if(seed%7==0)for(auto& t:w->tiles)t.water=0;
                c.carried.food=seed%5==0?2:0;
                c.carried.food_until=seed%2?w->tick+1:w->tick;
                c.carried.water=seed%3==0?2:0;
                for(unsigned position=0;position<8;++position){
                    c.x=position%2?10:12;
                    c.y=position%3==0?0:position*7;
                    const bool food=f::accessible_stock(*w,c,false);
                    const bool water=f::accessible_stock(*w,c,true);
                    const auto combined=f::stock_access(*w,c);
                    check(combined.food==food&&combined.water==water,
                          "combined search differs from independent searches");
                    for(auto v:w->surface_visited)check(!v,"search scratch leaked");
                    const auto reason=f::eligibility(*w,c);
                    const auto expected=!food?f::Rejection::food_access:
                        !water?f::Rejection::water_access:f::Rejection::none;
                    check(reason==expected,"resource rejection order changed");
                }
            }
        }
        std::cout<<"PASS combined food and water search parity, portable expiry and physical barriers\n";
        return 0;
    }catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}
}
