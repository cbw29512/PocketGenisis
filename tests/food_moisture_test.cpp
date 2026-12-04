#define PG_HOUSING_PROBE
#define PG_AGRICULTURE_PROBE
#define PG_IRRIGATION_PROBE
#define PG_MULTI_FIELD_PROBE
#define PG_CROP_LOSS_PROBE
#define PG_LIVESTOCK_PROBE
#define PG_FOOD_MOISTURE_PROBE
#include "livestock_integration.hpp"
#include <iostream>
#include <memory>
#include <stdexcept>
using namespace genesis;
namespace h=hydration;
static void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
int main(){
    try{
        auto w=std::make_unique<World>();initialize(*w,42);
        auto wild=std::make_unique<wildlife::Wildlife>();
        auto fish=std::make_unique<freshwater::State>();
        discovery::State research{};construction::State sites{};
        storage::State reserve{};cooking::State cooked{};wildlife::Totals totals{};
        const wildlife::MealPolicy food{{research,sites,reserve,cooked},*wild,totals,fish.get()};
        auto& p=w->founders[0];const auto tile=construction::location(p);
        w->tiles[tile].food=0;w->tiles[tile].water=20;
        fish->cells[tile]={1,2,0};fish->initial=2;
        p.hunger=12;p.thirst=10;p.action=Action::idle;
        check(consume_with_reserve(*w,p,p,false,food),"paid fresh fish meal");
        check(p.action==Action::eat&&p.hunger==0&&p.thirst==7&&
              fish->cells[tile].fish==1&&fish->caught==1&&w->tiles[tile].water==20,
              "one actual fish, intrinsic moisture, no extra drinking-water debit");
        p.hunger=12;p.thirst=1;p.action=Action::idle;
        check(consume_with_reserve(*w,p,p,false,food)&&p.thirst==0&&fish->caught==2,
              "relief saturates at zero");
        p.hunger=12;p.thirst=10;p.action=Action::idle;
        check(!consume_with_reserve(*w,p,p,false,food)&&p.thirst==10&&fish->caught==2,
              "no meal, no moisture");
        w->tiles[tile].food=1;
        check(consume_with_reserve(*w,p,p,false,food)&&p.thirst==10&&
              !w->tiles[tile].food,"untyped stock cannot invent moisture");
        p.thirst=12;p.action=Action::idle;
        check(consume_with_reserve(*w,p,p,true,food)&&p.thirst==0&&
              w->tiles[tile].water==19,"ordinary drinking still pays one unit");
        check(h::moisture_points(h::MealSource::dried)==0&&
              h::after_paid_meal(p,h::MealSource::freshly_caught_fish)==0,
              "dry ration and nonmeal guard");
        check(freshwater::valid(*fish),"fish ledger conserved");
        std::cout<<"PASS paid fresh-food hydration, zero stock, saturation and unchanged drinking\n";
        return 0;
    }catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}
}
