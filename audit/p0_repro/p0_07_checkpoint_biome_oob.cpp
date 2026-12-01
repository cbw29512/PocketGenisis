// P0-7 (audit D7, promoted to P0): a CRC-valid checkpoint with an out-of-range
// terrain biome is accepted by decode()/restore() and then indexes
// terrain_resources::profiles[biome] out of bounds at core/terrain_renewal.hpp:42
// (also :77, :94, :99). storage/integrated_ecology_fields.hpp:24 reads the byte
// without a range check; integrated::valid() (integrated_world.hpp:64-136)
// never checks terrain.
// Two reproductions: (A) in-memory restore of a State with biome=0xFF;
// (B) byte-level: encode a valid world, patch the biome byte of tile 0, fix the
// CRC, decode. Fixed engine: both are rejected before any step.
// Build with -fsanitize=address,undefined to see the OOB report when not fixed.
#include "storage/integrated_checkpoint.hpp"
#include "common.hpp"
#include <algorithm>
#include <cstring>
#include <vector>
#include <memory>
using namespace genesis;
int main(int argc, char** argv) {
    const bool step_after = argc > 1 && std::strcmp(argv[1], "--step") == 0;
    auto sim = std::make_unique<integrated::Simulation>();
    PG_SETUP(sim->create(5), "seed 5 founding rejected");
    for (int i = 0; i < 600; ++i) PG_SETUP(sim->step(60), "step failed");
    // (A) in-memory
    auto bad = std::make_unique<integrated::State>(sim->state());
    bad->terrain.cells[0].biome = static_cast<terrain_probe::Biome>(0xFF);
    auto restored = std::make_unique<integrated::Simulation>();
    const bool a_accepted = restored->restore(*bad, sim->observation());
    // (B) byte level: locate the 18,000-byte terrain section (elevation,
    // moisture, biome per tile; storage/integrated_ecology_fields.hpp:24) by
    // searching for the live terrain bytes, then patch tile 0's biome.
    auto base = storage::integrated_checkpoint::encode(*sim, 7);
    std::vector<std::uint8_t> needle;
    for (const auto& c : sim->state().terrain.cells) { needle.push_back(c.elevation); needle.push_back(c.moisture); needle.push_back(static_cast<std::uint8_t>(c.biome)); }
    auto it = std::search(base.begin(), base.end(), needle.begin(), needle.end());
    PG_SETUP(it != base.end(), "could not locate terrain section");
    const std::size_t offset = std::size_t(it - base.begin()) + 2;
    auto bytes = base; bytes[offset] = 0xFF;
    const auto crc = storage::crc32(bytes, bytes.size() - 4);
    for (int k = 0; k < 4; ++k) bytes[bytes.size() - 4 + k] = std::uint8_t(crc >> (8 * k));
    auto decoded = storage::integrated_checkpoint::decode(bytes);
    const bool b_accepted = static_cast<bool>(decoded.simulation);
    std::printf("checkpoint bytes=%zu, tile-0 biome byte offset=%zu\n", base.size(), offset);
    std::printf("(A) restore(State with biome=255) accepted=%d\n(B) decode(CRC-valid bytes, biome=255) accepted=%d\n",
                a_accepted, b_accepted);
    if (step_after && b_accepted) {
        std::printf("stepping decoded world (UBSan/ASan will report the OOB read if built with sanitizers)...\n");
        std::fflush(stdout);
        for (int s = 0; s < 120; ++s) if (!decoded.simulation->step(60)) break;
    }
    PG_EXPECT(!a_accepted && !b_accepted,
              "out-of-range biome is rejected at restore/decode (no world admitted)",
              "restore accepted=%d, decode accepted=%d", a_accepted, b_accepted);
}
