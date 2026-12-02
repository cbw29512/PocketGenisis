#pragma once
// Host-only read-only attachment to existing identified checkpoint formats.
// Select the integrated profile BEFORE any journal/core header defines Citizen.
#include "../storage/identified_checkpoint.hpp"
#include "../storage/identity_manifest.hpp"
#include "journal.hpp"
#include <exception>
#include <optional>
#include <string>
#include <utility>

namespace genesis::observatory {
struct CheckpointAttachment {
    std::optional<Journal> journal;
    std::uint64_t generation{};
    std::string error;
};

// Reuse the UUID bytes recorded by the authoritative storage owner.
// This conversion neither generates an identity nor derives one from the seed.
inline std::string uuid_text(const storage::world_identity::Uuid& uuid) {
    constexpr char hex[] = "0123456789abcdef";
    std::string result;
    result.reserve(36);
    for (std::size_t i = 0; i < uuid.size(); ++i) {
        if (i == 4 || i == 6 || i == 8 || i == 10) result.push_back('-');
        result.push_back(hex[uuid[i] >> 4]);
        result.push_back(hex[uuid[i] & 15]);
    }
    return result;
}

// The manifest must be the independently retained expected identity, not
// one reconstructed from a checkpoint. Existing CRCs detect corruption;
// they are not signatures. Never attach to a degraded or ambiguous world.
// A late snapshot is not a reconstruction of missing history.
inline CheckpointAttachment attach_identified_snapshot(
    const storage::Bytes& manifest,
    const storage::Bytes& slot_a,
    const storage::Bytes& slot_b) {
    try {
        const auto expected = storage::identity_manifest::decode(manifest);
        if (!expected.valid) return {std::nullopt, 0, expected.error};
        // v1 observatory supports experimental bindings only.
        if (expected.identity.official)
            return {std::nullopt, 0, "official observatory contract unavailable"};
        auto recovery = storage::identified_checkpoint::recover(
            slot_a, slot_b, expected.identity);
        const auto& state = recovery.checkpoint.state;
        if (!state.simulation)
            return {std::nullopt, 0, state.error};
        if (recovery.checkpoint.degraded)
            return {std::nullopt, 0, "degraded checkpoint: refuse fresh publication"};
        if (!storage::world_identity::equal(recovery.identity, expected.identity))
            return {std::nullopt, 0, "recovered identity mismatch"};
        const auto& world = state.simulation->state().world;
        WorldBinding binding{uuid_text(expected.identity.uuid), world.seed,
            "pgid-pgci-rules-" + std::to_string(state.source_rules),
            WorldKind::experimental};
        auto journal = Journal::open(std::move(binding), world);
        if (!journal) return {std::nullopt, 0, "checkpoint population rejected"};
        return {std::move(journal), state.generation, {}};
    } catch (const std::exception& error) {
        return {std::nullopt, 0, error.what()};
    }
}
} // namespace genesis::observatory
