// Longer-horizon digests of the Elecrow device probe, captured from commit
// bb5b9de (step_world, before world_step). Seeds 1 and 2, through 25
// simulated years. Digest is FNV-1a 64 of the legacy checkpoint, rules 17,
// generation fixed at 1. Years 1 and 3 match the three-year golden table.
#include "../../core/world_step.hpp"
#include "../../storage/checkpoint.hpp"
#include <cstdint>
#include <cstdio>
#include <memory>
namespace {
std::uint64_t fnv1a(const std::uint8_t* data,std::size_t size) noexcept {
    std::uint64_t hash=14695981039346656037ull;
    for(std::size_t i=0;i<size;++i){hash^=data[i];hash*=1099511628211ull;}
    return hash;
}
struct Sample {std::uint64_t seed;unsigned year;std::uint64_t digest;};
constexpr Sample expected[]={
    {1,1,0x9135ce854b1a84afull},{1,3,0x1588b3dae1c58fbcull},
    {1,10,0x1d9874e8c2993611ull},{1,25,0xd7b2e127dd5afcf6ull},
    {2,1,0xb46bad818f61dad5ull},{2,3,0x8c4d8e0120e488efull},
    {2,10,0x1d5d98fccd1bf4d9ull},{2,25,0x0278713abe230dbaull},
};
}
int main() {
    using namespace genesis;
    constexpr unsigned years=25;
    std::size_t n=0;
    for(auto seed: {1ull,2ull}) {
        auto world=std::make_unique<World>();
        initialize(*world,seed);
        Production produced{};
        const world_step::Rules laws=world_step::legacy_rules();
        for(unsigned year=1;year<=years;++year) {
            const auto end=static_cast<std::uint64_t>(year)*ticks_per_year;
            while(world->tick<end) {
                if(!world_step::step(*world,produced,laws)) {
                    std::fprintf(stderr,"step failed seed %llu tick %llu\n",
                        (unsigned long long)seed,(unsigned long long)world->tick);
                    return 1;
                }
            }
            const bool recorded=year==1||year==3||year==10||year==25;
            if(!recorded) continue;
            const auto bytes=storage::encode(*world,1);
            const auto digest=fnv1a(bytes.data(),bytes.size());
            const auto& sample=expected[n++];
            if(sample.seed!=seed||sample.year!=year||sample.digest!=digest) {
                std::fprintf(stderr,"elecrow horizon mismatch seed %llu year %u got 0x%016llx\n",
                    (unsigned long long)seed,year,(unsigned long long)digest);
                return 1;
            }
        }
    }
    if(n!=sizeof(expected)/sizeof(expected[0])){std::fputs("elecrow horizon count\n",stderr);return 1;}
    std::puts("PASS elecrow horizon digests");
    return 0;
}
