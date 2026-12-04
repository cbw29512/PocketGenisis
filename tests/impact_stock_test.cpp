#include "impact_stock.hpp"
#include <iostream>
#include <memory>
#include <stdexcept>
using namespace genesis;
namespace i=impact_stock;
static void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
int main(){
    try{
        auto w=std::make_unique<World>();initialize(*w,42);
        for(auto& t:w->tiles){t.food=101;t.wood=79;t.water=53;t.stone=31;}
        const auto before=w->tiles;
        const auto center=std::size_t(width)*20+30;
        const i::Footprint local{center,2,50};
        i::Loss preview{},actual{};
        check(i::measure(*w,local,preview)&&preview.tiles==13&&preview.food==650&&preview.wood==507,
              "existing meteor footprint and integer rounding");
        std::uint64_t food=0,wood=0;
        check(i::apply(*w,local,food,wood,actual)&&food==preview.food&&wood==preview.wood,
              "actual debits equal measured losses");
        for(std::size_t k=0;k<w->tiles.size();++k){
            const auto d=std::abs(int(k%width)-30)+std::abs(int(k/width)-20);
            const auto& t=w->tiles[k];
            check(t.food==(d<=2?51:101)&&t.wood==(d<=2?40:79)&&
                  t.water==53&&t.stone==31,"local damage only, untouched resources preserved");
        }
        w->tiles=before;
        check(i::measure(*w,{0,2,50},preview)&&preview.tiles==6,"edge clips to map");
        check(i::measure(*w,{center,unsigned(width)+height,50},preview)&&preview.tiles==w->tiles.size(),
              "map-wide footprint geometry, not a calibrated global event");
        food=std::numeric_limits<std::uint64_t>::max();wood=0;
        check(!i::apply(*w,local,food,wood,actual)&&!actual.tiles&&!wood,"overflow rejects before debit");
        check(!i::apply(*w,{w->tiles.size(),2,50},food,wood,actual),"invalid center");
        check(!i::apply(*w,{center,2,101},food,wood,actual),"invalid percentage");
        for(std::size_t k=0;k<w->tiles.size();++k)
            check(w->tiles[k].food==before[k].food&&w->tiles[k].wood==before[k].wood,
                  "rejected transaction leaves every stock unchanged");
        std::cout<<"PASS shared impact footprint, exact debits, boundaries and atomic rejection\n";
        return 0;
    }catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}
}
