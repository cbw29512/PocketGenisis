#include "../core/hide_processing.hpp"
#include <iostream>
#include <stdexcept>
using namespace genesis;
static void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
int main(){
    try{
        hides::Store s{};
        hides::record(s,12,wildlife::deer,1);
        hides::record(s,10,wildlife::cattle,2);
        Tile stock{};stock.water=3;stock.stone=3;
        unsigned work=1;
        check(!hides::prepare_one(s,2,12,stock,work,false),"no knowledge gate");
        check(!hides::prepare_one(s,2,11,stock,work,true),"remote raw stock consumed");
        check(stock.water==3&&stock.stone==3&&work==1&&s.converted==0,"rejected action debited");
        check(hides::prepare_one(s,2,12,stock,work,true),"paid conversion");
        check(stock.water==2&&stock.stone==2&&work==0&&s.converted==1&&
              s.prepared[0].tile==12&&s.prepared[0].units==1&&
              hides::balance(s)==4&&hides::valid(s,2),"paid stock conservation");
        check(!hides::prepare_one(s,2,12,stock,work,true),"second work without budget");
        work=1;stock.water=0;
        check(!hides::prepare_one(s,2,10,stock,work,true),"no water gate");
        stock.water=2;stock.stone=0;
        check(!hides::prepare_one(s,2,10,stock,work,true),"no tool material gate");
        stock.stone=2;
        check(hides::prepare_one(s,2,10,stock,work,true),"second local conversion");
        check(s.prepared[0].tile==10&&s.prepared[1].tile==12&&hides::valid(s,2),"sorted output");
        work=1;
        hides::expire(s,2+hides::lifetime);
        check(!hides::prepare_one(s,2+hides::lifetime,10,stock,work,true),"expired raw stock used");
        check(s.spoiled==3&&s.converted==2&&hides::valid(s,2+hides::lifetime),"loss/production balance");
        auto bad=s;bad.prepared[0].units++;
        check(!hides::valid(bad,2+hides::lifetime),"fabricated output accepted");
        bad=s;bad.work_used--;
        check(!hides::valid(bad,2+hides::lifetime),"unpaid work accepted");
        std::cout<<"PASS local paid hide processing, rejection and conservation\n";return 0;
    }catch(const std::exception& e){std::cerr<<"FAIL hide processing: "<<e.what()<<'\n';return 1;}
}
