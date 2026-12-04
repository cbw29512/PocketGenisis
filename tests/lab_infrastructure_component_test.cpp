#include "../tools/lab_full_profile.hpp"
#include "../storage/lab_infrastructure_component.hpp"
#include <iostream>
#include <stdexcept>
using namespace genesis;
namespace c=storage::lab_infrastructure;
static void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
template<class F>static void rejects(F f,const char* why){
    try{f();}catch(const std::exception&){return;}
    throw std::runtime_error(why);
}
int main(){
    try{
        auto sim=std::make_unique<integrated::Simulation>();
        check(sim->create(1),"actual world admitted");
        const auto empty=c::encode(sim->state());
        auto x=c::decode(empty,sim->state().world,sim->state().knowledge);
        auto state=std::make_unique<integrated::State>(sim->state());
        c::install(*state,*x);
        check(c::encode(*state)==empty,"initial state roundtrip");
        // Controlled nondefault storage fixture: existing physical food,
        // not invented population or knowledge. Model a paid deposit.
        for(unsigned i=0;i<600;++i)
            check(world_step::step(*sim,60),"real initial world tick");
        *state=sim->state();
        auto& f=state->reserve;
        // Select a real remaining land-food stock after the 600-tick run.
        // Tile zero is not guaranteed to retain food: it may be ocean or
        // may have been consumed by the simulation. Do not fabricate stock.
        std::size_t stock_tile=state->world.tiles.size();
        for(std::size_t i=0;i<state->world.tiles.size();++i) {
            const auto& candidate=state->world.tiles[i];
            if(candidate.surface==Surface::land&&candidate.water_body_id==0&&
               candidate.food>=2) {
                stock_tile=i;
                break;
            }
        }
        check(stock_tile<state->world.tiles.size(),
              "fixture has no remaining land food stock for a real deposit");
        auto& tile=state->world.tiles[stock_tile];
        tile.food-=2;f.deposited=2;f.balance=1;f.target=12;f.refilling=true;
        check(storage::batches::add(f.lots,840),"real food batch");
        f.drying_ready=660;f.drying_fuel=1;
        const auto bytes=c::encode(*state);
        x=c::decode(bytes,state->world,state->knowledge);
        check(x->reserve.lots.expiry[0]==840&&x->reserve.drying_ready==660&&
              x->reserve.target==12&&x->reserve.refilling,"expiry and drying state preserved");
        auto bad=bytes;bad.back()^=1;
        rejects([&]{(void)c::decode(bad,state->world,state->knowledge);},"corrupt CRC rejected");
        ++state->world.tick;
        rejects([&]{(void)c::decode(bytes,state->world,state->knowledge);},"foreign tick rejected");
        --state->world.tick;
        auto twin=std::make_unique<integrated::State>(*state);
        c::install(*twin,*x);
        check(c::encode(*twin)==bytes,"nondefault exact roundtrip");
        // Actual existing food-store transactions execute across both
        // deadlines. Resume at the same calendar and compare conservation.
        for(auto tick:{660ull,840ull,4260ull}){
            while(state->world.tick<tick){
                ++state->world.tick;++twin->world.tick;
                exceptional::Event a{},b{};
                check(exceptional::advance(state->world,state->falls,a)&&
                      exceptional::advance(twin->world,twin->falls,b),"annual schedule continues");
            }
            storage::advance_batches(tick,state->reserve);
            storage::advance_batches(tick,twin->reserve);
            check(c::encode(*state)==c::encode(*twin),"identical food expiry and drying replay");
        }
        check(state->reserve.balance==0&&state->reserve.dried==1&&
              state->reserve.spoiled==2,"both real batches expire once");
        ++state->reserve.deposited;
        rejects([&]{(void)c::encode(*state);},"invalid food ledger rejected");
        std::cout<<"PASS lab infrastructure storage and food deadline replay bytes="<<bytes.size()<<'\n';
        return 0;
    }catch(const std::exception& ex){std::cerr<<"FAIL "<<ex.what()<<'\n';return 1;}
}
