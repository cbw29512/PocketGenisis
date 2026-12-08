#include "../core/human_wildlife_encounter.hpp"
#include <iostream>
#include <stdexcept>

namespace wild=genesis::wildlife;
namespace enc=wild::human_encounter;
static void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
int main(){
    try{
        enc::Exposure e{};
        e.admitted_annual_scope=true;
        check(enc::opportunity(e).winning_faces==0,"empty habitat cannot encounter");
        e.animals[wild::bear]=50;
        auto p=enc::opportunity(e);
        check(p.valid&&p.winning_faces==50,"50 bears mean 50 winning faces");
        unsigned encounters=0;
        for(unsigned i=0;i<1000;++i)
            encounters+=enc::resolve(e,i,0,0).outcome==enc::Outcome::threat;
        check(encounters==50,"exact wilderness d1000 coverage");
        e.animals[wild::rabbit]=10;
        check(enc::opportunity(e).winning_faces==60,"one combined local gate");
        unsigned rabbits=0,bears=0;
        for(unsigned i=0;i<60;++i){
            const auto result=enc::resolve(e,0,i,50);
            rabbits+=result.species==wild::rabbit;
            bears+=result.species==wild::bear;
        }
        check(rabbits==10&&bears==50,"species tickets reflect actual stock");
        for(unsigned k=0;k<wild::species_count;++k){
            e.animals.fill(0);e.animals[k]=1;
            for(unsigned i=0;i<100;++i){
                const auto result=enc::resolve(e,0,0,i);
                // Independent previous branch rules; every species and face.
                using O=enc::Outcome;
                const auto species=static_cast<wild::Species>(k);
                const auto old=i<15?(enc::dangerous(species)?O::threat:O::animal_departure):
                    i<25?O::retreat:i<35?(enc::hunting_candidate(species)?O::hunt_opportunity:O::animal_departure):
                    i<45?O::animal_departure:i<65?O::peaceful_observation:
                    i<75?O::learning_opportunity:i<85?O::tracks:i<95?O::behavior_observation:
                    i<99?(enc::taming_candidate(species)?O::taming_opportunity:O::behavior_observation):O::exceptional;
                check(result.outcome==old,"all legacy encounter faces preserved");
                check(result.outcome!=enc::Outcome::invalid&&
                      result.outcome!=enc::Outcome::none&&
                      unsigned(result.species)==k,"valid species outcome");
                check(result.outcome!=enc::Outcome::threat||enc::dangerous(result.species),
                      "non-dangerous species received threat");
                check(result.outcome!=enc::Outcome::hunt_opportunity||enc::hunting_candidate(result.species),
                      "unsupported harvest proposal");
                check(result.outcome!=enc::Outcome::taming_opportunity||enc::taming_candidate(result.species),
                      "unsupported taming proposal");
            }
        }
        e.animals.fill(0);e.animals[wild::rabbit]=1;
        check(enc::resolve(e,0,0,30).outcome==enc::Outcome::hunt_opportunity,"hunt proposal");
        check(enc::resolve(e,0,0,70).outcome==enc::Outcome::learning_opportunity,"learning proposal");
        check(enc::resolve(e,0,0,98).outcome==enc::Outcome::taming_opportunity,"taming proposal");
        check(enc::resolve(e,0,0,99).outcome==enc::Outcome::exceptional,"exceptional proposal");
        e.scope=enc::Scope::protected_settlement;
        e.animals[wild::bear]=50;
        check(enc::opportunity(e).winning_faces==1,"settlement scope only one winning face");
        check(enc::resolve(e,1,0,0).outcome==enc::Outcome::none,"settlement boundary");
        e.animals.fill(0);
        check(enc::opportunity(e).winning_faces==0,"no incursion without wildlife");
        e.animals[wild::bear]=50;e.scope=enc::Scope::eden;
        check(enc::opportunity(e).winning_faces==0,"Eden protected");
        e.scope=enc::Scope::wilderness;e.admitted_annual_scope=false;
        check(enc::opportunity(e).winning_faces==0,"unadmitted scope cannot roll");
        e.admitted_annual_scope=true;
        check(enc::resolve(e,1000,0,0).outcome==enc::Outcome::invalid,"invalid gate");
        check(enc::resolve(e,0,50,0).outcome==enc::Outcome::invalid,"invalid species ticket");
        check(enc::resolve(e,0,0,100).outcome==enc::Outcome::invalid,"invalid outcome");
        e.animals[wild::bear]=wild::group_limit+1;
        check(!enc::opportunity(e).valid,"reject impossible tile count");
        std::cout<<"PASS wildlife encounter gate, species selection, outcome eligibility and protected scopes\n";
        return 0;
    }catch(const std::exception& error){
        std::cerr<<"FAIL wildlife encounter: "<<error.what()<<'\n';return 1;
    }
}
