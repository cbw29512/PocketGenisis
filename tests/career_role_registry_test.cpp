#include "../core/career_role_registry.hpp"
#include <iostream>
#include <stdexcept>
namespace r=genesis::career::registry;
using genesis::Citizen;
using genesis::ticks_per_year;
static void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
int main(){
    try{
        Citizen worker{};worker.id=3;worker.birth_tick=1;worker.personality.fill(50);
        const auto age=1+18*ticks_per_year;
        unsigned count=0;
        const auto assign=[&]() noexcept {++count;return true;};
        for(auto role:{r::Role::shelter_maintainer,r::Role::builder,r::Role::researcher,r::Role::farmer,r::Role::farm_logistics,r::Role::livestock_handler,r::Role::storekeeper,r::Role::food_preserver}){
            check(!r::admit_project(role,worker,age-1,assign),"child rejected");
            check(r::admit_project(role,worker,age,assign),"adult admitted");
        }
        check(count==8,"one owner commitment per project");
        using genesis::career::Opportunity;
        for(auto state:{Opportunity::not_established,Opportunity::temporarily_blocked,
                        Opportunity::permanently_closed})
            check(!r::admit_project(r::Role::builder,worker,age,assign,state),
                  "discovery or unavailable deployment cannot open job");
        check(!r::admit_project(static_cast<r::Role>(999),worker,age,assign),"unregistered role");
        worker.health=0;
        check(!r::admit_project(r::Role::builder,worker,age,assign),"dead worker");
        worker.health=100;worker.id=1;
        check(!r::admit_project(r::Role::researcher,worker,age,assign),"founder excluded");
        check(count==8,"rejection does not invoke owner");
        std::cout<<"PASS executable career registry admission\n";return 0;
    }catch(const std::exception& error){
        std::cerr<<"FAIL career registry: "<<error.what()<<'\n';return 1;
    }
}
