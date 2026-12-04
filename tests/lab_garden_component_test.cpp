#include "../tools/lab_full_profile.hpp"
#include "../storage/lab_garden_component.hpp"
#include <cstring>
#include <iostream>
#include <stdexcept>
using namespace genesis;
namespace c=genesis::storage::lab_garden;
static void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
template<class F>static void rejects(F f,const char* why){
    try{f();}catch(const std::exception&){return;}
    throw std::runtime_error(why);
}
int main(){
    try{
        integrated::Simulation sim;
        check(sim.create(73),"Garden checkpoint fixture creation failed");
        World world=sim.state().world;
        garden::State state=sim.state().garden;
        world.tick=200;
        const auto x=state.sanctuary.x,y=state.sanctuary.y;
        for(unsigned i=0;i<2;++i){
            Citizen child{};child.id=3+i;child.parent1=1;child.parent2=2;
            child.birth_tick=100+i*100;child.x=x;child.y=y;
            child.health=100;child.lifespan_years=70;child.action=Action::idle;
            world.descendants[i]=child;
        }
        world.descendant_count=2;world.next_citizen_id=5;
        check(garden::complete_integrated_tick(world,state),
              "Garden pending-child state could not be reconciled");
        check(state.pending_count==2&&garden::valid_for_world(world,state),
              "Garden checkpoint fixture is not semantically valid");
        const auto bytes=c::encode(world,state);
        const auto restored=c::decode(bytes,world);
        check(c::encode(world,restored->state)==bytes,
              "Garden component did not round-trip exactly");
        check(restored->state.pending_count==2&&
              restored->state.pending[1].id==4&&
              restored->state.sanctuary.phase==founder_policy::Phase::observing,
              "Garden component omitted pending adulthood or phase");

        auto wrong_context=world;++wrong_context.tick;
        rejects([&]{(void)c::decode(bytes,wrong_context);},
                "Garden component accepted a different world tick");
        auto bad_phase=bytes;bad_phase[54]=255;
        const auto checksum=storage::crc32(bad_phase,bad_phase.size()-4);
        std::memcpy(bad_phase.data()+bad_phase.size()-4,&checksum,sizeof(checksum));
        rejects([&]{(void)c::decode(bad_phase,world);},
                "Garden component accepted an invalid sanctuary phase");
        auto bad_crc=bytes;bad_crc[20]^=0x40;
        rejects([&]{(void)c::decode(bad_crc,world);},
                "Garden component accepted a corrupt checksum");
        rejects([&]{(void)c::decode(storage::Bytes(bytes.begin(),bytes.end()-1),world);},
                "Garden component accepted a truncated payload");
        std::cout<<"PASS Garden checkpoint context, queue, phase and corruption validation\n";
        return 0;
    }catch(const std::exception& e){
        std::cerr<<"FAIL Garden checkpoint: "<<e.what()<<'\n';return 1;
    }
}
