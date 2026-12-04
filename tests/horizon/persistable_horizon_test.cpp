// Longer-horizon digests of the physical-surface persistable profile with
// checkpoint schema version 3 and physical rules 6. Seeds 1 and 2 through 25
// simulated years. Digest is FNV-1a 64 of the canonical checkpoint.
#include "../../storage/integrated_checkpoint.hpp"
#include <cstdint>
#include <cstdio>
#include <memory>
namespace {
struct Sample {std::uint64_t seed;unsigned year;std::uint64_t digest;};
constexpr Sample expected[]={
    {1,1,0x5df0f5a653cdbd44ull},{1,3,0x874c36fda4aa2307ull},
    {1,10,0xfada216d7f40d419ull},{1,25,0x85b50c0f34d55b42ull},
    {2,1,0x88a94a318533c0a0ull},{2,3,0x7bea611fcefe53ffull},
    {2,10,0x73c8cef21c9f162cull},{2,25,0xf8bf079e83b33f5eull},
};
std::uint64_t fnv1a(const std::uint8_t* data,std::size_t size) noexcept {
    std::uint64_t hash=14695981039346656037ull;
    for(std::size_t i=0;i<size;++i){hash^=data[i];hash*=1099511628211ull;}
    return hash;
}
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
