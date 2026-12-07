#include "../core/career_review_transaction.hpp"
#include <iostream>
#include <stdexcept>
namespace c=genesis::career;
namespace e=c::employment;
namespace p=genesis::personality_policy;
static void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
int main(){
    try{
        std::array<e::Slot,2> slots{{{1,{1,1},0,0,true},{2,{10,0},0,0,true}}};
        std::array<c::selection::Option,2> offers{{
            {1,p::Intent::work,{},50,true,true,false},{2,p::Intent::research,{},50,true,true,false}
        }};
        p::Traits traits{{50,50,50,50,50,50}};
        e::State worker{1,e::Status::employed,0,{18}};
        c::Context context{};
        unsigned receipts=0;
        e::ReviewReceipt last{};
        auto accept=[&](e::ReviewReceipt r) noexcept {++receipts;last=r;return r.entry.pixel_id==3;};
        const auto reject=[](e::ReviewReceipt) noexcept {return false;};
        constexpr std::uint64_t seed=43,year=100;
        check(e::review_employed(slots,worker,seed,3,99,0,18,year,true,true,offers,traits,context,accept)
              ==e::ReviewResult::unchanged,"no off-birthday review");
        check(e::review_employed(slots,worker,seed,3,100,0,18,year,true,true,offers,traits,context,reject)
              ==e::ReviewResult::rejected&&worker.review.last_age==18,"failed evidence retains review stamp");
        check(e::review_employed(slots,worker,seed,3,100,0,18,year,true,true,offers,traits,context,accept)
              ==e::ReviewResult::committed&&worker.role_id==1&&worker.review.last_age==19,
              "essential worker stays in career");
        check(last.reconsider_factor==100&&last.reconsider_bps==10,"neutral review evidence");
        check(e::review_employed(slots,worker,seed,3,100,0,18,year,true,true,offers,traits,context,accept)
              ==e::ReviewResult::unchanged&&receipts==1,"no duplicate review");
        slots[0].demand.required=0;
        std::uint64_t chosen=0;
        while(!c::draw(chosen,3,20,UINT64_C(0x4341524545523031),2000))++chosen;
        check(e::review_employed(slots,worker,chosen,3,200,0,18,year,true,true,offers,traits,context,reject)
              ==e::ReviewResult::rejected&&worker.role_id==1&&slots[0].demand.staffed==1&&
              slots[1].demand.staffed==0&&worker.review.last_age==19,"transfer rollback");
        check(e::review_employed(slots,worker,chosen,3,200,0,18,year,true,true,offers,traits,context,accept)
              ==e::ReviewResult::committed&&worker.role_id==2&&slots[0].demand.staffed==0&&
              slots[1].demand.staffed==1&&worker.review.last_age==20,"authorized transfer");
        slots[1].technology=c::Opportunity::temporarily_blocked;
        check(e::review_employed(slots,worker,seed,3,201,0,18,year,true,true,offers,traits,context,accept)
              ==e::ReviewResult::unchanged&&worker.role_id==2,"temporary outage");
        slots[1].technology=c::Opportunity::permanently_closed;
        check(e::review_employed(slots,worker,seed,3,201,0,18,year,true,true,offers,traits,context,accept)
              ==e::ReviewResult::committed&&worker.status==e::Status::unassigned&&
              slots[1].demand.staffed==0&&receipts==3,"immediate actual displacement");
        check(last.reconsider_factor==0&&last.reconsider_bps==0,"forced closure independent of personality");
        // High curiosity and creativity influence the review, but cannot
        // transfer a worker whose existing role needs their labor.
        slots[0].demand={1,1};slots[0].technology=c::Opportunity::operational;
        slots[1].demand={10,0};slots[1].technology=c::Opportunity::operational;
        worker={1,e::Status::employed,0,{18}};traits[0]=traits[3]=100;
        std::uint64_t eager=0;
        while(!c::draw(eager,3,19,UINT64_C(0x4341524545523031),15))++eager;
        check(e::review_employed(slots,worker,eager,3,100,0,18,year,true,true,offers,traits,context,accept)
              ==e::ReviewResult::committed&&last.decision==c::Decision::reconsider&&
              last.reconsider_factor==150&&last.reconsider_bps==15&&worker.role_id==1&&
              slots[0].demand.staffed==1&&slots[1].demand.staffed==0,
              "personality does not bypass essential labor capacity");
        std::cout<<"PASS atomic annual career review and transfer\n";return 0;
    }catch(const std::exception& error){
        std::cerr<<"FAIL career review transaction: "<<error.what()<<'\n';return 1;
    }
}
