#include "labor_demand.hpp"
#include <iostream>
#include <stdexcept>
namespace ld=genesis::labor_demand;
static void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
int main(){
    try{
        ld::Window w{};
        genesis::career::LaborDemand out{};
        check(!ld::begin(w,0)&&!ld::begin(w,43201),"invalid window");
        check(ld::begin(w,4),"start window");
        check(ld::observe(w,100,{10,10}),"first observation");
        check(!ld::observe(w,100,{0,0}),"reject duplicate tick");
        check(!ld::begin(w,2)&&!ld::completed(w,out),"no early restart or publication");
        check(ld::observe(w,101,{0,10}),"temporary interruption");
        check(!ld::observe(w,102,{4097,0}),"reject excess capacity");
        check(ld::observe(w,102,{10,10})&&ld::observe(w,103,{10,10}),"complete window");
        check(ld::completed(w,out)&&out.required==30&&out.staffed==40,"actual sustained labor totals");
        check(!ld::observe(w,104,{10,10}),"no overwrite completed window");
        check(ld::begin(w,1),"new window");
        check(!ld::observe(w,103,{3,2})&&!ld::observe(w,99,{3,2}),"no repeated or earlier tick across windows");
        check(ld::observe(w,104,{3,2}),"new observation");
        check(ld::completed(w,out)&&out.required==3&&out.staffed==2,"no stale accumulation");
        ld::Window gap{};
        check(ld::begin(gap,3)&&ld::observe(gap,200,{4,3}),"gap fixture");
        check(!ld::observe(gap,202,{4,3})&&gap.gap,"skip invalidates measurement");
        check(!ld::observe(gap,201,{4,3})&&!ld::completed(gap,out),"no retrospective backfill");
        check(!ld::begin(gap,3)&&!ld::restart_after_gap(gap,0),"explicit valid restart only");
        check(ld::restart_after_gap(gap,2),"restart after gap");
        check(!ld::observe(gap,202,{4,3}),"no stale observation after restart");
        check(ld::observe(gap,203,{2,1})&&ld::observe(gap,204,{2,1}),"fresh contiguous samples");
        check(ld::completed(gap,out)&&out.required==4&&out.staffed==2,"discard incomplete totals");
        check(!ld::restart_after_gap(gap,2),"cannot discard valid completed window");
        check(!ld::can_transfer({10,10},{10,0},1,1,true),"essential coverage");
        check(!ld::can_transfer({10,9},{10,0},1,1,true),"already understaffed");
        check(!ld::can_transfer({5,10},{10,10},1,1,true),"filled vacancy");
        check(!ld::can_transfer({5,10},{10,9},1,2,true),"no overclaim");
        check(!ld::can_transfer({5,10},{10,0},1,1,false),"qualification");
        check(ld::can_transfer({5,10},{10,9},1,1,true),"admit eligible capacity");
        // The authoritative scheduler must apply the actual staffing update
        // before checking another candidate against that same vacancy.
        check(!ld::can_transfer({5,9},{10,10},1,1,true),"second claim denied after fill");
        std::cout<<"PASS labor demand window and transfer admission\n";
        return 0;
    }catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}
}
