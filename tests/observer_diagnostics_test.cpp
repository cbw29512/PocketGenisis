#include "../benchmarks/elecrow/observer_diagnostics.hpp"
#include <iostream>
#include <stdexcept>
using namespace genesis::observer;
static void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
int main(){
    try{
        Diagnostics d;PerformanceWindow w;
        check(!w.sample(0,100,d)&&!d.rate_valid,"initial window unavailable");
        for(unsigned i=0;i<60;++i)w.step(1000);
        check(!w.sample(4999999,160,d),"wait for full window");
        check(w.sample(5000000,160,d)&&d.rate_valid,"sample valid");
        check(d.ticks_per_second==12&&d.step_busy_percent==1.2&&d.peak_step_us==1000,"measured step rate and occupancy");
        check(w.sample(10000000,160,d)&&d.ticks_per_second==0&&d.step_busy_percent==0,"stalled simulation measured");
        check(!w.sample(1,0,d)&&!d.rate_valid,"clock rollback clears validity");
        storage_sample(d,64000000000ULL,1000000);
        check(d.storage_valid&&d.sd_free==63999000000ULL,"64-bit card capacity");
        storage_sample(d,100,101);check(!d.storage_valid&&!d.sd_free,"invalid storage");
        storage_sample(d,100,0);check(!d.storage_valid,"ambiguous zero used");
        storage_sample(d,100,100);check(d.storage_valid&&!d.sd_free,"full card");
        std::cout<<"PASS diagnostics timing, stall, rollback and storage accounting\n";return 0;
    }catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}
}
