#define PG_DISPOSABLE_SCALE_PROBE
#define PG_ADVANCED_GEOLOGY_LAB_PROBE
#include "ore_logistics.hpp"
#include <iostream>
#include <memory>
#include <stdexcept>

using namespace genesis;
namespace m=mining;
namespace l=ore_logistics;
namespace tr=terrain_resources;
static void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
int main(){
    try{
        auto w=std::make_unique<World>();initialize(*w,43);
        auto geology=std::make_unique<tr::State>();
        construction::State buildings{};
        m::Site mine{};l::State logistics{};
        w->tick=30*ticks_per_year;w->descendant_count=2;w->next_citizen_id=5;
        for(unsigned i=0;i<2;++i){
            auto& c=w->descendants[i];c=Citizen{};c.id=i+3;
            c.parent1=1;c.parent2=2;c.birth_tick=1;c.x=10;c.y=10;
            c.purpose=Purpose::gatherer;
        }
        auto& miner=w->descendants[0];auto& hauler=w->descendants[1];
        hauler.x=13;
        const auto tile=construction::location(miner);
        auto& deposit=geology->deposits[tile];deposit={6,tr::Mineral::iron,0};
        auto& ground=w->tiles[tile];ground.wood=20;ground.stone=20;
        const auto dig=[&](){
            ++w->tick;return l::mine_work(*w,*geology,buildings,mine,logistics,3,{true,true});
        };
        for(unsigned i=0;i<m::survey_ticks;++i)check(dig()!=m::Result::denied,"survey");
        check(dig()==m::Result::started,"mine started");
        for(unsigned i=0;i<m::build_ticks;++i)check(dig()!=m::Result::denied,"construction");
        check(dig()==m::Result::tool_crafted,"tool");
        for(unsigned i=0;i<6;++i)check(dig()==m::Result::extracted,"extract");
        check(mine.stock==6&&!deposit.remaining,"finite initial extraction");
        auto& warehouse_ground=w->tiles[construction::location(hauler)];
        warehouse_ground.wood=20;warehouse_ground.stone=20;
        const auto build=[&](){
            ++w->tick;return l::build(*w,buildings,mine,logistics,4,true);
        };
        check(build()==l::Result::started,"warehouse started");
        check(warehouse_ground.wood==14&&warehouse_ground.stone==18,"warehouse paid");
        for(unsigned i=0;i<l::build_ticks;++i)
            check(build()!=l::Result::denied,"warehouse labor");
        const auto haul=[&](std::uint64_t worker=4,bool trained=true){
            ++w->tick;
            auto* c=l::worker_at(*w,worker);
            if(c)c->action=Action::idle;
            return l::haul(*w,mine,logistics,worker,trained);
        };
        check(haul(4,false)==l::Result::denied,"untrained worker");
        for(unsigned i=0;i<3;++i)check(haul()==l::Result::travel,"walk to mine");
        check(haul()==l::Result::picked_up&&mine.stock==2&&logistics.cargo.units==4,
              "finite physical pickup");
        check(l::haul(*w,mine,logistics,4,true)==l::Result::denied,"one action per tick");
        hauler.thirst=12;
        check(haul()==l::Result::denied&&logistics.cargo.units==4,"survival interruption");
        hauler.thirst=0;
        check(haul(3)==l::Result::denied,"cannot steal living worker cargo");
        check(haul()==l::Result::travel&&hauler.x==11,"carry one step");
        // Actual archived identity and final position supply recovery location.
        w->archive[0].citizen=hauler;w->archive[0].death_tick=w->tick;
        w->archive[0].cause=DeathCause::old_age;
        w->archive_count=1;w->descendant_count=1;
        check(haul(3)==l::Result::denied&&miner.x==10,"no remote recovery or hidden archive navigation");
        // The replacement encounters the cargo via ordinary movement.
        ++w->tick;move_toward(miner,11,10);
        check(haul(3)==l::Result::recovered&&logistics.cargo.carrier==3,"recover cargo locally");
        for(unsigned i=0;i<2;++i)check(haul(3)==l::Result::travel,"walk to store");
        check(haul(3)==l::Result::delivered&&logistics.store.stock==4,"delivery");
        for(unsigned i=0;i<3;++i)check(haul(3)==l::Result::travel,"return to mine");
        check(haul(3)==l::Result::picked_up&&logistics.cargo.units==2,"remaining ore");
        for(unsigned i=0;i<3;++i)check(haul(3)==l::Result::travel,"second trip");
        check(haul(3)==l::Result::delivered&&logistics.store.stock==6,"all ore delivered");
        check(l::conserved(mine,logistics)&&!mine.stock&&!logistics.cargo.units,
              "deposit to warehouse conservation");
        check(haul(3)==l::Result::denied,"no phantom ore");
        std::cout<<"PASS ore logistics: paid store, travel, bounded cargo and recovery\n";
        return 0;
    }catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<'\n';return 1;}
}
