// Longer-horizon digests of the default persistable profile, captured from
// commit bb5b9de (integrated::Simulation::step, before world_step). Seeds 1
// and 2, through 25 simulated years. Digest is FNV-1a 64 of integrated
// checkpoint rules 1, generation fixed at 1. Years 1 and 3 match the
// three-year golden table.
#include "../../storage/integrated_checkpoint.hpp"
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
    {1,1,0xe299fbd145699271ull},{1,3,0x003183dc4484f2abull},
    {1,10,0x422b5d652012ce50ull},{1,25,0xba5e79d9d232ed50ull},
    {2,1,0xfc2dd1f61b7edd4dull},{2,3,0xe8a5c5c2cf1b353dull},
    {2,10,0xfbe6c8fb41e0e0f9ull},{2,25,0xdc7f1df78f929434ull},
};
}
int main() {
    using namespace genesis;
    constexpr unsigned years=25;
    constexpr std::uint64_t cadence=60;
    std::size_t n=0;
    for(auto seed: {1ull,2ull}) {
        auto sim=std::make_unique<integrated::Simulation>();
        if(!sim->create(seed)){std::fprintf(stderr,"create failed seed %llu\n",(unsigned long long)seed);return 1;}
        for(unsigned year=1;year<=years;++year) {
            const auto end=static_cast<std::uint64_t>(year)*ticks_per_year;
            while(sim->state().world.tick<end) {
                if(!world_step::step(*sim,cadence)) {
                    std::fprintf(stderr,"step failed seed %llu tick %llu\n",
                        (unsigned long long)seed,(unsigned long long)sim->state().world.tick);
                    return 1;
                }
            }
            const bool recorded=year==1||year==3||year==10||year==25;
            if(!recorded) continue;
            const auto bytes=storage::integrated_checkpoint::encode(*sim,1);
            const auto digest=fnv1a(bytes.data(),bytes.size());
            const auto& sample=expected[n++];
            if(sample.seed!=seed||sample.year!=year||sample.digest!=digest) {
                std::fprintf(stderr,"persistable horizon mismatch seed %llu year %u got 0x%016llx\n",
                    (unsigned long long)seed,year,(unsigned long long)digest);
                return 1;
            }
        }
    }
    if(n!=sizeof(expected)/sizeof(expected[0])){std::fputs("persistable horizon count\n",stderr);return 1;}
    std::puts("PASS persistable horizon digests");
    return 0;
}
