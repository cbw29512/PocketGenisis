#include "../tools/lab_ecology_baseline.hpp"
#include <iostream>
#include <limits>
#include <stdexcept>
using namespace genesis::lab::ecology_evidence;
static void check(bool ok,const char* message){if(!ok)throw std::runtime_error(message);}
int main(){
    try{
        std::uint64_t initial{};
        check(rooted_initial(80,10,20,10,initial)&&initial==100,
              "resumed rooted forage baseline was not reconstructed");
        check(rooted_valid(initial,80,10,20,10),"rooted forage conservation rejected valid state");
        check(!rooted_valid(initial+1,80,10,20,10),"rooted forage accepted an altered baseline");
        check(!rooted_initial(1,9,0,0,initial),"rooted forage accepted impossible growth");
        check(!rooted_initial(std::numeric_limits<std::uint64_t>::max(),0,1,0,initial),
              "rooted forage accepted counter overflow");
        check(population_initial(50,10,7,3,initial)&&initial==50,
              "resumed species population baseline was not reconstructed");
        check(population_valid(initial,50,10,7,3),"species conservation rejected valid state");
        check(!population_valid(initial+1,50,10,7,3),"species ledger accepted altered baseline");
        check(!population_initial(0,1,0,0,initial),"species ledger accepted impossible births");
        std::uint64_t deaths{};
        check(wildlife_deaths(1,2,3,4,5,6,7,deaths)&&deaths==28,
              "species death causes were not reconciled");
        check(!wildlife_deaths(std::numeric_limits<std::uint64_t>::max(),1,0,0,0,0,0,deaths),
              "species death counter overflow was accepted");
        std::cout<<"PASS resumable ecology baseline reconstruction and conservation\n";
        return 0;
    }catch(const std::exception& e){std::cerr<<"FAIL ecology baseline: "<<e.what()<<'\n';return 1;}
}
