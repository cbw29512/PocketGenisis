#define PG_WILDLIFE_BUDGET_PROBE
#define PG_WILDLIFE_PARTIAL_RATION_PROBE
#define PG_ROOTED_FORAGE_PROBE
#define PG_WILDLIFE_CONDITION_PROBE
#define PG_WILDLIFE_ACCESS_PROBE
#include "wildlife.hpp"
#include <iostream>
#include <memory>
#include <stdexcept>
using namespace genesis;
using namespace genesis::wildlife;
static void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
int main(){
    try{
        budget::Shares request{},maintenance{},urgent{};
        request[deer]=8;request[cattle]=8;
        maintenance[deer]=4;maintenance[cattle]=4;
        urgent[cattle]=4;
        auto a=budget::allocate_condition(request,maintenance,urgent,4,0);
        check(a[cattle]==4&&!a[deer],"urgent hydration before reserves");
        a=budget::allocate_condition(request,maintenance,urgent,8,0);
        check(a[cattle]==4&&a[deer]==4,"maintenance before refilling");
        Tile receiver{},donor{};donor.water=9;
        check(access::draw(receiver,donor,7,4)==5&&receiver.water==5&&donor.water==4,
              "neighbor transfer conserves water and resident demand");
        check(!access::draw(receiver,donor,7,4),"no available surplus");
        auto world=std::make_unique<World>();auto wild=std::make_unique<Wildlife>();
        world->tick=600;wild->tiles[0].count[cattle]=4;
        world->tiles[1].water=10;wild->tiles[1].count[deer]=4;
        Totals totals{};
        access::drinking_excursions(*world,*wild,totals);
        check(world->tiles[0].water==6&&world->tiles[1].water==4&&totals.water_excursion==6,
              "actual neighbor water used by thirsty cohort");
        std::cout<<"PASS: maintenance priority and finite neighboring water\n";return 0;
    }catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<'\n';return 1;}
}
