#define PG_WINTER_FORAGE_PROBE
#include "terrain_renewal.hpp"
#include <iostream>
#include <memory>
#include <stdexcept>
using namespace genesis;
int main(){
    try{
        auto terrain=std::make_unique<terrain_probe::State>();
        auto sites=std::make_unique<construction::State>();
        auto wild=std::make_unique<wildlife::Wildlife>();
        const terrain_renewal::Policy policy{*terrain,{*sites},*wild};
        using B=terrain_probe::Biome;
        const auto check=[&](B biome,unsigned expected,bool built){
            terrain->cells[0].biome=biome;wild->developed[0]=built;
            Tile t{};Production p{};
            for(unsigned pulse=1;pulse<=100;++pulse)
                terrain_renewal::renew_tile(t,p,0,32400+pulse*60,0,0,0,policy);
            if(t.food!=expected||p.food!=expected)
                throw std::runtime_error("unexpected winter food renewal");
        };
        check(B::forest,35,false);check(B::lowland,20,false);
        check(B::grassland,10,false);check(B::dryland,0,false);
        check(B::forest,0,true);
        std::cout<<"PASS: seasonal forage, biome variation and developed land restriction\n";
        return 0;
    }catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<'\n';return 1;}
}
