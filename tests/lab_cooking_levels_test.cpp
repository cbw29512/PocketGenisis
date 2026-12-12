#define PG_LAB_MVP_WIRING_EXPERIMENT
#define PG_CONFLICT_GATE_FACES 500
#define PG_CONFLICT_ESCALATION_FACES 500
#define PG_CONFLICT_MAX_DAMAGE 100
#include "../tools/lab_full_profile.hpp"
#include "../storage/lab_infrastructure_component.hpp"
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
        food_work::Receipt receipt{};food_work::context=&receipt;food_work::sink=receive;
        for(unsigned level=1;level<=5;++level){
            auto s=std::make_unique<integrated::State>();auto& w=s->world;auto& k=s->knowledge;
            w.tick=20*ticks_per_year;w.descendant_count=1;w.next_citizen_id=4;
            auto& c=w.descendants[0];c.id=3;c.birth_tick=1;c.health=100;c.x=10;c.y=10;
            c.personality.fill(50);c.birth_personality=c.personality;
            auto* holder=d::insert_holder(k,c.id);check(holder!=nullptr,"actual holder");
            holder->community=0;holder->known=d::tech_bit(d::cooking);
            k.community_count=1;k.communities[0].id=1;k.next_community=2;
            auto* learned=d::reserve_annual(k,0,d::cooking);
            check(learned!=nullptr,"actual retained cooking");learned->level=learned->historical_max=level;
            const auto tile=construction::location(c);
            auto& fire=s->sites.sites[construction::campfire];fire.stage=construction::Stage::complete;
            fire.tile=tile;fire.work=construction::blueprints[construction::campfire].work;
            fire.started=1;fire.finished=fire.last_work=2;
            auto& stock=w.tiles[tile];stock.food=60;stock.wood=60;
            cooking::MealPolicy meal{k,s->sites,s->reserve,s->cooked};
            unsigned credit=0,extra=0;
            for(unsigned i=0;i<50;++i){
                ++w.tick;c.hunger=24;c.thirst=0;c.action=Action::idle;
                const auto prior=credit;const auto total=credit+600*level;
                const auto benefit=total/10000;credit=total%10000;extra+=benefit;
                check(consume_with_reserve(w,c,c,false,meal)&&c.hunger==6-benefit&&
                      stock.food==59-i&&stock.wood==59-i&&
                      s->cooked.benefit_credit==credit&&s->cooked.extra_relief==extra&&
                      receipt.task==food_work::Task::cook&&receipt.level==level&&
                      receipt.cooking_credit_before==prior&&receipt.cooking_credit_after==credit&&
                      cooking::valid(s->cooked),"actual paid cooking across every retained level");
                if(i==16){
                    const auto bytes=codec::encode_external(*s);
                    auto saved=codec::decode(bytes,w,k);codec::install(*s,*saved);
                    check(codec::encode_external(*s)==bytes&&s->cooked.benefit_credit==credit,
                          "fractional benefit survives exact infrastructure checkpoint");
                }
            }
            check(s->cooked.extra_relief==3*level&&s->cooked.relief==300+3*level&&
                  s->cooked.meals==50&&!s->cooked.benefit_credit,"aggregate exact +1% per level");
            ++w.tick;c.hunger=18;c.action=Action::idle;
            check(consume_with_reserve(w,c,c,false,meal)&&!c.hunger&&!s->cooked.benefit_credit&&
                  stock.food==9&&stock.wood==9,"capped hunger cannot accrue unused benefit");
            ++w.tick;stock.wood=0;c.hunger=24;c.action=Action::idle;
            check(consume_with_reserve(w,c,c,false,meal)&&c.hunger==12&&
                  s->cooked.meals==51&&stock.food==8&&!s->cooked.benefit_credit,"unfunded meal receives no bonus");
            s->cooked.benefit_credit=10000;
            bool rejected=false;try{(void)codec::encode_external(*s);}catch(const std::exception&){rejected=true;}
            check(rejected,"invalid fractional carry refused");
        }
        food_work::sink=nullptr;food_work::context=nullptr;
        std::cout<<"PASS actual cooking fuel/food, fractional five-level scale, cap and checkpoint\n";
    }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
}
