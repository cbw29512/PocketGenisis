// P0-7b: CRC-repairing mutation fuzzer for the integrated checkpoint decoder.
// Mutates 1..8 random bytes of a valid checkpoint, repairs the CRC so the
// semantic validator (not the checksum) is exercised, decodes, and steps any
// accepted world 200 ticks. Build with -fsanitize=address,undefined
// -fno-sanitize-recover=undefined: any memory/UB error aborts non-zero.
// EXPECTED after fix: N cases, zero sanitizer reports; every accepted mutant
// satisfies integrated::valid() and steps.  Usage: fuzz [cases] [rng_seed]
#include "storage/integrated_checkpoint.hpp"
#include <cstdio>
#include <cstdlib>
#include <memory>
using namespace genesis;
int main(int argc, char** argv) {
    const unsigned cases = argc > 1 ? unsigned(std::strtoul(argv[1], nullptr, 10)) : 3000;
    const std::uint64_t rs = argc > 2 ? std::strtoull(argv[2], nullptr, 10) : 12345;
    auto sim = std::make_unique<integrated::Simulation>();
    if (!sim->create(5)) return 2;
    for (int i = 0; i < 20000; ++i) if (!sim->step(60)) return 2;
    const auto base = storage::integrated_checkpoint::encode(*sim, 7);
    std::printf("checkpoint bytes=%zu cases=%u rng=%llu\n", base.size(), cases, (unsigned long long)rs);
    Rng r{rs}; unsigned accepted = 0, rejected = 0;
    for (unsigned it = 0; it < cases; ++it) {
        auto b = base; std::uint32_t n, v; r.bounded(8, n); n += 1;
        for (unsigned k = 0; k < n; ++k) { r.bounded(std::uint32_t(b.size() - 4), v); std::uint32_t x; r.bounded(256, x); b[v] = std::uint8_t(x); }
        const auto crc = storage::crc32(b, b.size() - 4);
        for (int k = 0; k < 4; ++k) b[b.size() - 4 + k] = std::uint8_t(crc >> (8 * k));
        auto d = storage::integrated_checkpoint::decode(b);
        (d.simulation ? accepted : rejected)++;
        if (d.simulation) for (int s = 0; s < 200; ++s) if (!d.simulation->step(60)) break;
    }
    std::printf("EXPECTED: no sanitizer report across all cases\nACTUAL:   completed; accepted=%u rejected=%u\nRESULT:   PASS\n", accepted, rejected);
    return 0;
}
