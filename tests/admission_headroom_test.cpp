#include "admission_headroom.hpp"
#include <iostream>
#include <memory>
#include <stdexcept>
using namespace genesis;
static void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
int main(){
    try{
        auto w=std::make_unique<World>();initialize(*w,42);
        auto r=admission_headroom(*w);
        check(r.valid&&!r.blocked&&r.active_remaining==descendant_capacity&&r.history_remaining==history_capacity,"initial headroom");
        w->descendant_count=10;w->archive_count=22;w->pregnancy_count=2;
        r=admission_headroom(*w);
        check(r.valid&&r.active_remaining==descendant_capacity-12&&r.history_remaining==history_capacity-34,"gestations reserve both capacities");
        w->archive_count=history_capacity-12;
        r=admission_headroom(*w);
        check(r.valid&&r.blocked&&r.history_remaining==0&&r.active_remaining>0,"history exhaustion separate from living limit");
        ++w->archive_count;check(!admission_headroom(*w).valid,"invalid accounting no underflow");
        w->archive_count=0;w->descendant_count=descendant_capacity-2;
        r=admission_headroom(*w);check(r.valid&&r.blocked&&!r.active_remaining,"active capacity exhaustion");
        w->descendant_count=0;w->pregnancy_count=0;w->tick=std::numeric_limits<std::uint64_t>::max();
        check(admission_headroom(*w).blocked,"clock exhaustion");
        std::cout<<"PASS admission headroom and invalid boundary accounting\n";return 0;
    }catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}
}
