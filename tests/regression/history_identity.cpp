#include "../../observatory/identified_attachment.hpp"
#include <iostream>
#include <memory>
#include <stdexcept>

using namespace genesis;
namespace id = storage::world_identity;
namespace cp = storage::identified_checkpoint;
namespace mf = storage::identity_manifest;
using observatory::attach_identified_snapshot;

static void check(bool ok, const char* why) {
    if (!ok) throw std::runtime_error(why);
}

int main() {
    try {
        id::Uuid entropy{};
        entropy[0] = 1;
        const auto expected = id::make(entropy, 123, false);
        entropy[0] = 2;
        const auto foreign = id::make(entropy, 123, false);
        auto sim = std::make_unique<integrated::Simulation>();
        check(sim->create(42), "create disposable integrated world");
        const auto manifest = mf::encode(expected);
        const auto a = cp::encode(expected, *sim, 1);
        for (unsigned i = 0; i < 60; ++i)
            check(sim->step(60), "advance authoritative simulation");
        const auto b = cp::encode(expected, *sim, 2);
        auto snapshot = attach_identified_snapshot(manifest, a, b);
        check(snapshot.journal.has_value() && snapshot.generation == 2,
              "latest verified generation attaches");
        check(snapshot.journal->binding().world_id ==
              "01000000-0000-4000-8000-000000000000", "manifest UUID preserved");
        check(snapshot.journal->binding().seed == sim->state().world.seed,
              "seed comes from recovered world");
        check(snapshot.journal->cursor_tick() == 60 &&
              !snapshot.journal->coverage().continuous_from_founding &&
              !snapshot.journal->gaps().empty(), "late attachment preserves gap");
        check(!attach_identified_snapshot(manifest, a, cp::encode(foreign, *sim, 2)).journal,
              "same seed, different UUID rejected");
        check(!attach_identified_snapshot(mf::encode(foreign), a, b).journal,
              "foreign expected identity rejected");
        check(!attach_identified_snapshot({}, a, b).journal,
              "missing manifest rejected");
        auto damaged = manifest;
        damaged.back() ^= 1;
        check(!attach_identified_snapshot(damaged, a, b).journal,
              "corrupt manifest rejected");
        auto torn = b;
        torn.pop_back();
        check(!attach_identified_snapshot(manifest, a, torn).journal,
              "degraded generation not silently published");
        const auto bare = storage::integrated_checkpoint::encode(*sim, 2);
        check(!attach_identified_snapshot(manifest, bare, bare).journal,
              "legacy seed-only checkpoint not silently bound");
        const auto official = id::make(entropy, 123, true);
        check(!attach_identified_snapshot(mf::encode(official), a, b).journal,
              "official world unavailable in v1");
        check(cp::encode(expected, *sim, 2) == b,
              "observer does not modify authoritative state");
        std::cout << "PASS identified snapshot: permanent UUID, generation, late gap and foreign-world refusal\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "FAIL identified snapshot: " << error.what() << '\n';
        return 1;
    }
}
