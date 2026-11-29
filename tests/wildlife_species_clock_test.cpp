#define PG_WILDLIFE_SPECIES_CLOCK_PROBE
#include "wildlife_breeding.hpp"
#include <iostream>
#include <stdexcept>
using namespace genesis;
using namespace genesis::wildlife;
int main(){
    try{
        for(std::size_t k=0;k<species_count;++k){
            unsigned opportunities=0;
            for(std::uint64_t tick=600;tick<=86400;tick+=600){
                const auto due=breeding_due(k,tick,0);
                for(const auto tile:{1u,17u,5999u}){
                    if(breeding_due(k,tick,tile)!=due)
                        throw std::runtime_error("migration changes breeding clock");
                }
                opportunities+=due;
            }
            if(opportunities!=86400/breeding_candidate[k].opportunities_ticks)
                throw std::runtime_error("unexpected breeding opportunity count");
        }
        std::cout<<"PASS: moving populations cannot gain breeding opportunities from tile phases\n";
        return 0;
    }catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<'\n';return 1;}
}
