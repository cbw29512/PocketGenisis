#define PG_D1000_RESEARCH_PROBE
#define PG_FOOD_BATCH_PROBE
#define PG_FOOD_DRYING_PROBE
#define PG_LAB_CAREER_EVIDENCE
#include "../core/integrated_profile.hpp"
#include "../core/cooking.hpp"
#include <iostream>
#include <memory>
#include <stdexcept>
using namespace genesis;
static void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
struct Capture {
    food_work::Receipt last{};
    unsigned count{};
    static void collect(void* context,const food_work::Receipt& r) noexcept {
        auto& self=*static_cast<Capture*>(context);self.last=r;++self.count;
    }
};
int main(){
    try{
        auto w=std::make_unique<World>();initialize(*w,42);
        auto research=std::make_unique<discovery::State>();
        w->tick=20*ticks_per_year;w->descendant_count=1;w->next_citizen_id=4;
        auto& c=w->descendants[0];c.id=3;c.birth_tick=1;c.parent1=1;c.parent2=2;
        c.x=10;c.y=10;c.personality.fill(50);
        construction::State sites{};storage::State reserve{};cooking::State cooked{};
        const auto tile=construction::location(c);
        for(auto slot:{construction::store,construction::campfire}){
            sites.sites[slot].stage=construction::Stage::complete;
            sites.sites[slot].tile=tile;
            sites.sites[slot].started=10+unsigned(slot);
        }
        sites.sites[construction::campfire].tile=tile+1;
        w->tiles[tile].food=50;w->tiles[tile+1].wood=10;
        auto* h=discovery::insert_holder(*research,c.id);
        check(h!=nullptr,"holder");h->community=0;
        research->community_count=1;research->communities[0].id=7;
        auto& annual=research->communities[0].annual;
        Capture evidence{};food_work::context=&evidence;food_work::sink=Capture::collect;
        check(!storage::deposit(*w,sites,reserve,c,research.get())&&!evidence.count,
              "no knowledge means no deposit");
        annual[discovery::food_storage].level=1;
        check(storage::deposit(*w,sites,reserve,c,research.get())&&
              evidence.last.role==7&&evidence.last.level==1&&reserve.balance==1&&
              w->tiles[tile].food==49&&evidence.last.reserve_tile==tile&&
              evidence.last.reserve_building==sites.sites[construction::store].started&&
              evidence.last.workplace_building==evidence.last.reserve_building,
              "actual storekeeper transfer");
        annual[discovery::heat_drying].level=2;
        check(storage::deposit(*w,sites,reserve,c,research.get())&&
              evidence.last.role==8&&evidence.last.level==2&&
              evidence.last.task==food_work::Task::start_drying&&storage::pending(reserve)==1&&
              w->tiles[tile].food==48&&w->tiles[tile+1].wood==9&&
              evidence.last.workplace_tile==unsigned(tile)+1u&&evidence.last.reserve_tile==tile&&
              evidence.last.workplace_building==sites.sites[construction::campfire].started&&
              evidence.last.reserve_building==sites.sites[construction::store].started,
              "actual preservation costs and receiving reserve");
        w->tick+=storage::batches::drying_time;
        storage::advance_batches(w->tick,reserve);
        check(reserve.dried==1&&reserve.balance==2&&storage::valid(reserve),
              "delayed completion conserves food");
        annual[discovery::cooking].level=3;
        c.hunger=12;c.action=Action::eat;
        cooking::MealPolicy policy{*research,sites,reserve,cooked};
        policy.after_food(*w,c,c);
        check(evidence.count==3&&evidence.last.task==food_work::Task::cook&&
              evidence.last.level==3&&!evidence.last.role&&c.hunger==6&&
              w->tiles[tile+1].wood==8&&!evidence.last.reserve_building&&
              !evidence.last.reserve_tile&&cooking::valid(cooked),"cooking is paid care not employment");
        annual[discovery::cooking].level=0;c.hunger=12;
        policy.after_food(*w,c,c);
        check(evidence.count==3&&c.hunger==12,"lost technology blocks benefit");
        food_work::context=nullptr;food_work::sink=nullptr;
        std::cout<<"PASS food storage, preservation, cooking and loss receipts\n";return 0;
    }catch(const std::exception& e){
        food_work::context=nullptr;food_work::sink=nullptr;
        std::cerr<<"FAIL "<<e.what()<<'\n';return 1;
    }
}
