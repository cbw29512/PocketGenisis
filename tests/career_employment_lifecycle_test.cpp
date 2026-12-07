#include "../core/career_employment_lifecycle.hpp"
#include <iostream>
#include <stdexcept>
namespace e=genesis::career::employment;
static void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
int main(){
    try{
        std::array<e::Slot,1> slots{{{7,{1,0},2,1,true}}};
        e::State worker{7,e::Status::training,10,{}};
        unsigned receipts=0;
        const auto accept=[&](e::Entry entry) noexcept {
            ++receipts;return entry.pixel_id==3;
        };
        const auto reject=[](e::Entry) noexcept {return false;};
        check(!e::complete_training(slots,worker,3,20,true,false,accept),"no free qualification");
        slots[0].demand.staffed=1;
        check(!e::complete_training(slots,worker,3,20,true,true,accept),"no free vacancy");
        slots[0].demand.staffed=0;
        check(!e::complete_training(slots,worker,3,20,true,true,reject),"failed receipt");
        check(worker.status==e::Status::training&&slots[0].trainees==1&&receipts==0,
              "failed completion leaves state unchanged");
        check(e::complete_training(slots,worker,3,20,true,true,accept),"qualified promotion");
        check(slots[0].trainees==0&&slots[0].demand.staffed==1,"training and staffing reconcile");
        check(!e::complete_training(slots,worker,3,20,true,true,accept),"no repeat completion");
        check(!e::leave(slots,worker,3,30,e::ExitReason::death,true,false,accept),"living death rejected");
        check(!e::leave(slots,worker,3,30,e::ExitReason::displacement,true,false,accept),"role still open");
        check(!e::leave(slots,worker,3,30,e::ExitReason::retirement,true,false,accept),"retirement not approved");
        check(!e::leave(slots,worker,3,30,e::ExitReason::retirement,true,true,reject),"exit receipt fails");
        check(e::leave(slots,worker,3,30,e::ExitReason::retirement,true,true,accept),"approved retirement");
        check(worker.status==e::Status::retired&&slots[0].demand.staffed==0,"retirement releases place");
        check(!e::leave(slots,worker,3,30,e::ExitReason::death,false,false,accept),"no double release");
        worker={7,e::Status::training,40,{}};slots[0].trainees=1;
        check(e::leave(slots,worker,3,41,e::ExitReason::death,false,false,accept),"trainee death");
        check(slots[0].trainees==0&&worker.role_id==0,"trainee place released");
        worker={7,e::Status::employed,42,{}};slots[0].demand.staffed=1;slots[0].available=false;
        check(e::leave(slots,worker,3,43,e::ExitReason::displacement,true,false,accept),"closed role");
        check(slots[0].demand.staffed==0&&worker.status==e::Status::unassigned&&receipts==4,
              "all transitions reconcile");
        std::cout<<"PASS employment lifecycle accounting\n";return 0;
    }catch(const std::exception& error){
        std::cerr<<"FAIL employment lifecycle: "<<error.what()<<'\n';return 1;
    }
}
