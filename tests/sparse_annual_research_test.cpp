#define PG_LAB_WORD_KNOWLEDGE_EXPERIMENT
#include "../core/sparse_annual_research.hpp"
#include <iostream>
#include <stdexcept>
using namespace genesis;
static void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
int main(){
    try{
        discovery::SparseAnnualBook<1501> book;
        check(!book.size()&&!book[1500].level,"empty high ID read");
        auto* high=book.ensure(1500);
        check(high&&book.size()==1,"allocate only admitted high ID");
        auto result=annual_research::resolve(*high,1,5,{5000,0,1,true,true},999);
        check(result.outcome==annual_research::Outcome::failed,"failed attempt");
        check(book.ensure(2)&&book.ensure(64)&&book.size()==3&&book.valid(),"ordered sparse insert");
        check(book.entries()[2].id==1500&&book[1500].attempts==1&&book[1500].effective_ppm>0,
              "high ID exposure survives insertion and zero level");
        auto copy=book;
        check(copy.find(1500)&&copy[1500].failures==1&&!copy.ensure(1501),"copy and bounds");
        check(copy.ensure(1500)&&copy.size()==3,"no duplicate record");
        unsigned count=0;for(const auto& row:copy){(void)row;++count;}
        check(count==3,"aggregate iteration visits stored records only");
        std::cout<<"PASS sparse high-ID research, failed exposure, ordering and copy\n";return 0;
    }catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}
}
