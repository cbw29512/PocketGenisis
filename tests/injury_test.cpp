#include "../core/injury.hpp"
#include <algorithm>
#include <iostream>
#include <stdexcept>

using namespace genesis::injury;
static void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
int main(){
    try{
        for(unsigned source=0;source<=unsigned(Source::disaster);++source){
            for(unsigned health=1;health<=100;++health){
                for(unsigned damage=0;damage<=200;++damage){
                    for(bool immortal:{false,true}){
                        const auto s=static_cast<Source>(source);
                        const auto hit=resolve({s,health,damage,immortal,false});
                        const auto expected=unsigned(std::max(immortal?1:0,int(health)-int(damage)));
                        check(hit.source==s&&hit.health_before==health&&hit.health_after==expected,
                              "legacy arithmetic or source changed");
                        check(hit.damage==health-expected,"health conservation");
                        check((hit.outcome==Outcome::fatal)==(expected==0),"fatal attribution");
                        check((hit.outcome==Outcome::injured)==(expected>0&&expected<health),
                              "nonfatal injury attribution");
                        check((hit.outcome==Outcome::unchanged)==(expected==health),"unchanged attribution");
                        const auto protected_hit=resolve({s,health,damage,immortal,true});
                        check(protected_hit.outcome==Outcome::protected_target&&
                              protected_hit.health_after==health&&!protected_hit.damage,
                              "protected citizen damaged");
                    }
                }
            }
        }
        const auto dead=resolve({Source::wildlife,0,100,false,false});
        check(dead.outcome==Outcome::already_dead&&!dead.damage,"dead target damaged twice");
        check(resolve({Source::accident,101,1,false,false}).outcome==Outcome::invalid,"invalid health");
        check(resolve({static_cast<Source>(255),100,1,false,false}).outcome==Outcome::invalid,"invalid source");
        check(resolve({Source::violence,10,~0u,false,false}).damage==10,"large damage overflow");
        std::cout<<"PASS shared injury arithmetic, cause receipt, protection and legacy equivalence\n";
        return 0;
    }catch(const std::exception& error){
        std::cerr<<"FAIL injury: "<<error.what()<<'\n';return 1;
    }
}
