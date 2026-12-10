#define PG_FOOD_BATCH_PROBE
#define PG_FOOD_DRYING_PROBE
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
        construction::State sites{};storage::State reserve{};
        discovery::State knowledge{};
        auto& store=sites.sites[construction::store];
        store.stage=construction::Stage::complete;store.tile=construction::location(c);
        auto& fire=sites.sites[construction::campfire];
        fire.stage=construction::Stage::complete;fire.tile=store.tile+1;
        auto& food=w->tiles[store.tile].food;
        auto& fuel=w->tiles[fire.tile].wood;
        food=100;fuel=10;w->tick=100;
        check(storage::deposit(*w,sites,reserve,c,&knowledge)&&reserve.balance==1&&fuel==10,
              "untrained deposit is fresh");
        w->tick=120;
        check(storage::deposit(*w,sites,reserve,c)&&reserve.lots.expiry[0]==340&&
              reserve.lots.expiry[1]==360,"independent expiry");
        storage::spoil(340,reserve);
        check(reserve.balance==1&&reserve.spoiled==1&&reserve.lots.expiry[0]==360,
              "only expired portion spoils");
        storage::spoil(360,reserve);
        check(!reserve.balance&&storage::valid(reserve),"expiry conservation");
        const auto prerequisites=discovery::tech_bit(discovery::fire)|discovery::tech_bit(discovery::food_storage);
        check(!discovery::eligible(0,discovery::heat_drying)&&
              discovery::eligible(prerequisites,discovery::heat_drying),"earned prerequisites");
        knowledge.known[0]=prerequisites|discovery::tech_bit(discovery::heat_drying);
        w->tick=400;
        check(storage::deposit(*w,sites,reserve,c,&knowledge)&&fuel==9&&food==97&&
              reserve.balance==0&&storage::pending(reserve)==1&&storage::valid(reserve),
              "paid portion occupies processing slot");
        storage::spoil(459,reserve);
        check(!reserve.balance&&storage::pending(reserve)==1,"not edible early");
        w->tick=460;storage::spoil(w->tick,reserve);
        check(reserve.balance==1&&!storage::pending(reserve)&&reserve.dried==1&&
              reserve.lots.expiry[0]==4060,"elapsed drying extends life");
        w->tick=470;
        check(storage::deposit(*w,sites,reserve,c)&&reserve.lots.expiry[0]==710&&
              reserve.lots.expiry[1]==4060,"earliest expiry before oldest deposit");
        food=0;c.hunger=12;c.action=Action::idle;
        check(storage::ReserveFood{sites,reserve}(*w,c)&&reserve.balance==1&&
              reserve.lots.expiry[0]==4060&&reserve.withdrawn==1,"consume fresh first");
        storage::spoil(4060,reserve);
        check(!reserve.balance&&reserve.spoiled==3&&storage::valid(reserve),"dried stock also expires");
        food=100;w->tick=5000;c.hunger=0;c.action=Action::idle;
        fuel=0;
        check(storage::deposit(*w,sites,reserve,c,&knowledge)&&reserve.balance==1&&
              !storage::pending(reserve),"no fuel: fresh only");
        for(unsigned i=1;i<storage::capacity;++i)
            check(storage::deposit(*w,sites,reserve,c),"capacity fill");
        check(!storage::deposit(*w,sites,reserve,c)&&storage::valid(reserve),"capacity enforced");
        // A checkpoint or memory corruption can supply an impossible count.
        // Both direct table operations must refuse it before indexing [slots].
        storage::batches::Ledger forged{};
        forged.count=storage::batches::slots+1;
        forged.expiry.fill(w->tick);
        const auto original_forged=forged;
        check(!storage::batches::valid(forged)&&
              !storage::batches::take(forged)&&
              storage::batches::expire(forged,w->tick)==0&&
              forged.count==original_forged.count&&
              forged.expiry==original_forged.expiry,
              "oversized batch count escaped direct stock operation bounds");
        // The guard must not alter legal zero-count and single-portion work.
        storage::batches::Ledger one{};
        check(!storage::batches::take(one)&&!storage::batches::expire(one,w->tick)&&
              storage::batches::add(one,w->tick+1)&&
              !storage::batches::expire(one,w->tick)&&
              storage::batches::take(one)&&storage::batches::valid(one)&&!one.count,
              "count guard rejected valid empty, unexpired, or consumed stock");
        std::cout<<"PASS: independent expiry, paid drying, earliest-expiry use and stock conservation\n";
        return 0;
    }catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<'\n';return 1;}
}
