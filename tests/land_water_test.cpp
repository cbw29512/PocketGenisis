#include "land_water.hpp"
#include <iostream>
#include <stdexcept>
using namespace genesis;
int main(){
    try{
        const auto dry=land_water::supply(20,0);
        const auto plain=land_water::supply(130,0);
        const auto moist=land_water::supply(210,0);
        const auto river=land_water::supply(130,hydrology::channel_threshold);
        if(!dry.recharge_percent||plain.recharge_percent<=dry.recharge_percent||
           moist.recharge_percent<=plain.recharge_percent||
           river.recharge_percent<=plain.recharge_percent||
           river.capacity<=plain.capacity||river.capacity>100)
            throw std::runtime_error("Invalid diffuse water supply ordering");
        std::cout<<"PASS: non-channel recharge, moisture gradients and channel bonus\n";
        return 0;
    }catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<'\n';return 1;}
}
