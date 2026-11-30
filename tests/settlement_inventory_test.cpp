#define PG_HOUSING_PROBE
#include "settlement_inventory.hpp"
#include <iostream>
#include <stdexcept>
using namespace genesis;
using namespace genesis::settlement_view;
static void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
int main(){
    try{
        World w{};initialize(w,43);
        construction::State s{};
        const std::uint16_t tiles[]={101,102,201,202};
        for(const auto tile:tiles)w.tiles[tile]={10,20,30,40};
        w.founders[0].x=1;w.founders[0].y=1;
        w.founders[1].x=3;w.founders[1].y=1;
        w.descendant_count=2;
        w.descendants[0].id=3;w.descendants[0].x=2;w.descendants[0].y=2;
        w.descendants[1].id=4;w.descendants[1].x=1;w.descendants[1].y=2;
        w.descendants[1].health=0;
        s.sites[construction::hut].stage=construction::Stage::complete;
        s.sites[construction::hut].tile=101;
        s.sites[construction::kind_count].stage=construction::Stage::complete;
        s.sites[construction::kind_count].tile=102;
        s.sites[construction::store].stage=construction::Stage::building;
        s.sites[construction::store].tile=201;
        s.sites[construction::campfire].stage=construction::Stage::abandoned;
        s.sites[construction::campfire].tile=202;
        s.sites[construction::kind_count+1].stage=construction::Stage::complete;
        s.sites[construction::kind_count+1].tile=103;
        Inventory result{};
        const auto rng=w.streams[decisions].state,tick=w.tick;
        check(inspect(w,s,tiles,4,result),"valid local inventory");
        check(result.footprint.tiles==4&&result.present==2&&result.founders_present==1,
              "count living people present, not residents or dead");
        check(result.completed[construction::hut]==2&&result.building[construction::store]==1&&
              result.abandoned[construction::campfire]==1,"actual local stages and multiple huts");
        check(result.food==40&&result.wood==80&&result.water==120&&result.stone==160,
              "actual local stock counters");
        check(w.tick==tick&&w.streams[decisions].state==rng,"observer cannot advance time or RNG");
        const std::uint16_t duplicate[]={101,101};
        check(!inspect(w,s,duplicate,2,result)&&result.present==2,"invalid footprint atomic rejection");
        s.sites[construction::hut].tile=6000;
        check(!inspect(w,s,tiles,4,result)&&result.completed[construction::hut]==2,
              "invalid site rejected without replacing last view");
        s.sites[construction::hut].tile=101;
        check(inspect(w,s,nullptr,0,result)&&result.present==0&&result.food==0&&
              result.completed[construction::hut]==0,"empty footprint has no inventory");
        std::cout<<"PASS: settlement inventory actual sites, people, resources and observer isolation\n";
        return 0;
    }catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<'\n';return 1;}
}
