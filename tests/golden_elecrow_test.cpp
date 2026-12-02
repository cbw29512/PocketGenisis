// Golden digests of the Elecrow device probe profile, captured before the
// world-step consolidation. Profile: elecrow_s3_n4r8_probe, which steps a
// World through detail::step_world_observed and has no integrated-profile
// macros. Digest is FNV-1a 64 of the legacy checkpoint bytes (rules 17,
// generation fixed at 1) at each year boundary.
#include "world_step.hpp"
#include "../storage/checkpoint.hpp"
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
    {1,1,0x9135ce854b1a84afull},{1,2,0x1422eb8bff3b9cf7ull},{1,3,0x1588b3dae1c58fbcull},
    {2,1,0xb46bad818f61dad5ull},{2,2,0xf029e432a84e4160ull},{2,3,0x8c4d8e0120e488efull},
    {5,1,0x0e01703a28be614bull},{5,2,0x5d15c0e3c38259feull},{5,3,0x3744c92f421cf831ull},
    {42,1,0x4f1a1cb562ebdaeeull},{42,2,0x67ad96a79f9096b6ull},{42,3,0x424f7a079a54b82full},
};
}
int main() {
    using namespace genesis;
    constexpr unsigned years=3;
    std::size_t n=0;
    for(auto seed: {1ull,2ull,5ull,42ull}) {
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
            const auto bytes=storage::encode(*world,1);
            const auto digest=fnv1a(bytes.data(),bytes.size());
            const auto& sample=expected[n++];
            if(sample.seed!=seed||sample.year!=year||sample.digest!=digest) {
                std::fprintf(stderr,"elecrow mismatch seed %llu year %u got 0x%016llx\n",
                    (unsigned long long)seed,year,(unsigned long long)digest);
                return 1;
            }
        }
    }
    if(n!=sizeof(expected)/sizeof(expected[0])){std::fputs("elecrow sample count\n",stderr);return 1;}
    std::puts("PASS elecrow golden digests");
    return 0;
}
