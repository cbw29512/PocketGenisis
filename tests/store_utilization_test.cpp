#define PG_PORTABLE_SUPPLIES_PROBE
#define PG_PORTABLE_USE_FIRST_PROBE
#define PG_RESERVE_GOAL_PROBE
#define PG_FOOD_BATCH_PROBE
#define PG_STORE_USE_PROBE
#include "food_store.hpp"
#include <iostream>
#include <memory>
#include <stdexcept>
using namespace genesis;
static void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
int main(){
    try{
        auto w=std::make_unique<World>();initialize(*w,42);
        auto& c=w->founders[0];c.x=10;c.y=10;
        w->founders[1].x=10;w->founders[1].y=10;
        c.personality[0]=0;
        construction::State sites{};storage::State s{};
        auto& store=sites.sites[construction::store];
        store.stage=construction::Stage::complete;store.tile=construction::location(c);
        auto& tile=w->tiles[store.tile];tile.food=100;tile.water=100;
        w->tick=60;storage::refresh_goal(*w,sites,s);
        check(storage::deposit(*w,sites,s,c)&&s.refilling,"actual reserve below target");
        const storage::ReserveFood policy{sites,s};
        // Water collection is not blocked by an available food reserve.
        check(portable::gather(*w,c,storage::allow_portable_food(*w,c,policy))&&
              c.carried.water==1,"water still gathered");
        c.action=Action::idle;c.hunger=5;c.thirst=0;
        const auto stock=tile.food;
        act_survival_with_work(*w,c,nullptr,NoDiscretionaryWork{},policy);
        check(!c.carried.food&&tile.food==stock,"local reserve prevents redundant collection");
        c.action=Action::idle;c.hunger=11;c.thirst=0;
        act_survival_with_work(*w,c,nullptr,NoDiscretionaryWork{},policy);
        check(c.action==Action::eat&&!s.balance&&s.withdrawn==1&&tile.food==stock,
              "actual stored meal consumed even during refill and local abundance");
        c.action=Action::idle;c.hunger=5;c.thirst=0;
        act_survival_with_work(*w,c,nullptr,NoDiscretionaryWork{},policy);
        check(c.carried.food==1&&tile.food==stock-1,"empty store permits ordinary gathering");
        check(storage::valid(s)&&portable::valid_ledger(*w),"both ledgers conserved");
        c.action=Action::idle;c.hunger=0;
        check(storage::deposit(*w,sites,s,c),"another actual deposit");
        c.x=14;check(storage::allow_portable_food(*w,c,policy),"no distant store assumption");
        c.x=10;w->tick+=storage::batches::fresh_life;
        check(storage::allow_portable_food(*w,c,policy),"expired stock not treated as edible");
        storage::spoil(w->tick,s);
        check(storage::valid(s),"expiry reconciles");
        std::cout<<"PASS: communal reserve utilization, local access, fallback and conservation\n";
        return 0;
    }catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<'\n';return 1;}
}
