#define PG_HOUSING_PROBE
#include "settlement_cluster.hpp"
#include <iostream>
#include <stdexcept>
using namespace genesis;
using namespace genesis::settlement_view;
int main(){
    try{
        construction::State s{};
        const auto put=[&](unsigned slot,std::uint16_t tile){
            s.sites[slot].stage=construction::Stage::complete;s.sites[slot].tile=tile;
        };
        put(0,101);put(1,102);put(2,202);put(3,101);put(4,303);
        put(5,399);put(6,400);
        SiteCluster result{};
        if(!cluster(s,101,result)||result.count!=3||result.tiles[0]!=101||
            result.tiles[1]!=102||result.tiles[2]!=202)
            throw std::runtime_error("connected footprint and duplicate tile");
        if(!cluster(s,399,result)||result.count!=1)
            throw std::runtime_error("row wrap");
        if(cluster(s,5999,result)||result.count!=1)
            throw std::runtime_error("missing anchor atomic rejection");
        s.sites[0].tile=6000;
        if(cluster(s,399,result)||result.count!=1)
            throw std::runtime_error("invalid tile atomic rejection");
        std::cout<<"PASS: actual connected construction tiles, no row wrap or duplicate area\n";
        return 0;
    }catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<'\n';return 1;}
}
