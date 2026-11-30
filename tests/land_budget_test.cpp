#include "land_budget.hpp"
#include "world.hpp"
#include <iostream>
#include <stdexcept>
using namespace genesis::land_budget;
static void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
int main(){
    try{
        static_assert(genesis::width==100&&genesis::height==60);
        static_assert(std::uint64_t(genesis::width)*genesis::height*cell_area_m2==6000000000ULL);
        Budget tile{};
        check(!tile.reserve(Use::structure,1),"unqualified land cannot be built on");
        check(!tile.set_usable(cell_area_m2+1),"area beyond tile rejected");
        check(tile.set_usable(600000),"fixture: 60% usable ground");
        check(tile.reserve(Use::structure,100)&&tile.reserve(Use::structure,5000),
              "multiple structures share tile area");
        check(tile.reserve(Use::agriculture,550000)&&tile.reserve(Use::transport,44900),
              "different uses share finite land");
        check(tile.occupied()==600000&&tile.free()==0,"exact area conservation");
        check(!tile.reserve(Use::other,1)&&!tile.set_usable(599999),
              "no overbooking or implicit destruction");
        check(!tile.release(Use::structure,5101)&&!tile.reserve(static_cast<Use>(255),1),
              "invalid changes rejected");
        check(tile.transfer(Use::agriculture,Use::structure,1000)&&tile.free()==0,
              "repurpose land without duplicating it");
        check(tile.release(Use::structure,6100)&&tile.free()==6100,
              "qualified clearing releases area");
        check(tile.set_usable(595000)&&tile.free()==1100,"reduce only genuinely free area");
        check(!tile.transfer(Use::other,Use::transport,1)&&!tile.release(Use::other,0),
              "invalid transfers and zero actions rejected");
        check(tile.occupied()+tile.free()==tile.usable(),"final accounting invariant");
        std::cout<<"PASS: 1 km tile scale, shared finite land and atomic budget changes\n";
        return 0;
    }catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<'\n';return 1;}
}
