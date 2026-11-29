#include "../core/pixel_aptitude.hpp"
#include <iostream>
#include <stdexcept>
using namespace genesis;
namespace a=aptitude;
static void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
int main(){
    try{
        a::Stats average{};average.fill(10);
        a::Stats strong=average;strong[a::strength]=18;
        a::Stats dex=average;dex[a::dexterity]=18;
        a::Stats smart=average;smart[a::intelligence]=18;
        a::Stats wise=average;wise[a::wisdom]=18;
        a::Stats social=average;social[a::charisma]=18;
        a::Weights options{};options.fill(100);
        const auto normal=a::bias(average,options);
        const auto s=a::bias(strong,options),d=a::bias(dex,options);
        const auto i=a::bias(smart,options),w=a::bias(wise,options),c=a::bias(social,options);
        check(s[a::gather]>normal[a::gather]&&s[a::hunt_melee]>s[a::research],"strength preference");
        check(d[a::hunt_ranged]>d[a::hunt_melee]&&d[a::craft]>normal[a::craft],"dexterity preference");
        check(i[a::research]>i[a::gather]&&i[a::art]>normal[a::art],"intelligence preference");
        check(w[a::farm]>normal[a::farm]&&w[a::contemplate]>normal[a::contemplate],"wisdom preference");
        check(c[a::teach]>normal[a::teach]&&c[a::trade]>normal[a::trade],"charisma preference");
        check(s[a::research]>0,"no permanent career lock");
        options[a::hunt_melee]=0;
        check(a::bias(strong,options)[a::hunt_melee]==0,"cannot create ineligible action");
        options.fill(0);
        check(a::bias(smart,options)==options,"urgent survival gate remains closed");
        auto invalid=average;invalid[0]=19;
        check(a::bias(invalid,options)==options,"invalid attribute rejected");
        check(a::mortal_roll(42,1)==a::Stats{}&&a::mortal_roll(42,2)==a::Stats{},"statless founders");
        check(a::valid(a::mortal_roll(42,3))&&a::mortal_roll(42,3)==a::mortal_roll(42,3),"seeded mortal repeat");
        Rng rng{42};std::array<unsigned,19> histogram{};
        for(unsigned n=0;n<21600;++n){
            const auto stats=a::roll(rng);
            check(a::valid(stats),"roll range");
            ++histogram[stats[0]];
        }
        check(histogram[18]>60&&histogram[18]<140,"rare maximum");
        check(histogram[10]>2400&&histogram[10]<3000,"central distribution");
        std::cout<<"PASS aptitude distribution, affinity and eligibility checks; 18 count="
                 <<histogram[18]<<'\n';return 0;
    }catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}
}
