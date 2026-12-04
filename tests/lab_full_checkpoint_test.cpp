#include "../tools/lab_full_profile.hpp"
#include "../storage/lab_full_checkpoint.hpp"
#include <iostream>
#include <memory>
#include <stdexcept>
using namespace genesis;
namespace c=genesis::storage::lab_full_checkpoint;
static void check(bool ok,const char* why){
    if(!ok)throw std::runtime_error(why);
}
template<class F>static void rejects(F f,const char* why){
    try{f();}catch(const std::exception&){return;}
    throw std::runtime_error(why);
}
int main(){
    try{
        auto uninterrupted=std::make_unique<integrated::Simulation>();
        check(uninterrupted->create(47),"full checkpoint fixture founding rejected");
        check(garden::valid_for_world(uninterrupted->state().world,uninterrupted->state().garden),
              "new world did not initialize a valid Garden sanctuary");
        check(uninterrupted->state().garden.sanctuary.columns==1&&
              uninterrupted->state().garden.sanctuary.rows==1,
              "Garden footprint is not the approved single tile");
        for(unsigned i=0;i<600;++i)
            check(uninterrupted->step(60),"full checkpoint fixture step failed");
        check(integrated::valid(uninterrupted->state()),"source integrated state invalid");
        check(uninterrupted->state().garden.next_birth_id==
              uninterrupted->state().world.next_citizen_id,
              "Garden birth cursor did not reconcile with world identity");
        check(uninterrupted->state().garden.archive_count_seen==
              uninterrupted->state().world.archive_count,
              "Garden archive cursor did not reconcile with world history");
        const auto bytes=c::encode(uninterrupted->state());
        check(bytes.size()<c::limit,"full checkpoint exceeded its bounded size");
        auto snapshot=c::decode(bytes);
        check(c::valid(*snapshot),"decoded full checkpoint failed validation");
        auto resumed=std::make_unique<integrated::Simulation>();
        check(c::install(*resumed,*snapshot),"fresh simulation rejected full checkpoint");
        check(c::encode(resumed->state())==bytes,"full checkpoint did not round-trip exactly");
        check(resumed->state().garden.sanctuary.x==uninterrupted->state().garden.sanctuary.x&&
              resumed->state().garden.sanctuary.y==uninterrupted->state().garden.sanctuary.y&&
              resumed->state().garden.sanctuary.phase==uninterrupted->state().garden.sanctuary.phase,
              "Garden sanctuary or phase changed across full checkpoint restore");
        auto damaged=bytes;damaged.back()^=1;
        rejects([&]{(void)c::decode(damaged);},"full checkpoint CRC corruption accepted");
        damaged=bytes;damaged.pop_back();
        rejects([&]{(void)c::decode(damaged);},"truncated full checkpoint accepted");
        for(unsigned i=0;i<240;++i){
            check(uninterrupted->step(60),"uninterrupted continuation failed");
            check(resumed->step(60),"restored continuation failed");
            if(i%20==0)
                check(c::encode(uninterrupted->state())==c::encode(resumed->state()),
                      "restored full-engine state diverged from uninterrupted execution");
        }
        check(!c::install(*resumed,*snapshot),"simulation accepted a second restore");
        std::cout<<"PASS complete full-engine checkpoint and deterministic resume\n";
        return 0;
    }catch(const std::exception& e){
        std::cerr<<"FAIL full-engine checkpoint: "<<e.what()<<'\n';
        return 1;
    }
}
