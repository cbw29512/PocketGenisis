// Build separately with and without the experimental disease flag.
// The actual phase must use the compiled threshold and expose its receipt.
#define PG_LAB_GENESIS_ORIGIN_EXPERIMENT
#define PG_LAB_FAMILY_WINDOW_EXPERIMENT
#define PG_LAB_HIGHER_FERTILITY_EXPERIMENT
#define PG_LAB_PERSONALITY_DEVELOPMENT_EXPERIMENT
#define PG_LAB_PERSONALITY_PARENTHOOD_EXPERIMENT
#include "../tools/lab_full_run_io.hpp"
#include <iostream>
#include <memory>
#include <stdexcept>
using namespace genesis;
namespace policy=disease_introduction;

struct Capture {
    unsigned gates{},first_chance{};
    bool first_success{};
    static void receive(void* context,const DiseaseRollEvidence& r) noexcept {
        auto& c=*static_cast<Capture*>(context);
        if(r.kind!=DiseaseRollKind::introduction_gate)return;
        if(!c.gates){c.first_chance=r.chance;c.first_success=r.success;}
        ++c.gates;
    }
};
int main(){
    try{
        auto w=std::make_unique<World>();initialize(*w,42);
        w->tick=policy::interval;
        unsigned selected=0;
        bool found=false;
        // Locate a deterministic draw inside the difference between policies.
        for(unsigned seed=0;seed<100000;++seed){
            Rng r{seed};std::uint32_t value{};r.bounded(policy::faces,value);
            if(value>=policy::control_winning_faces&&value<500){selected=seed;found=true;break;}
        }
        if(!found)throw std::runtime_error("no matched probability fixture");
        w->streams[disease_events].state=selected;
        Capture c{};
        disease_roll_sink_context=&c;disease_roll_sink=Capture::receive;
        advance_diseases(*w,false);
        disease_roll_sink=nullptr;disease_roll_sink_context=nullptr;
        if(!c.gates||c.first_chance!=policy::winning_faces||
           c.first_success!=(policy::version!=0))
            throw std::runtime_error("actual disease introduction gate disagrees with compiled policy");
        std::cout<<storage::lab_full_archive_checkpoint::profile_identity()<<'\n';
        return 0;
    }catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}
}
