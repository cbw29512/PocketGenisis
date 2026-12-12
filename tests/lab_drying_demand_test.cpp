#define PG_LAB_MVP_WIRING_EXPERIMENT
#define PG_CONFLICT_GATE_FACES 500
#define PG_CONFLICT_ESCALATION_FACES 500
#define PG_CONFLICT_MAX_DAMAGE 100
#include "../tools/lab_full_profile.hpp"
#include "../storage/lab_infrastructure_component.hpp"
#include "../tools/lab_full_food_watch.hpp"
#include <iostream>
#include <memory>
#include <stdexcept>
using namespace genesis;
namespace codec=storage::lab_infrastructure;
namespace d=discovery;
static void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
static void receive(void* ctx,const food_work::Receipt& value) noexcept{
    *static_cast<food_work::Receipt*>(ctx)=value;
}
int main(){
    try{
        food_work::Receipt observed{};
        food_work::sink=receive;food_work::context=&observed;
        for(unsigned level=1;level<=5;++level){
            auto s=std::make_unique<integrated::State>();
            auto& w=s->world;auto& k=s->knowledge;auto& c=w.descendants[0];
            w.tick=20*ticks_per_year;w.descendant_count=1;w.next_citizen_id=4;
            c.id=3;c.birth_tick=1;c.health=100;c.x=10;c.y=10;c.personality.fill(50);
            c.birth_personality=c.personality;
            k.community_count=1;k.communities[0].id=1;k.next_community=2;
            auto* h=d::insert_holder(k,c.id);check(h!=nullptr,"actual holder");h->community=0;
            auto* storage_level=d::reserve_annual(k,0,d::food_storage);
            check(storage_level!=nullptr,"storage knowledge");storage_level->level=storage_level->historical_max=1;
            const unsigned tile=construction::location(c);
            auto& site=s->sites.sites[construction::store];site.stage=construction::Stage::complete;
            site.tile=tile;site.work=construction::blueprints[construction::store].work;
            site.started=1;site.finished=site.last_work=2;
            auto& fire=s->sites.sites[construction::campfire];fire.stage=construction::Stage::complete;
            fire.tile=tile+1;fire.work=construction::blueprints[construction::campfire].work;
            fire.started=3;fire.finished=fire.last_work=4;
            w.tiles[tile].food=50;w.tiles[fire.tile].wood=2;
            auto& stock=s->reserve;stock.target=6;stock.refilling=true;
            {work_accident::Capture paid;
            check(storage::deposit_at(w,site,fire,stock,c,&k)&&stock.balance==1&&w.tiles[tile].food==49&&
                  w.tiles[fire.tile].wood==2&&observed.task==food_work::Task::deposit&&observed.fresh_expiry==w.tick+242&&
                  !observed.dried_expiry&&paid.pending().work.size()==1,"existing fresh paid deposit");}
            const auto old=stock.lots.expiry[0];
            auto* drying=d::reserve_annual(k,0,d::heat_drying);
            check(drying!=nullptr,"drying knowledge");drying->level=drying->historical_max=level;
            ++w.tick;c.action=Action::idle;
            const auto ready=w.tick+60,expiry=ready+3600+36*level;
            {work_accident::Capture paid;
            check(storage::deposit_at(w,site,fire,stock,c,&k)&&stock.balance==1&&storage::pending(stock)==1&&
                  stock.lots.expiry[0]==old&&stock.drying_ready==ready&&stock.drying_expiry==expiry&&
                  w.tiles[tile].food==48&&w.tiles[fire.tile].wood==1&&stock.drying_fuel==1&&
                  observed.task==food_work::Task::start_drying&&observed.level==level&&observed.dried_expiry==expiry&&
                  !observed.fresh_expiry&&paid.pending().work.size()==1&&paid.pending().work[0].role==8,
                  "actual paid level-scaled drying, one food and fuel, no premature output");}
            check(c.career_time.ticks[career::work_time::index(8)]==1,"actual preserver credit");
            const auto bytes=codec::encode_external(*s);
            auto recovered=codec::decode(bytes,w,k);codec::install(*s,*recovered);
            check(codec::encode_external(*s)==bytes&&stock.drying_expiry==expiry,"pending deadline exact checkpoint");
            stock.drying_expiry=expiry+1;
            bool rejected=false;try{(void)codec::encode_external(*s);}catch(const std::exception&){rejected=true;}
            check(rejected,"non-level drying deadline rejected");stock.drying_expiry=expiry;
            // Loss cannot change an already funded batch.
            drying->level=0;
            w.tick=ready-1;storage::advance_batches(w.tick,stock);
            check(stock.balance==1&&stock.drying_expiry==expiry,"no early completion");
            const auto before=stock.lots;
            w.tick=ready;storage::advance_batches(w.tick,stock);
            check(stock.balance==2&&!storage::pending(stock)&&!stock.drying_expiry&&stock.dried==1&&
                  stock.lots.expiry[0]==old&&stock.lots.expiry[1]==expiry,"completion keeps original paid deadline");
            // Initial batch processing happens before world clock advances.
            lab::full_engine::FoodWatch watch;watch.account(before,stock.lots,ready+1,expiry);
            check(watch.dried_completed==1&&!watch.fresh_deposited,"actual drying statistics across clock boundary");
            w.tick=old;storage::advance_batches(w.tick,stock);
            check(stock.balance==1&&stock.spoiled==1&&stock.lots.expiry[0]==expiry,"old portion expires independently");
            w.tick=expiry-1;storage::advance_batches(w.tick,stock);check(stock.balance==1,"paid dried portion lasts");
            w.tick=expiry;storage::advance_batches(w.tick,stock);
            check(!stock.balance&&stock.spoiled==2&&stock.deposited==2&&storage::valid(stock),"both portions conserved to expiry");
            // No new drying after real level loss; a genuine fresh deposit can proceed without fuel.
            c.action=Action::idle;stock.refilling=true;
            {work_accident::Capture paid;
            check(storage::deposit_at(w,site,fire,stock,c,&k)&&stock.balance==1&&!storage::pending(stock)&&
                  w.tiles[fire.tile].wood==1&&observed.task==food_work::Task::deposit,
                  "no drying from historical levels");}
        }
        food_work::sink=nullptr;food_work::context=nullptr;
        std::cout<<"PASS actual paid heat drying levels 1-5, loss, exact pending checkpoint, completion and expiry\n";
    }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
}
