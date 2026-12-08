#define PG_RESERVE_GOAL_PROBE
#include "food_store.hpp"
#include <iostream>
#include <memory>
#include <stdexcept>
using namespace genesis;
static void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
int main(){
    try{
        auto w=std::make_unique<World>();initialize(*w,42);
        construction::State sites{};storage::State reserve{};
        auto& c=w->founders[0];c.x=10;c.y=10;
        w->founders[1].x=20;w->founders[1].y=20;
        auto& store=sites.sites[construction::store];
        store.stage=construction::Stage::complete;store.tile=construction::location(c);
        auto& stock=w->tiles[store.tile];stock.food=100;
        storage::refresh_goal(*w,sites,reserve);
        check(reserve.target==6&&reserve.refilling,"two-day local goal");
        for(unsigned i=0;i<6;++i)
            check(storage::deposit(*w,sites,reserve,c),"paid deposit");
        check(!reserve.refilling&&!storage::can_deposit(*w,sites,reserve,c)&&
              stock.food==94,"enough: release collection work");
        for(unsigned i=0;i<3;++i){
            c.hunger=12;c.action=Action::idle;
            check(consume_with_reserve(*w,c,c,false,storage::ReserveFood{sites,reserve}),
                  "stored food before fresh gathering");
            check(stock.food==94,"no extra harvest");
            storage::refresh_goal(*w,sites,reserve);
        }
        check(reserve.balance==3&&reserve.refilling,"reopen only at half coverage");
        c.hunger=0;c.action=Action::idle;
        check(storage::deposit(*w,sites,reserve,c)&&storage::valid(reserve),"refill reconciles");
        w->founders[1].x=10;w->founders[1].y=11;w->tick=60;
        storage::refresh_goal(*w,sites,reserve);
        check(reserve.target==12&&reserve.refilling,"target follows local demand");
        check(storage::goal::target(*w,sites,8)==8,"physical capacity limits goal");
        check(storage::goal::required(*w,sites)==12,"uncapped local demand");
        w->descendant_count=10;
        for(unsigned i=0;i<10;++i){
            auto& resident=w->descendants[i];
            resident.x=10;resident.y=10;resident.health=100;
        }
        check(storage::goal::required(*w,sites)==72&&
              storage::goal::target(*w,sites,storage::capacity)==storage::capacity,
              "over-capacity demand remains visible without granting stock");
        std::cout<<"PASS: local reserve target, work release, consumption, refill and conservation\n";
        return 0;
    }catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<'\n';return 1;}
}
