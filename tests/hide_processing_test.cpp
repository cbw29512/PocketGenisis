#ifdef PG_MATERIAL_CAPACITY_FIXTURE
#include "../tools/lab_full_profile.hpp"
#include "../core/integrated_world.hpp"
#include "../core/material_work_claims.hpp"
#include "../core/material_handoff.hpp"
#endif
#include "../core/hide_processing.hpp"
#include <iostream>
#include <stdexcept>
using namespace genesis;
static void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
int main(){
    try{
#ifdef PG_MATERIAL_CAPACITY_FIXTURE
        {
            hides::Store stock{};
            material_work::Claims claims{};
            for(unsigned i=0;i<65;++i){
                const auto tile=65-i;
                hides::record(stock,tile,wildlife::rabbit,i+1);
                Tile input{};input.water=1;input.stone=1;
                unsigned budget=1;std::uint16_t biomass=1;
                check(hides::prepare_one(stock,i+1,tile,input,budget,true),
                      "actual local preparation beyond legacy site cap");
                check(cordage::make(stock.bindings,tile,biomass)&&!biomass,
                      "actual local binding beyond legacy site cap");
                check(claims.add(tile,3+i),"concurrent site reservation beyond legacy cap");
            }
            check(stock.prepared_count==65&&stock.bindings.count==65&&
                  claims.count==65&&hides::valid(stock,65)&&
                  !claims.add(1,99),"physical stock and exclusive reservation conservation");
            material_tools::Book tools{};
            std::uint16_t stone=1;
            check(material_tools::craft(tools,65,stone)&&!stone&&
                  !material_tools::craft(tools,65,stone)&&!material_tools::use(tools,64),
                  "one paid local implement, no free remote use");
            for(unsigned i=0;i<construction::tools::durability;++i)
                check(material_tools::use(tools,65)&&material_tools::valid(tools),"finite durability");
            check(!material_tools::use(tools,65)&&!material_tools::craft(tools,65,stone)&&
                  tools.used==construction::tools::durability,"worn tool requires new stone");
            stone=2;
            check(material_tools::craft(tools,66,stone)&&stone==1&&
                  !material_tools::repair(tools,66,stone),"full implement cannot be repaired");
            for(unsigned i=1;i<construction::tools::durability;++i)
                check(material_tools::use(tools,66),"actual wear before repair");
            check(material_tools::repair(tools,66,stone)&&!stone&&
                  tools.repairs==1&&tools.restored==construction::tools::durability-1&&
                  material_tools::valid(tools)&&!material_tools::repair(tools,66,stone),
                  "repair consumes stone, conserves actual restored durability");
            hides::Store raw{};
            for(unsigned i=0;i<65;++i)hides::record(raw,i,wildlife::rabbit,1);
            check(material_handoff::move_one(stock.prepared,stock.prepared_count,65,66)&&
                  !material_handoff::units(stock.prepared,stock.prepared_count,65)&&
                  material_handoff::units(stock.prepared,stock.prepared_count,66)==1&&
                  !material_handoff::move_one(stock.prepared,stock.prepared_count,66,68)&&
                  hides::valid(stock,65),"adjacent conserved handoff, remote transfer rejected");
            check(material_handoff::move_one(stock.prepared,stock.prepared_count,66,67)&&
                  material_handoff::move_one(stock.prepared,stock.prepared_count,67,68)&&
                  material_handoff::units(stock.prepared,stock.prepared_count,68)==1&&
                  !material_handoff::units(stock.prepared,stock.prepared_count,66)&&
                  hides::valid(stock,65),"multi-step material route remains conserved");
            check(material_handoff::move_one(stock.prepared,stock.prepared_count,68,67)&&
                  material_handoff::move_one(stock.prepared,stock.prepared_count,67,66),
                  "physical return steps");
            check(material_handoff::move_one(stock.prepared,stock.prepared_count,66,65)&&
                  material_handoff::move_one(stock.prepared,stock.prepared_count,65,64)&&
                  material_handoff::units(stock.prepared,stock.prepared_count,64)==2&&
                  hides::valid(stock,65),"existing local stock can receive a transported unit");
            check(raw.count==65&&!raw.discarded&&hides::valid(raw,1),
                  "raw lot capacity beyond legacy global cap");
        }
#endif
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
