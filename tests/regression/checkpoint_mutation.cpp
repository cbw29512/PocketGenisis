// Permanent safety regression derived from audit/p0_repro/p0_07b.
// Exercise semantic admission, not merely the CRC check. All mutations are
// confined to an in-memory disposable checkpoint; no device or save I/O.
#include "storage/integrated_checkpoint.hpp"
#include <cstdlib>
#include <iostream>
#include <limits>
#include <memory>
#include <stdexcept>
#include <string>

using namespace genesis;
namespace codec=storage::integrated_checkpoint;
static void require(bool condition,const char* message) {
    if(!condition)throw std::runtime_error(message);
}
int main(int argc,char** argv) {
    unsigned sample=0;
    std::uint64_t random_seed=12345;
    try {
        const auto count=argc>1?std::stoull(argv[1]):3000ULL;
        if(argc>2)random_seed=std::stoull(argv[2]);
        require(count>0&&count<=1000000,"invalid mutation count");
        auto original=std::make_unique<integrated::Simulation>();
        require(original->create(5),"fixture creation failed");
        for(unsigned i=0;i<20000;++i)
            require(original->step(60),"fixture step failed");
        const auto base=codec::encode(*original,7);
        require(base.size()>4&&base.size()-4<=std::numeric_limits<std::uint32_t>::max(),
                "fixture size invalid");
        auto control=codec::decode(base);
        require(bool(control.simulation)&&codec::encode(*control.simulation,7)==base,
                "unmodified control failed canonical roundtrip");
        control.simulation.reset();
        Rng rng{random_seed};
        unsigned accepted=0,rejected=0,paused=0;
        for(sample=0;sample<count;++sample) {
            auto mutated=base;
            std::uint32_t edits{},offset{},value{};
            require(rng.bounded(8,edits),"mutation draw failed");
            for(unsigned k=0;k<=edits;++k) {
                require(rng.bounded(static_cast<std::uint32_t>(mutated.size()-4),offset)&&
                        rng.bounded(256,value),"byte mutation draw failed");
                mutated[offset]=static_cast<std::uint8_t>(value);
            }
            const auto crc=storage::crc32(mutated,mutated.size()-4);
            for(unsigned k=0;k<4;++k)
                mutated[mutated.size()-4+k]=static_cast<std::uint8_t>(crc>>(8*k));
            auto decoded=codec::decode(mutated);
            if(!decoded.simulation) {
                require(!decoded.error.empty(),"rejection without diagnostic");
                ++rejected;continue;
            }
            ++accepted;
            auto& world=*decoded.simulation;
            require(world.ready()&&integrated::valid(world.state()),
                    "decoded state violated semantic invariants");
            // Use its admitted cadence, not the original fixture's cadence:
            // a mismatch would falsely skip all subsequent runtime coverage.
            const auto cadence=world.state().cadence;
            require(cadence>0,"running checkpoint missing cadence");
            for(unsigned step=0;step<200;++step) {
                if(!world.step(cadence)) {
                    // A failed transition must latch the engine closed.
                    require(!world.ready(),"failed step left world ready");
                    ++paused;break;
                }
            }
            if(world.ready())
                require(integrated::valid(world.state()),"post-step state violated invariants");
        }
        require(accepted+rejected==count&&accepted>0&&rejected>0,
                "insufficient mutation coverage");
        std::cout<<"CHECKPOINT_FUZZ seed="<<random_seed<<" cases="<<count
                 <<" accepted="<<accepted<<" rejected="<<rejected
                 <<" fail_closed_pauses="<<paused<<'\n';
        std::cout<<"PASS checkpoint mutation admission and bounded continuation\n";
        return 0;
    }catch(const std::exception& e) {
        std::cerr<<"FAIL checkpoint mutation seed="<<random_seed
                 <<" sample="<<sample<<" "<<e.what()<<'\n';
        return 1;
    }
}
