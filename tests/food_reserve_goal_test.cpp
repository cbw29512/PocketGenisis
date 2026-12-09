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
        // Two independent completed-site fixtures use the same live stock
        // transactions. They cannot debit one another's ledger remotely.
        construction::Site second{};
        second.stage=construction::Stage::complete;second.tile=20*width+20;
        storage::State second_reserve{};
        auto& other=w->founders[1];other.x=20;other.y=20;
        other.hunger=0;other.action=Action::idle;
        w->tiles[second.tile].food=100;
        storage::refresh_goal_at(*w,second,second_reserve);
        check(second_reserve.target==6&&second_reserve.refilling,"second site local demand");
        const auto primary_balance=reserve.balance;
        check(!storage::can_deposit_at(*w,second,second_reserve,c),"remote deposit denied");
        check(storage::deposit_at(*w,second,sites.sites[construction::campfire],second_reserve,other),
              "independent site deposit");
        check(second_reserve.balance==1&&reserve.balance==primary_balance&&
              w->tiles[second.tile].food==99,"only selected reserve credited");
        c.hunger=12;c.action=Action::idle;
        check(!storage::withdraw_at(*w,second,second_reserve,c,c),"remote withdrawal denied");
        // Natural-food fallback applies in this profile: force local shortage.
        w->tiles[second.tile].food=0;other.hunger=12;other.action=Action::idle;
        check(storage::withdraw_at(*w,second,second_reserve,other,other)&&
              !second_reserve.balance&&second_reserve.withdrawn==1&&
              reserve.balance==primary_balance&&storage::valid(second_reserve),
              "independent site consumption and conservation");
        std::cout<<"PASS: local reserve target, work release, consumption, refill and conservation\n";
        return 0;
    }catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<'\n';return 1;}
}
