#include "age_fertility.hpp"
#include <iostream>
#include <limits>
#include <stdexcept>

namespace af=genesis::age_fertility;
static void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
int main(){
    try{
        check(af::end_age()==55&&af::end_age({4})==55&&
              af::end_age({5})==56&&af::end_age({35})==62&&
              af::end_age({155})==86,"five-to-one endpoints");
        for(unsigned gain=0;gain<=155;++gain){
            const af::AgingBenefit benefit{gain};
            check(af::relative(17,benefit)==0&&af::relative(18,benefit)==8000&&
                  af::relative(25,benefit)==10000,"maturity and peak unchanged");
            for(unsigned age=26;age<=af::end_age(benefit);++age){
                check(af::relative(age,benefit)<=af::relative(age-1,benefit),
                      "declining curve");
                check(af::relative(age,benefit)>=af::relative(age),
                      "qualifying benefit never shortens fertility");
            }
            check(af::relative(af::end_age(benefit)-1,benefit)>0&&
                  af::relative(af::end_age(benefit),benefit)==0,"end boundary");
        }
        check(af::relative(60,{35})>0&&af::relative(60)==0,"loss of capability");
        check(af::for_parent(1,0,1000000,100,{35})==af::scale,"founder exemption");
        check(af::relative(std::numeric_limits<std::uint64_t>::max(),{35})==0,
              "extreme age safe");
        check(af::relative(60,{std::numeric_limits<unsigned>::max()})<=af::scale,
              "extreme benefit arithmetic safe");
        std::cout<<"PASS qualified reproductive-aging benefit\n";
        return 0;
    }catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<'\n';return 1;}
}
