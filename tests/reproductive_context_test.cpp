#include "../core/reproductive_context.hpp"
#include <iostream>
#include <stdexcept>
namespace c=genesis::reproductive_context;
static void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
int main(){
    try{
        const c::Context oasis{18,100,0,0,0,100,100,100,0,true,false,true,{{50,50,100,50,100,50}}};
        auto a=c::assess(oasis);
        check(a.valid&&a.target==100,"healthy safe young adult");
        auto different=oasis;different.personality[2]=0;different.personality[4]=0;
        check(c::assess(different).target==60,"same environment, distinct personality");
        different.personality[2]=50;different.personality[4]=50;
        check(c::assess(different).target==80,"middle affinity");
        different.personality[0]=101;
        check(!c::assess(different).valid,"invalid inherited trait");
        auto desert=oasis;desert.water_security=5;desert.safety=20;desert.thirst=80;
        const auto d=c::assess(desert);
        check(d.target==5&&d.survival_pressure==95,"water scarcity dominates");
        auto desert_peer=desert;desert_peer.personality[2]=0;desert_peer.personality[4]=0;
        check(c::assess(desert_peer).target==3,"personality cannot cancel water scarcity");
        auto older=oasis;older.age_years=50;older.health=30;
        const auto old=c::assess(older);
        check(old.target<a.target&&old.target<15,"age and ill health lower motivation");
        auto hazard=oasis;hazard.immediate_danger=true;
        check(c::assess(hazard).target==0,"immediate danger");
        auto child=oasis;child.adult=false;child.age_years=12;
        check(c::assess(child).target==0,"adult-only");
        auto care=oasis;care.care_pressure=100;
        check(c::assess(care).target==50,"care competes with motivation");
        auto unknown=oasis;unknown.evidence_complete=false;
        check(!c::assess(unknown).valid&&c::next_drive(40,c::assess(unknown))==40,
              "unknown is not safe or unsafe");
        auto bad=oasis;bad.water_security=101;
        check(!c::assess(bad).valid,"invalid meter");
        for(unsigned drive=0;drive<=100;++drive){
            check(c::next_drive(drive,a)<=100&&c::next_drive(drive,d)<=100,
                  "bounded drive");
            if(drive<100)check(c::next_drive(drive,a)>drive,"recovery under good conditions");
            if(drive>5)check(c::next_drive(drive,d)<drive,"scarcity reduces drive");
        }
        check(c::candidate_faces(100,100)==950&&c::candidate_faces(100,5)==47&&
              c::candidate_faces(0,100)==0,"limiting partner and bounded odds");
        std::cout<<"PASS contextual reproductive drive, safety, age, care and candidate odds\n";
        return 0;
    }catch(const std::exception& error){
        std::cerr<<"FAIL contextual reproductive drive: "<<error.what()<<'\n';return 1;
    }
}
