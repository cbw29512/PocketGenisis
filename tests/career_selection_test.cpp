#include "../core/career_selection.hpp"
#include "../core/labor_demand.hpp"
#include "../core/career_equal_choice.hpp"
#include <iostream>
#include <stdexcept>
namespace c=genesis::career;
namespace s=c::selection;
namespace p=genesis::personality_policy;
using I=p::Intent;
static void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
int main(){
    try{
        std::array<s::Option,3> roles{{
            {1,I::work,{10,5},50,true,true,false},
            {2,I::research,{10,5},50,true,false,true},
            {3,I::care,{10,5},50,true,true,false}
        }};
        p::Traits inventor{{100,50,0,100,50,50}},carer{{0,50,100,0,50,50}};
        const auto a=s::assess(roles,inventor,true,true);
        const auto b=s::assess(roles,carer,true,true);
        check(a.distribution.valid&&b.distribution.valid,"available roles");
        check(a.distribution.count[1]>b.distribution.count[1]&&
              b.distribution.count[2]>a.distribution.count[2],"individual career preferences");
        for(const auto& traits:{inventor,carer}){
            std::array<unsigned,3> observed{};
            for(unsigned die=0;die<100;++die){
                const auto result=s::choose(roles,traits,true,true,die);
                check(result.valid&&result.rolled&&result.role_id>=1&&result.role_id<=3&&
                      result.roll==die,"exact career choice receipt");
                ++observed[result.role_id-1];
            }
            check(observed==s::assess(roles,traits,true,true).distribution.count,"exact dice");
            for(auto n:observed)check(n>0&&n<100,"personality cannot predetermine career");
        }
        check(c::shortage_bps(100,0)==10000&&c::shortage_bps(100,25)==7500&&
              c::shortage_bps(100,75)==2500&&c::shortage_bps(100,100)==0&&
              c::shortage_bps(100,120)==0&&c::shortage_bps(0,0)==0,
              "universal shortage measure is bounded and monotonic");
        c::EqualChoices<3> ties{};
        check(ties.select(1,3,10,7,99)==99,"empty tie has no choice");
        ties.add(8);
        check(ties.select(1,3,10,7,99)==8,"single option remains deterministic");
        ties.add(9);ties.add(10);
        std::array<unsigned,3> tie_counts{};
        for(unsigned seed=1;seed<=300;++seed){
            const auto choice=ties.select(seed,3,10,7,99);
            check(choice>=8&&choice<=10&&choice==ties.select(seed,3,10,7,99),
                  "equal demand chooses a valid replayable option");
            ++tie_counts[choice-8];
        }
        for(auto count:tie_counts)check(count>0,"no fixed slot wins every tie");
        check(s::readiness_weight(10000,50)>s::readiness_weight(2500,50)&&
              s::readiness_weight(10001,50)==0,"resource demand uses shared career weights");
        genesis::decision_probability::ChoiceWeights<2> food{{
            s::readiness_weight(7500,50),s::readiness_weight(7500,50)},
            {100,100},{true,true}};
        auto balanced=genesis::decision_probability::allocate(food);
        check(balanced.valid&&balanced.count[0]==50&&balanced.count[1]==50,
              "equal farm and reserve pressure gives exactly equal D100 faces");
        food.baseline[0]=s::readiness_weight(10000,50);
        check(genesis::decision_probability::allocate(food).count[0]>50,
              "greater farm pressure raises its selection weight");
        // Three equal roles do not inherit the 34/33/33 remainder bias.
        genesis::decision_probability::ChoiceWeights<3> three{{50,50,50},{100,100,100},{true,true,true}};
        std::array<unsigned,3> occupations{};
        for(unsigned seed=1;seed<=300;++seed){
            const auto selected=c::choose_work(three,seed,3,10,7);
            check(selected<3&&selected==c::choose_work(three,seed,3,10,7),
                  "weighted work choice remains replayable");
            ++occupations[selected];
        }
        for(auto n:occupations)check(n>0,"three equal roles are all selectable");
        three.eligible={false,true,false};
        check(c::choose_work(three,1,3,10,7)==1,"single real work offer is selected");
        three.eligible={false,false,false};
        check(c::choose_work(three,1,3,10,7)==3,"no work offer cannot claim labor");
        // All 156 catalogue careers can participate without a second
        // scheduler or truncation to the first hundred.
        std::array<c::LocalWorkOffer,156> catalogue{};
        std::array<c::LocalWorkOffer,3> small{{{2500,50,100,true},
            {7500,50,100,true},{5000,50,100,true}}};
        catalogue[5]=small[0];catalogue[55]=small[1];catalogue[155]=small[2];
        constexpr unsigned mapped[]{5,55,155};
        for(unsigned seed=1;seed<=300;++seed){
            const auto choice=c::choose_local_work(small,seed,3,10,7);
            check(c::choose_local_work(catalogue,seed,3,10,7)==mapped[choice],
                  "sparse long catalogue preserves existing D100 behavior");
        }
        catalogue.fill({5000,50,100,true});
        std::array<unsigned,156> seen{};
        for(unsigned seed=1;seed<=10000;++seed){
            const auto choice=c::choose_local_work(catalogue,seed,3,10,7);
            check(choice<catalogue.size()&&choice==c::choose_local_work(catalogue,seed,3,10,7),
                  "large selection is valid and deterministic");
            ++seen[choice];
        }
        for(auto n:seen)check(n>0,"all 156 equal career offers selectable");
        for(unsigned i=0;i<78;++i)catalogue[i].pressure=0;
        for(unsigned i=78;i<156;++i)catalogue[i].pressure=10000;
        unsigned high=0;
        for(unsigned seed=1;seed<=10000;++seed)
            high+=c::choose_local_work(catalogue,seed,3,10,7)>=78;
        check(high>6500&&high<9000,"more demand raises recruitment without making it certain");
        catalogue.fill({});
        catalogue.back()={10000,50,100,true};
        check(c::choose_local_work(catalogue,1,3,10,7)==155,"late single vacancy");
        catalogue.back().available=false;
        check(c::choose_local_work(catalogue,1,3,10,7)==156,"no vacancy, no choice");
        auto unmet=roles;unmet[0].demand={10,0};
        check(s::assess(unmet,inventor,true,true).distribution.count[0]>a.distribution.count[0],
              "shortage alone increases career choice pressure");
        auto more=roles;more[0].demand={10,0};more[0].aptitude=100;
        check(s::assess(more,inventor,true,true).distribution.count[0]>a.distribution.count[0],
              "real demand and aptitude influence readiness");
        roles[1].training_available=false;
        roles[2].demand={10,10};
        const auto only=s::choose(roles,inventor,true,true,s::no_roll);
        check(only.valid&&!only.rolled&&only.role_id==1,"no phantom training or filled vacancy");
        check(!s::choose(roles,inventor,true,true,0).valid,"single choice consumes no die");
        check(!s::assess(roles,inventor,false,true).distribution.valid,"child or founder rejected");
        check(!s::assess(roles,inventor,true,false).distribution.valid,"survival preempts career choice");
        roles[0].available=false;
        check(!s::assess(roles,inventor,true,true).distribution.valid,"no opportunities no draw");
        roles[1].role_id=1;
        check(!s::assess(roles,inventor,true,true).distribution.valid,"duplicate role rejected");
        check(!genesis::labor_demand::can_transfer({10,10},{10,5},1,1,true),
              "preference never authorizes draining essential role");
        std::cout<<"PASS career preference distribution, eligibility, vacancies and training\n";
        return 0;
    }catch(const std::exception& error){
        std::cerr<<"FAIL career selection: "<<error.what()<<'\n';return 1;
    }
}
