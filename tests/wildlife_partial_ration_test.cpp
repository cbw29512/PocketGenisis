#define PG_WILDLIFE_BUDGET_PROBE
#define PG_WILDLIFE_PARTIAL_RATION_PROBE
#define PG_WILDLIFE_CAUSE_EVIDENCE
#include "wildlife.hpp"
#include <iostream>
#include <stdexcept>
using namespace genesis;
using namespace genesis::wildlife;
int main(){
    try{
        unsigned full=0,partial=0,empty=0;
        for(unsigned step=1;step<=48;++step){
            full+=budget::ration_loss(1,cattle,2,2,step*600,0);
            partial+=budget::ration_loss(1,cattle,1,2,step*600,0);
            empty+=budget::ration_loss(1,cattle,0,2,step*600,0);
        }
        if(full!=0||partial!=2||empty!=6)
            throw std::runtime_error("fractional mortality rates incorrect");
        WildlifeTile t{};Tile r{};Totals out{};
        t.count[cattle]=1;r.food=1;r.water=2;
        budget::pulse(t,r,out,600,0);
        if(r.food||r.water||out.food!=1||out.water!=2)
            throw std::runtime_error("actual partial resource intake not conserved");
        if(out.deaths!=1u-t.count[cattle]||out.by_species[cattle].food!=out.deaths)
            throw std::runtime_error("mortality accounting incorrect");
        std::cout<<"PASS: partial rations and actual resource conservation\n";
        return 0;
    }catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<'\n';return 1;}
}
