#include "../core/personality_policy.hpp"
#include <iostream>
#include <stdexcept>
namespace p=genesis::personality_policy;
namespace d=genesis::decision_probability;
using I=p::Intent;
static void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
int main(){
    try{
        p::Traits neutral{};neutral.fill(50);
        for(unsigned i=0;i<unsigned(I::count);++i)
            check(p::factor(static_cast<I>(i),neutral)==100,"neutral factor");
        for(unsigned t=0;t<=100;++t){
            p::Traits traits{};traits.fill(static_cast<std::uint8_t>(t));
            for(unsigned i=0;i<unsigned(I::count);++i){
                auto factor=p::factor(static_cast<I>(i),traits);
                check(factor>=50&&factor<=150,"bounded lifecycle preference");
            }
            check(p::factor(I::rest,traits)==100&&p::factor(I::meet_need,traits)==100,
                  "physical needs unchanged");
            check(p::factor(I::confront,traits)==100,"risk does not imply aggression");
            check(p::factor(I::retreat,traits)+p::factor(I::hunt,traits)==200,"opposite risk shifts");
        }
        constexpr std::array<I,4> actions{{I::research,I::care,I::work,I::explore}};
        const std::array<unsigned,4> base{{25,25,25,25}};
        const std::array<bool,4> eligible{{true,true,true,true}};
        p::Traits researcher{{100,50,0,100,50,50}},carer{{0,50,100,0,50,50}};
        const auto a=d::allocate(p::inputs(actions,base,eligible,researcher,p::Baseline::trait_free));
        const auto b=d::allocate(p::inputs(actions,base,eligible,carer,p::Baseline::trait_free));
        check(a.valid&&b.valid&&a.count[0]>b.count[0]&&a.count[1]<b.count[1],"same context different preferences");
        for(const auto* dist:{&a,&b}){
            std::array<unsigned,4> observed{};
            for(unsigned roll=0;roll<100;++roll){
                std::size_t selected{};
                check(d::select(*dist,roll,selected),"unallocated die");
                ++observed[selected];
            }
            check(observed==dist->count,"exact faces");
            for(auto n:observed)check(n>0&&n<100,"personality is not destiny");
        }
        const auto existing=p::inputs(actions,base,eligible,researcher,p::Baseline::already_weighted);
        check(existing.factor==std::array<unsigned,4>{{100,100,100,100}},"no double weighting");
        auto limited=eligible;limited[0]=false;
        check(!d::allocate(p::inputs(actions,base,limited,researcher,p::Baseline::trait_free)).count[0],
              "no new eligibility");
        researcher[0]=101;
        check(!d::allocate(p::inputs(actions,base,eligible,researcher,p::Baseline::trait_free)).valid,
              "invalid personality");
        std::cout<<"PASS lifecycle personality bindings, probability range and action eligibility\n";
        return 0;
    }catch(const std::exception& error){
        std::cerr<<"FAIL lifecycle personality: "<<error.what()<<'\n';return 1;
    }
}
