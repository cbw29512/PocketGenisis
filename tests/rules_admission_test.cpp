// WP02 admission guard. Legacy bytes and simulation mechanics are unchanged.
#include "../storage/integrated_checkpoint.hpp"
#include <cstdio>
#include <memory>
#include <stdexcept>

using namespace genesis;
namespace codec=storage::integrated_checkpoint;
static void require(bool ok,const char* why) {
    if(!ok) throw std::runtime_error(why);
}
static void refused(const integrated::State& state,const integrated::Observation& obs) {
    auto ordinary=std::make_unique<integrated::Simulation>();
    require(!ordinary->restore(state,obs)&&!ordinary->ready(),"ordinary restore accepted incompatible laws");
    auto archived=std::make_unique<integrated::Simulation>();
    require(!archived->restore_with_population(state,obs,valid_population)&&!archived->ready(),
            "archive restore accepted incompatible laws");
}
int main() {
    try {
        auto source=std::make_unique<integrated::Simulation>();
        require(source->create(42),"create");
        for(unsigned i=0;i<3600;++i) require(source->step(60),"advance");
        auto state=std::make_unique<integrated::State>(source->state());
        const auto original=state->laws;
        const auto obs=source->observation();
        auto same=std::make_unique<integrated::Simulation>();
        require(same->restore(*state,obs),"matching laws rejected");
        auto archive=std::make_unique<integrated::Simulation>();
        require(archive->restore_with_population(*state,obs,valid_population),"matching archive laws rejected");
        state->laws.id=world_step::legacy_rules_id;refused(*state,obs);
        state->laws=original;state->laws.mechanic_bits^=1;refused(*state,obs);
        state->laws=original;state->laws.cadence+=1;refused(*state,obs);
        state->laws={0,1,0};refused(*state,obs);
        state->laws={0,0,60};refused(*state,obs);
        state->laws={};
        auto old=std::make_unique<integrated::Simulation>();
        require(old->restore(*state,obs),"legacy sentinel rejected");
        auto encoded=codec::encode(*source,1);
        auto loaded=codec::decode(encoded);
        require(bool(loaded.simulation),"existing checkpoint rejected");
        for(unsigned i=0;i<3600;++i) {
            require(source->step(60)&&same->step(60)&&old->step(60)&&loaded.simulation->step(60),
                    "replay stopped");
        }
        const auto expected=codec::encode(*source,2);
        require(codec::encode(*same,2)==expected&&codec::encode(*old,2)==expected&&
                codec::encode(*loaded.simulation,2)==expected,"replay mismatch");
        std::puts("PASS WP02 direct state rules admission and legacy replay");
        return 0;
    } catch(const std::exception& e) {
        std::fprintf(stderr,"FAIL WP02 rules admission: %s\n",e.what());
        return 1;
    }
}
