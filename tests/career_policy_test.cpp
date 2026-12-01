#include "career_policy.hpp"
#include <iostream>
#include <stdexcept>

using namespace genesis;
namespace cp=career;
static void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
int main(){
    try{
        constexpr std::uint64_t year=43200,birth=7;
        check(cp::rank(4999)==cp::Rank::apprentice&&cp::rank(5000)==cp::Rank::qualified&&
              cp::rank(9999)==cp::Rank::qualified&&cp::rank(10000)==cp::Rank::experienced&&
              cp::rank(19999)==cp::Rank::experienced&&cp::rank(20000)==cp::Rank::master,
              "earned FTE milestones");
        constexpr unsigned expected[4][3]={{2750,5000,7500},{7750,10000,12500},
            {10250,12500,15000},{12750,15000,17500}};
        constexpr unsigned scores[]={5,50,100};
        for(unsigned r=0;r<4;++r)for(unsigned s=0;s<3;++s){
            unsigned out{};
            check(cp::productivity_bps(static_cast<cp::Rank>(r),scores[s],out)&&
                  out==expected[r][s],"aptitude and experience throughput");
        }
        unsigned out=999;
        check(!cp::productivity_bps(cp::Rank::master,101,out)&&out==0,"reject invalid score");
        cp::Context stable{};stable.alternative_available=true;
        check(cp::consideration_bps(stable)==10,"stable career baseline");
        auto scarce=stable;scarce.pressure=cp::Pressure::shortage;
        auto obsolete=stable;obsolete.pressure=cp::Pressure::obsolete;
        check(cp::consideration_bps(scarce)==500&&cp::consideration_bps(obsolete)==2000,
              "demand-driven career pressure");
        auto no_alternative=obsolete;no_alternative.alternative_available=false;
        check(cp::consideration_bps(no_alternative)==0,"no phantom alternatives");
        cp::ReviewStamp stamp{};
        check(cp::review(43,3,birth,birth+18*year-1,year,stamp,stable)==cp::Decision::none,
              "no early entry");
        check(cp::review(43,3,birth,birth+18*year,year,stamp,stable)==cp::Decision::enter_workforce,
              "exact adulthood entry");
        check(cp::review(43,3,birth,birth+18*year,year,stamp,stable)==cp::Decision::none,
              "one annual decision");
        check(cp::review(43,3,birth,birth+19*year+1,year,stamp,stable)==cp::Decision::none,
              "no off-birthday review");
        check(cp::review(43,1,birth,birth+19*year,year,stamp,stable)==cp::Decision::none,
              "founder exemption");
        unsigned calm=0,pressured=0;
        constexpr unsigned n=100000;
        for(unsigned i=3;i<n+3;++i){
            cp::ReviewStamp a{18},b{18},replay{18};
            auto x=cp::review(43,i,birth,birth+19*year,year,a,stable);
            auto y=cp::review(43,i,birth,birth+19*year,year,b,obsolete);
            check(x==cp::review(43,i,birth,birth+19*year,year,replay,stable),
                  "seeded replay");
            calm+=x==cp::Decision::reconsider;pressured+=y==cp::Decision::reconsider;
            if(x==cp::Decision::reconsider)check(y==cp::Decision::reconsider,"paired monotone pressure");
        }
        check(calm>=60&&calm<=150,"stable cohort plausible 0.1 percent");
        check(pressured>=19000&&pressured<=21000,"obsolete cohort plausible 20 percent");
        auto displaced=no_alternative;displaced.current_available=false;
        check(cp::displacement(displaced)==cp::Decision::seek_work,"closed role requires reassessment");
        auto retirement=stable;retirement.support_available=true;retirement.retirement_chance_bps=10000;
        cp::ReviewStamp s{54};
        check(cp::review(43,3,birth,birth+55*year,year,s,retirement)==cp::Decision::retire,"supported retirement");
        s={54};retirement.support_available=false;
        check(cp::review(43,3,birth,birth+55*year,year,s,retirement)!=cp::Decision::retire,"no unsupported retirement");
        retirement.retired=true;
        check(cp::displacement(retirement)==cp::Decision::seek_work,"re-entry");
        retirement.alternative_available=false;
        check(cp::displacement(retirement)==cp::Decision::seek_support,"no feasible re-entry");
        std::cout<<"PASS adaptive career policy: stable="<<calm<<"/"<<n
                 <<" obsolete="<<pressured<<"/"<<n<<'\n';
        return 0;
    }catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}
}
