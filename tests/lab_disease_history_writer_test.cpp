// Controlled actual disease phase and evidence writer; no year-scale run.
#define PG_LAB_MVP_WIRING_EXPERIMENT
#define PG_CONFLICT_GATE_FACES 500
#define PG_CONFLICT_ESCALATION_FACES 500
#define PG_CONFLICT_MAX_DAMAGE 100
#include "../tools/lab_full_profile.hpp"
#include "../tools/lab_disease_evidence.hpp"
#include <iostream>
#include <memory>
#include <stdexcept>
using namespace genesis;
static void check(bool ok,const char* message){if(!ok)throw std::runtime_error(message);}
int main(int argc,char** argv){
    if(argc!=2)return 1;
    try{
        auto w=std::make_unique<World>();initialize(*w,42);
        w->descendant_count=2;w->next_citizen_id=5;
        for(unsigned i=0;i<2;++i){auto& c=w->descendants[i];c.id=3+i;c.birth_tick=1;
            c.x=10;c.y=10;c.health=100;c.hunger=0;c.thirst=0;c.diseases[0].resistance=0;}
        auto& target=w->descendants[0];auto& source=w->descendants[1];
        w->tick=600;source.diseases[0].illness=disease_rules[0].duration;
        for(std::uint64_t seed=0;;++seed){Rng r{seed};std::uint32_t face{};r.bounded(10000,face);
            if(face<1000){w->streams[disease_events].state=seed;break;}}
        const std::string prefix=argv[1];
        {
            auto writer=std::make_unique<lab::DiseaseEvidence>(prefix+"-first");
            check(advance_diseases(*w,true)&&target.diseases[0].illness==disease_rules[0].duration,
                  "real contact onset");writer->flush();
            w->tick+=60;check(advance_diseases(*w,true),"first actual pulse");writer->flush();
        }
        {
            auto writer=std::make_unique<lab::DiseaseEvidence>(prefix+"-second");
            for(unsigned i=1;i<disease_rules[0].duration;++i){w->tick+=60;
                check(advance_diseases(*w,true),"actual recovery phase");writer->flush();}
            check(target.health&&!target.diseases[0].illness,"real recovery");
        }
        return 0;
    }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 2;}
}
