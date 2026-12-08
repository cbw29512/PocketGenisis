#include "../core/career_employment_lifecycle.hpp"
#include <iostream>
#include <stdexcept>
namespace c=genesis::career;
namespace e=c::employment;
namespace s=c::selection;
namespace p=genesis::personality_policy;
static void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
int main(){
    try{
        // Synthetic future role, deliberately not a live programmer registry ID.
        std::array<e::Slot,2> slots{{{1,{1,1},0,0,true},{2,{10,0},1,0,true}}};
        std::array<s::Option,2> offers{{{1,p::Intent::work,{},50,true,true,false},
                                       {2,p::Intent::research,{},50,true,true,true}}};
        const p::Traits traits{{50,50,50,50,50,50}};
        unsigned receipts=0;
        const auto reserve=[&](e::Entry) noexcept {++receipts;return true;};
        e::State applicant{},worker{1,e::Status::employed,0,{}};
        c::TechnologyEvidence tech{};
        slots[1].technology=c::opportunity(tech);
        const auto apply=[&](e::State& person) noexcept {
            return e::admit(slots,person,3,100,0,18,100,true,true,
                            offers,traits,s::no_roll,reserve);
        };
        check(!apply(applicant),"no computing role before its technology exists");
        tech.retained_knowledge=true;tech.executable_role=true;
        slots[1].technology=c::opportunity(tech);
        check(!apply(applicant),"knowledge alone creates no job");
        tech.operational_facility=true;tech.reachable=true;
        slots[1].technology=c::opportunity(tech);
        check(!apply(worker),"new technology cannot drain essential old work");
        check(apply(applicant)&&applicant.role_id==2,"actual operational vacancy opens");
        tech.temporarily_blocked=true;slots[1].technology=c::opportunity(tech);
        slots[1].available=false; // Operating outage is not permanent closure.
        check(!e::leave(slots,applicant,3,101,e::ExitReason::displacement,true,false,reserve),
              "outage does not erase a career");
        using O=c::Opportunity;
        check(!c::confirms_replacement_closure({O::operational,4,2,2,true}),
              "partial labor replacement must retain required occupation");
        check(!c::confirms_replacement_closure({O::operational,4,0,3,true}),
              "insufficient actual replacement capacity");
        check(!c::confirms_replacement_closure({O::temporarily_blocked,4,0,4,true}),
              "replacement outage cannot close the old role");
        check(!c::confirms_replacement_closure({O::operational,4,0,4,false}),
              "temporary substitution is not permanent");
        check(c::confirms_replacement_closure({O::operational,4,0,4,true}),
              "complete proven replacement can release obsolete work");
        tech.closure_confirmed=true;slots[1].technology=c::opportunity(tech);
        check(e::leave(slots,applicant,3,102,e::ExitReason::displacement,true,false,reserve),
              "confirmed permanent closure releases job");
        check(slots[1].demand.staffed==0&&slots[0].demand.staffed==1&&receipts==2,
              "actual employment accounting");
        std::cout<<"PASS technology-gated opportunities and career retention\n";return 0;
    }catch(const std::exception& error){
        std::cerr<<"FAIL technology career gate: "<<error.what()<<'\n';return 1;
    }
}
