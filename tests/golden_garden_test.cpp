// Golden digests of the Garden profile, captured from commit bb5b9de
// (core before garden::step was routed through world_step). Profile:
// garden::step, sanctuary at the origin, 3 by 3, founding, cohort 1.
// Digest is FNV-1a 64 of the legacy checkpoint bytes (rules 17, generation
// fixed at 1) with the sanctuary phase mixed in, at each year boundary.
#include "../core/garden_tick.hpp"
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
std::uint64_t digest(const genesis::World& w,genesis::founder_policy::Phase phase) {
    const auto bytes=genesis::storage::encode(w,1);
    auto hash=fnv1a(bytes.data(),bytes.size());
    hash^=static_cast<std::uint8_t>(phase);
    hash*=1099511628211ull;
    return hash;
}
struct Sample {std::uint64_t seed;unsigned year;std::uint64_t digest;};
constexpr Sample expected[]={
    {1,1,0x750f83718dac3c20ull},{1,2,0x8bc5a3831c9760beull},{1,3,0x7b767be32d7ece35ull},
    {2,1,0x76455328b31587fcull},{2,2,0x7151fab1fb8ee318ull},{2,3,0x86f01431076fc26aull},
    {5,1,0xac6f6b6861c79f32ull},{5,2,0xcfdafc352013a683ull},{5,3,0xe53b2f4f1f7119acull},
    {42,1,0xa4ae9cf1727ddcb8ull},{42,2,0xe883f67a4f919763ull},{42,3,0xdc8419f0cb3f5292ull},
};
}
int main() {
    using namespace genesis;
    constexpr unsigned years=3;
    std::size_t n=0;
    for(auto seed: {1ull,2ull,5ull,42ull}) {
        auto world=std::make_unique<World>();
        founder_policy::Sanctuary s{0,0,3,3,founder_policy::Phase::founding};
        if(!garden::initialize_garden_world(*world,seed,s)) {
            std::fprintf(stderr,"garden create failed seed %llu\n",(unsigned long long)seed);
            return 1;
        }
        Production produced{};
        for(unsigned year=1;year<=years;++year) {
            const auto end=static_cast<std::uint64_t>(year)*ticks_per_year;
            while(world->tick<end) {
                if(!garden::step(*world,s,produced,1)) {
                    std::fprintf(stderr,"garden step failed seed %llu tick %llu\n",
                        (unsigned long long)seed,(unsigned long long)world->tick);
                    return 1;
                }
            }
            const auto got=digest(*world,s.phase);
            const auto& sample=expected[n++];
            if(sample.seed!=seed||sample.year!=year||sample.digest!=got) {
                std::fprintf(stderr,"garden mismatch seed %llu year %u got 0x%016llx\n",
                    (unsigned long long)seed,year,(unsigned long long)got);
                return 1;
            }
        }
    }
    if(n!=sizeof(expected)/sizeof(expected[0])){std::fputs("garden sample count\n",stderr);return 1;}
    std::puts("PASS garden golden digests");
    return 0;
}
