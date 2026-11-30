#define PG_WILDLIFE_BUDGET_PROBE
#define PG_ROOTED_FORAGE_PROBE
#define PG_WILDLIFE_CONDITION_PROBE
#define PG_WILDLIFE_AGE_PROBE
#define PG_WILDLIFE_SPECIES_CLOCK_PROBE
#include "wildlife.hpp"
#include <iostream>
#include <stdexcept>
using namespace genesis;
using namespace genesis::wildlife;
static void check(bool b,const char* why){if(!b)throw std::runtime_error(why);}
int main(){
    try{
        WildlifeTile a{},b{};
        a.count[rabbit]=8;a.young[rabbit]=4;a.older_young[rabbit]=2;
        condition::move(a,b,rabbit,4);
        check(a.count[rabbit]==4&&b.count[rabbit]==4&&
              a.young[rabbit]==2&&b.young[rabbit]==2&&
              a.older_young[rabbit]==1&&b.older_young[rabbit]==1,
              "migration preserves both age cohorts");
        condition::remove(a,rabbit,4);
        check(!a.young[rabbit]&&!a.older_young[rabbit],"extinction clears young");
        age::mature(b,rabbit,10800);
        check(age::adults(b,rabbit)==2&&b.older_young[rabbit]==2,"first age boundary");
        age::mature(b,rabbit,21600);
        check(age::adults(b,rabbit)==4,"second age boundary");
        WildlifeTile t{};Tile r{};Totals out{};
        t.count[rabbit]=4;t.young[rabbit]=4;t.food_reserve[rabbit]=12;
        t.water_reserve[rabbit]=4;t.forage_stock=100;r.water=100;
        budget::pulse(t,r,out,3000,0); // rabbit breeding clock, no mature animals
        check(!out.births&&t.count[rabbit]==4,"young cannot breed");
        check(!age::recruits(1,64,rabbit,3000,0),"one adult cannot reproduce");
        check(age::recruits(4,64,rabbit,3000,0)==3,"existing expected recruitment");
        unsigned born=0;
        for(unsigned i=0;i<6000;++i)born+=age::recruits(2,64,deer,43200,i);
        check(born>2700&&born<3300,"fractional rounding does not force one birth per pair");
        std::cout<<"PASS: juvenile maturation, movement, extinction and adult-only recruitment\n";
        return 0;
    }catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<'\n';return 1;}
}
