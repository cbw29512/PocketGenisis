#include "../core/behavior_probability.hpp"
#include <iostream>
#include <stdexcept>
using namespace genesis::behavior;
static void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
int main(){
    try{
        // Illustrative fixtures only: confrontation, cooperation, impossible action.
        Option a[]={{true,1,150,1,4000},{true,1,50,1,7000},{false,10000,200,200,9999}};
        Option b[]={{true,1,50,1,4000},{true,1,150,1,7000},{false,10000,200,200,9999}};
        unsigned aggressive=0,peaceful=0;
        check(total(a,3)==200&&total(b,3)==200,"normalized weights");
        for(unsigned draw=0;draw<200;++draw){
            auto x=choose(a,3,draw),y=choose(b,3,draw);
            check(x.valid&&x.selected&&x.index<2&&y.valid&&y.selected&&y.index<2,"eligible only");
            aggressive+=x.index==0;peaceful+=y.index==0;
        }
        check(aggressive==150&&peaceful==50,"personality changes attempts");
        unsigned sa=0,sb=0;
        for(unsigned draw=0;draw<scale;++draw){
            sa+=resolve(a[0],draw)==Outcome::success;
            sb+=resolve(b[0],draw)==Outcome::success;
        }
        check(sa==4000&&sb==4000,"motivation does not guarantee success");
        check(resolve(a[0],3999)==Outcome::success&&resolve(a[0],4000)==Outcome::failure,"failure boundary");
        check(!choose(a,3,200).valid&&resolve(a[0],scale)==Outcome::invalid,"invalid draw");
        check(resolve(a[2],0)==Outcome::invalid,"ineligible action");
        a[0].urgency_pct=0;a[1].eligible=false;
        check(choose(a,3,0).valid&&!choose(a,3,0).selected,"no available action");
        a[0].success_bp=scale+1;
        check(!choose(a,3,0).valid,"invalid policy");
        std::cout<<"PASS attempt weighting: 150/200 vs 50/200; success: 4000/10000 each\n";
        return 0;
    }catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}
}
