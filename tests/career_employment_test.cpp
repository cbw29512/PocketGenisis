#include "../core/career_employment.hpp"
#include <iostream>
#include <stdexcept>
namespace e=genesis::career::employment;
namespace s=genesis::career::selection;
namespace p=genesis::personality_policy;
static void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
int main(){
    try{
        std::array<e::Slot,2> slots{{{1,{2,0},0,0,true},{2,{2,0},1,0,true}}};
        std::array<s::Option,2> abilities{{
            {1,p::Intent::work,{},50,true,true,false},
            {2,p::Intent::research,{},50,true,false,true}
        }};
        const p::Traits traits{{50,50,50,50,50,50}};
        unsigned receipts=0;
        const auto accept=[&](e::Entry entry) noexcept {
            ++receipts;return entry.pixel_id>=3;
        };
        const auto reject=[](e::Entry) noexcept {return false;};
        e::State adult{};
        auto first=abilities;first[1].available=false;
        check(!e::admit(slots,adult,1,0,0,18,100,true,true,first,traits,s::no_roll,accept),
              "founder excluded");
        check(!e::admit(slots,adult,3,0,0,0,100,true,true,first,traits,s::no_roll,accept),
              "infant excluded");
        check(!e::admit(slots,adult,3,0,0,18,100,true,false,first,traits,s::no_roll,accept),
              "survival priority");
        check(!e::admit(slots,adult,3,0,0,18,100,true,true,first,traits,s::no_roll,reject),
              "failed evidence reservation");
        check(adult.status==e::Status::unassigned&&slots[0].demand.staffed==0&&receipts==0,
              "no partial mutation");
        check(e::admit(slots,adult,3,0,0,18,100,true,true,first,traits,s::no_roll,accept),
              "Genesis adult can enter at arrival");
        check(adult.role_id==1&&adult.status==e::Status::employed&&
              slots[0].demand.staffed==1&&receipts==1,"real qualified place committed");
        auto second=abilities;second[0].available=false;
        check(!e::admit(slots,adult,3,100,0,18,100,true,true,second,traits,s::no_roll,accept),
              "no employed to unqualified transfer");
        second[1].qualified=true;
        check(!e::admit(slots,adult,3,100,0,18,100,true,true,second,traits,s::no_roll,accept),
              "essential worker protected");
        slots[0].demand.required=0;
        check(e::admit(slots,adult,3,100,0,18,100,true,true,second,traits,s::no_roll,accept),
              "surplus worker can transfer to real vacancy");
        check(slots[0].demand.staffed==0&&slots[1].demand.staffed==1&&adult.role_id==2,
              "source and target reconcile");
        e::State trainee{},other{};
        second[1].qualified=false;
        check(e::admit(slots,trainee,4,1800,0,0,100,true,true,second,traits,s::no_roll,accept),
              "ordinary adult training");
        check(trainee.status==e::Status::training&&slots[1].trainees==1&&
              slots[1].demand.staffed==1,"trainee is not productive staff");
        check(!e::admit(slots,other,5,1800,0,0,100,true,true,second,traits,s::no_roll,accept),
              "no overbooking training");
        check(receipts==3,"one evidence reservation per committed transition");
        std::cout<<"PASS atomic employment admission, training and transfers\n";
        return 0;
    }catch(const std::exception& error){
        std::cerr<<"FAIL employment: "<<error.what()<<'\n';return 1;
    }
}
