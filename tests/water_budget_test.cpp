#include "water_budget.hpp"
#include <iostream>
#include <stdexcept>
using namespace genesis;
static void check(unsigned initial,unsigned cap,unsigned incoming,unsigned demand,
                  unsigned final,unsigned evaporation,unsigned overflow){
    auto stock=static_cast<std::uint16_t>(initial);
    const auto f=water_budget::advance(stock,cap,incoming,demand);
    if(stock!=final||f.evaporated!=evaporation||f.overflow!=overflow||
       f.incoming!=f.stored+f.overflow||
       initial+f.incoming!=unsigned(stock)+f.evaporated+f.overflow)
        throw std::runtime_error("Water mass balance failed");
}
int main(){
    try{
        check(0,100,15,0,15,0,0); // rain on empty land
        check(80,100,40,5,100,5,15); // limited storage
        check(3,100,0,10,0,3,0); // genuine drought
        check(120,100,10,0,120,0,10); // preserve existing transferred stock
        check(65535,65535,5,0,65535,0,5);
        std::cout<<"PASS: water input, storage, evaporation, overflow and depletion\n";
        return 0;
    }catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<'\n';return 1;}
}
