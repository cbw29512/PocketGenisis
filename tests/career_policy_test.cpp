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
        cp::Context stable{};stable.alternative_available=true;stable.alternative={10,0};
        stable.current={10,10};
        check(cp::consideration_bps(stable)==10,"essential workers retain low baseline");
        auto understaffed=stable;understaffed.current={20,10};
        check(cp::consideration_bps(understaffed)==10,"do not amplify shortages in source job");
        auto surplus=stable;surplus.current={5,10};surplus.alternative={10,5};
        check(cp::consideration_bps(surplus)==1005,"surplus and unmet demand jointly drive review");
        auto obsolete=stable;obsolete.current={0,10};
        check(cp::consideration_bps(obsolete)==2000,"complete redundancy plus real vacancy");
        check(cp::personalized_consideration_bps(stable,50)==5&&
              cp::personalized_consideration_bps(stable,150)==15&&
              cp::personalized_consideration_bps(obsolete,50)==1000&&
              cp::personalized_consideration_bps(obsolete,150)==3000,
              "personality scales actual demand-driven consideration");
        auto master=surplus;master.current_rank=cp::Rank::master;
        check(cp::consideration_bps(master)==507,"experienced worker retention");
        auto weak=surplus;weak.primary_score=5;
        check(cp::consideration_bps(weak)>cp::consideration_bps(surplus),"aptitude modifier");
        auto no_alternative=obsolete;no_alternative.alternative_available=false;
        check(cp::consideration_bps(no_alternative)==0,"no phantom alternatives");
        auto full=obsolete;full.alternative={10,10};
        check(cp::consideration_bps(full)==0,"no need when target fully staffed");
        auto absent=obsolete;absent.alternative={0,0};
        check(cp::consideration_bps(absent)==0,"discovery alone does not create demand");
        auto huge=obsolete;huge.current={0,UINT32_MAX};huge.alternative={UINT32_MAX,0};
        check(cp::consideration_bps(huge)==2000,"bounded integer math");
        auto invalid=stable;invalid.current={10,0};
        check(!cp::valid(invalid)&&cp::consideration_bps(invalid)==0,"reject missing current worker");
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
        // Created adults are biologically 18 even when arrival is tick zero.
        // Same ID/age/context must produce identical dice, regardless of origin.
        cp::ReviewStamp genesis_stamp{},ordinary_stamp{18};
        check(cp::review_with_origin(43,3,0,18,0,year,genesis_stamp,stable)==cp::Decision::enter_workforce,
              "Genesis workforce entry at creation");
        check(cp::review_with_origin(43,3,0,18,0,year,genesis_stamp,stable)==cp::Decision::none,
              "Genesis workforce entry once");
        check(cp::review_with_origin(43,3,0,18,year-1,year,genesis_stamp,stable)==cp::Decision::none,
              "Genesis review only on biological birthday");
        check(cp::review_with_origin(43,3,0,18,year,year,genesis_stamp,stable)==
              cp::review(43,3,birth,birth+19*year,year,ordinary_stamp,stable)&&genesis_stamp.last_age==19,
              "equal biological age preserves decision and stamp");
        cp::ReviewStamp invalid_origin{};
        check(cp::review_with_origin(43,3,10,18,9,year,invalid_origin,stable)==cp::Decision::none&&
              invalid_origin.last_age==0,"reject before creation");
        check(cp::review_with_origin(43,3,0,18,UINT64_MAX,1,invalid_origin,stable)==cp::Decision::none&&
              invalid_origin.last_age==0,"reject age overflow");
        cp::ReviewStamp recovery{};
        check(cp::review_with_origin(43,23,100*year,18,100*year,year,recovery,stable)==
              cp::Decision::enter_workforce,"extinction recovery adults enter workforce at arrival");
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
        check(cp::personalized_consideration_bps(no_alternative,150)==0,
              "personality cannot create a vacancy");
        check(cp::personalized_consideration_bps(stable,151)==0,"invalid factor");
        unsigned reluctant=0,curious=0;
        for(unsigned i=3;i<n+3;++i){
            cp::ReviewStamp a{18},b{18};
            const auto x=cp::review_with_origin(43,i,birth,0,birth+19*year,year,a,obsolete,55,50);
            const auto y=cp::review_with_origin(43,i,birth,0,birth+19*year,year,b,obsolete,55,150);
            reluctant+=x==cp::Decision::reconsider;curious+=y==cp::Decision::reconsider;
            if(x==cp::Decision::reconsider)check(y==cp::Decision::reconsider,"paired monotone trait effect");
        }
        check(reluctant>9500&&reluctant<10500&&curious>29000&&curious<31000,
              "personalized cohort frequencies");
        auto displaced=no_alternative;displaced.current_available=false;
        check(cp::displacement(displaced)==cp::Decision::seek_work,"closed role requires reassessment");
        auto retirement=stable;retirement.support_available=true;retirement.retirement_chance_bps=10000;
        cp::ReviewStamp s{54};
        check(cp::review(43,3,birth,birth+55*year,year,s,retirement)==cp::Decision::retire,"supported retirement");
        s={54};retirement.support_available=false;
        check(cp::review(43,3,birth,birth+55*year,year,s,retirement)!=cp::Decision::retire,"no unsupported retirement");
        retirement.retired=true;
        check(cp::displacement(retirement)==cp::Decision::seek_work,"re-entry");
        retirement.alternative={10,10};
        check(cp::displacement(retirement)==cp::Decision::seek_support,"no feasible re-entry");
        std::cout<<"PASS adaptive career policy: stable="<<calm<<"/"<<n
                 <<" obsolete="<<pressured<<"/"<<n<<'\n';
        return 0;
    }catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}
}
