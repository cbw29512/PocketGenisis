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
        // Synthetic policies exercise the mechanism, not calibrated medical rates.
        constexpr RecoveryPolicy primitive{120,1,10}, first_aid{60,2,100},
            hospital{12,5,800}, advanced{1,100,999};
        check(!recovery_opportunity(50,119,primitive).eligible,"no early natural recovery");
        check(!recovery_opportunity(0,120,advanced).eligible,"no resurrection");
        check(!recovery_opportunity(100,120,advanced).eligible,"no excess recovery");
        check(!recovery_opportunity(50,0,advanced).eligible,"no zero-time opportunity");
        check(!recovery_opportunity(50,120,{0,1,10}).eligible&&
              !recovery_opportunity(50,120,{1,101,10}).eligible&&
              !recovery_opportunity(50,120,{1,1,1000}).eligible,"invalid policy rejected");
        for(unsigned health=1;health<100;++health){
            const auto slow=recovery_opportunity(health,120,primitive);
            const auto aid=recovery_opportunity(health,120,first_aid);
            const auto care=recovery_opportunity(health,120,hospital);
            const auto future=recovery_opportunity(health,120,advanced);
            for(unsigned roll=0;roll<1000;++roll){
                const auto a=resolve_recovery(slow,roll),b=resolve_recovery(aid,roll),
                    c=resolve_recovery(care,roll),d=resolve_recovery(future,roll);
                check(a.valid&&b.valid&&c.valid&&d.valid&&
                      a.restored<=b.restored&&b.restored<=c.restored&&c.restored<=d.restored&&
                      d.health_after<=100,"recovery progression and bounded health");
                check(d.health_after==health+d.restored&&d.success==(roll<999),
                      "advanced recovery retains rare failure");
            }
            check(!resolve_recovery(future,1000).valid,"invalid die rejected");
        }
        check(!resolve_recovery({true,50,51,999},0).valid,"forged opportunity rejected");
        std::cout<<"PASS shared injury arithmetic, cause receipt, protection and legacy equivalence\n";
        return 0;
    }catch(const std::exception& error){
        std::cerr<<"FAIL injury: "<<error.what()<<'\n';return 1;
    }
}
