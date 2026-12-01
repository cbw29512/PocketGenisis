#define PG_DISPOSABLE_SCALE_PROBE
#define PG_ADVANCED_GEOLOGY_LAB_PROBE
#include "copper_work.hpp"
#include <iostream>
#include <memory>
#include <stdexcept>
using namespace genesis;
namespace cw=copper_work;
namespace m=mining;
namespace l=ore_logistics;
namespace tr=terrain_resources;
static void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
int main(){
    try{
        auto w=std::make_unique<World>();initialize(*w,43);
        auto geo=std::make_unique<tr::State>();
        construction::State buildings{};
        m::Site mine{};l::State logistics{};cw::State copper{};
        w->tick=30*ticks_per_year;w->descendant_count=3;w->next_citizen_id=6;
        for(unsigned i=0;i<3;++i){
            auto& c=w->descendants[i];c=Citizen{};c.id=i+3;c.parent1=1;c.parent2=2;
            c.birth_tick=1;c.x=i?13:10;c.y=10;c.purpose=Purpose::gatherer;
        }
        const auto tile=construction::location(w->descendants[0]);
        const auto store_tile=construction::location(w->descendants[1]);
        auto& deposit=geo->deposits[tile];deposit={8,tr::Mineral::copper,0};
        w->tiles[tile].wood=30;w->tiles[tile].stone=30;
        auto& ground=w->tiles[store_tile];ground.wood=30;ground.stone=30;
        const auto setup=[&](){
            ++w->tick;return l::mine_work(*w,*geo,buildings,mine,logistics,3,{true,true});
        };
        for(unsigned i=0;i<m::survey_ticks;++i)check(setup()!=m::Result::denied,"survey");
        check(setup()==m::Result::started,"mine paid");
        for(unsigned i=0;i<m::build_ticks;++i)check(setup()!=m::Result::denied,"mine labor");
        for(unsigned i=0;i<=l::build_ticks;++i){
            ++w->tick;check(l::build(*w,buildings,mine,logistics,4,true)!=l::Result::denied,"warehouse paid work");
        }
        const auto process=[&](bool trained=true){
            ++w->tick;return cw::work(*w,mine,logistics,copper,5,trained);
        };
        const auto dig=[&](){
            ++w->tick;return cw::mine_for_order(*w,*geo,buildings,mine,logistics,copper,3,{true,true});
        };
        const auto haul=[&](){
            ++w->tick;w->descendants[1].action=Action::idle;
            return cw::haul_for_order(*w,*geo,buildings,mine,logistics,copper,4,true);
        };
        check(!cw::order(*w,mine,logistics,copper).target_stock&&dig()==m::Result::denied,"no metal request");
        copper.target=2;
        check(dig()==m::Result::denied,"unbuilt processing cannot generate ore demand");
        check(process(false)==cw::Result::denied,"knowledge required");
        check(process()==cw::Result::started&&ground.wood==30-l::wood_cost-cw::wood_cost&&
              ground.stone==30-l::stone_cost-cw::stone_cost,"paid processing building");
        m::Site unrelated{};
        check(m::work(*w,*geo,buildings,unrelated,5,{true,true})==m::Result::denied&&
              unrelated.labor==0,"processing worker cannot prospect a different site in the same tick");
        for(unsigned i=0;i<cw::build_ticks;++i)check(process()!=cw::Result::denied,"actual building labor");
        check(cw::order(*w,mine,logistics,copper).target_stock==4,"output requirement derives ore order");
        const auto fuel=ground.wood;ground.wood=0;
        check(dig()==m::Result::denied&&process()==cw::Result::denied,"no fuel, no new extraction order");
        ground.wood=fuel;
        check(process()==cw::Result::denied,"no ore, no processing");
        check(dig()==m::Result::tool_crafted,"tool paid");
        for(unsigned i=0;i<4;++i)check(dig()==m::Result::extracted,"requested extraction");
        check(dig()==m::Result::denied&&deposit.remaining==4,"stop once extracted stock meets order");
        for(unsigned i=0;i<3;++i)check(haul()==l::Result::travel,"travel to mine");
        check(haul()==l::Result::picked_up&&logistics.cargo.units==4,"physical pickup");
        check(m::work(*w,*geo,buildings,unrelated,4,{true,true})==m::Result::denied&&
              unrelated.labor==0,"hauler cannot prospect another site in the pickup tick");
        check(dig()==m::Result::denied,"cargo counts against order");
        for(unsigned i=0;i<3;++i)check(haul()==l::Result::travel,"travel to warehouse");
        check(haul()==l::Result::delivered&&logistics.store.stock==4,"delivery");
        for(unsigned i=0;i<2;++i){
            check(process()==cw::Result::charged,"consume ore and fuel once");
            check(cw::work(*w,mine,logistics,copper,5,true)==cw::Result::denied,"no duplicate action");
            check(cw::valid(copper,logistics)&&l::conserved(mine,logistics),"charged batch accounted");
            for(unsigned j=1;j<cw::process_ticks;++j)check(process()==cw::Result::working,"processing time");
            check(process()==cw::Result::finished,"metal and residue output");
        }
        check(copper.metal==2&&copper.residue==2&&copper.fuel_used==4&&ground.wood==fuel-4,"paid output");
        check(logistics.consumed==4&&logistics.delivered==4&&!logistics.store.stock&&
              cw::valid(copper,logistics)&&l::conserved(mine,logistics),"end-to-end ore conservation");
        check(dig()==m::Result::denied&&haul()==l::Result::denied&&process()==cw::Result::denied,
              "satisfied order stops upstream and downstream work");
        std::cout<<"PASS copper production demand: paid extraction, transport, processing and conservation\n";
        return 0;
    }catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}
}
