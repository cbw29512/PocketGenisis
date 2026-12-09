#include "../core/injury_episode_ledger.hpp"
#include "injury_component_cases.hpp"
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
        std::array<unsigned,11> severity_counts{};
        for(unsigned raw=0;raw<1000;++raw){
            ++severity_counts[severity_from_damage(raw,1)];
            check(severity_from_damage(raw,0)==0,"no injury means no severity");
        }
        for(unsigned i=1;i<=10;++i)check(severity_counts[i]==100,"exact D10 face distribution");
        check(!severity_counts[0]&&!severity_from_damage(1000,1),"invalid damage face");
        // Synthetic rows prove the lookup and outcome contract; they are
        // not selected gameplay probabilities or historical medical rates.
        RecoveryRow primitive{},first_aid{},hospital{},future{};
        for(unsigned severity=1;severity<=10;++severity){
            primitive[severity-1]={120*severity,1000-100*severity};
            first_aid[severity-1]={60*severity,1000-70*severity};
            hospital[severity-1]={12*severity,1000-20*severity};
            future[severity-1]={1,999};
        }
        check(!valid_recovery_policy(recovery_policy(primitive,0))&&
              !valid_recovery_policy(recovery_policy(primitive,11)),"D10 bounds");
        check(!valid_recovery_policy({0,10})&&!valid_recovery_policy({1,1000}),
              "invalid recovery policy");
        for(unsigned severity=1;severity<=10;++severity){
            const auto a=recovery_policy(primitive,severity),b=recovery_policy(first_aid,severity),
                c=recovery_policy(hospital,severity),d=recovery_policy(future,severity);
            check(a.duration_ticks==120*severity&&a.winning_faces==1000-100*severity,
                  "exact severity row selected");
            check(a.duration_ticks>=b.duration_ticks&&b.duration_ticks>=c.duration_ticks&&
                  c.duration_ticks>=d.duration_ticks&&a.winning_faces<=b.winning_faces&&
                  b.winning_faces<=c.winning_faces&&c.winning_faces<=d.winning_faces,
                  "medical progression");
            check(!recovery_opportunity(50,20,a.duration_ticks-1,a).eligible,
                  "no premature assessment");
            check(!recovery_opportunity(50,20,a.duration_ticks,a,true).eligible,
                  "no repeated assessment");
            check(!recovery_opportunity(0,20,a.duration_ticks,a).eligible&&
                  !recovery_opportunity(100,20,a.duration_ticks,a).eligible&&
                  !recovery_opportunity(50,0,a.duration_ticks,a).eligible,
                  "no resurrection, excess healing or unknown wound");
            const auto slow=recovery_opportunity(50,20,a.duration_ticks,a),
                aid=recovery_opportunity(50,20,b.duration_ticks,b),
                care=recovery_opportunity(50,20,c.duration_ticks,c),
                advanced=recovery_opportunity(50,20,d.duration_ticks,d);
            for(unsigned roll=0;roll<1000;++roll){
                const auto ra=resolve_recovery(slow,roll),rb=resolve_recovery(aid,roll),
                    rc=resolve_recovery(care,roll),rd=resolve_recovery(advanced,roll);
                check(ra.valid&&rb.valid&&rc.valid&&rd.valid&&
                      ra.restored<=rb.restored&&rb.restored<=rc.restored&&rc.restored<=rd.restored,
                      "matched D1000 medical progression");
                check(rd.health_after==50+rd.restored&&rd.restored<=20&&
                      rd.success==(roll<999),"restore attributed wound only, retain rare failure");
            }
            check(!resolve_recovery(advanced,1000).valid,"invalid die rejected");
        }
        check(resolve_recovery(recovery_opportunity(95,20,1,{1,999}),0).health_after==100,
              "clamp restoration to missing health");
        check(!resolve_recovery({true,50,51,999},0).valid,"forged opportunity rejected");
        // Start from actual common injury arithmetic and the existing D10
        // projection, then evaluate a scheduled, identity-bound assessment.
        const auto hit=resolve({Source::wildlife,100,35,false,false});
        const auto episode=admit_episode(42,99,100,hit,605,first_aid,1,7);
        check(valid_episode(episode)&&episode.severity==7&&episode.due==520&&
              episode.wound_points==35&&episode.winning_faces==510,"admitted episode");
        check(!assess_episode(episode,42,519,65,0).result.valid,"not due");
        check(!assess_episode(episode,43,520,65,0).result.valid,"wrong Pixel");
        check(!assess_episode(episode,42,520,0,0).result.valid,"dead Pixel");
        check(!assess_episode(episode,42,520,65,1000).result.valid,"invalid die");
        const auto success=assess_episode(episode,42,520,55,509);
        check(success.result.valid&&success.result.success&&success.result.health_after==90&&
              success.next.status==EpisodeStatus::recovered&&success.next.event==99,
              "restore attributed injury, not unrelated damage");
        const auto failure=assess_episode(episode,42,520,65,510);
        check(failure.result.valid&&!failure.result.success&&failure.result.health_after==65&&
              failure.next.status==EpisodeStatus::failed,"failed treatment remains unresolved");
        const auto copied=success.next;
        check(!assess_episode(copied,42,521,65,0).result.valid&&
              !assess_episode(failure.next,42,521,65,0).result.valid,"consumed assessment");
        check(!valid_episode(admit_episode(2,99,100,hit,605,first_aid,1,7))&&
              !valid_episode(admit_episode(42,0,100,hit,605,first_aid,1,7))&&
              !valid_episode(admit_episode(42,99,UINT64_MAX,hit,605,first_aid,1,7))&&
              !valid_episode(admit_episode(42,99,100,hit,1000,first_aid,1,7)),
              "invalid identity, tick or severity rejected");
        check(!valid_episode(admit_episode(42,99,100,
              resolve({Source::accident,35,35,false,false}),605,first_aid,1,7))&&
              !valid_episode(admit_episode(42,99,100,
              resolve({Source::disease,100,35,false,false}),605,first_aid,1,7)),
              "fatal and nontraumatic injuries use their existing owners");
        WoundLedger<2> wounds{};unsigned hp=100,ceiling{};
        check(admit_wound(wounds,hp,42,99,100,hit,605,first_aid,1,7)&&hp==65,"first wound");
        auto second=resolve({Source::accident,hp,20,false,false});
        check(admit_wound(wounds,hp,42,100,101,second,205,hospital,2,7)&&hp==45,"second wound");
        check(healing_ceiling(wounds,hp,ceiling)&&ceiling==45,"both wounds reserved");
        check(!admit_wound(wounds,hp,42,101,102,resolve({Source::violence,hp,1,false,false}),0,future,3,7)&&hp==45,"full ledger rejects before damage");
        hp=40; // Five unrelated deprivation points.
        check(healing_ceiling(wounds,hp,ceiling)&&ceiling==45,"unrelated damage can heal");
        check(!assess_wound(wounds,hp,42,99,519,0).result.valid&&hp==40,"not due");
        check(assess_wound(wounds,hp,42,100,520,0).result.success&&hp==60&&wounds.count==1,"heal second wound only");
        check(healing_ceiling(wounds,hp,ceiling)&&ceiling==65,"remaining wound reserved");
        check(!assess_wound(wounds,hp,42,100,521,0).result.valid,"no duplicate recovery");
        check(!admit_wound(wounds,hp,42,100,101,resolve({Source::accident,hp,1,false,false}),0,future,3,7),"retired event rejected");
        check(assess_wound(wounds,hp,42,99,520,999).result.valid&&hp==60&&wounds.count==1,"failed wound remains reserved");
        check(!assess_wound(wounds,hp,42,99,521,0).result.valid,"failed wound cannot reroll");
        check(!healing_ceiling(wounds,66,ceiling),"forged excess healing rejected");
        injury_component_cases::run(check);
        std::cout<<"PASS shared injury arithmetic, cause receipt, protection and legacy equivalence\n";
        return 0;
    }catch(const std::exception& error){
        std::cerr<<"FAIL injury: "<<error.what()<<'\n';return 1;
    }
}
