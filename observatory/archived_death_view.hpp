#pragma once
// Host-only read view of a stable copied PGIA archive directory.
// Integrated profile must be selected before any Citizen definition.
#include "../storage/host_integrated_archive.hpp"
#include "identified_attachment.hpp"
#include <optional>

namespace genesis::observatory {
enum class DeathLocation { resident, retired };
struct DeathEvidence {
    DeathRecord record;
    DeathLocation location;
};

// Bind lookup to ONE recovered checkpoint generation and its validated
// committed prefix. No new death events or names are synthesized. This view
// never exposes a writable Simulation or publishes a source checkpoint.
// Existing DiskHistoryIndex creates an unlinked scratch file in the copied
// directory; this requires writable scratch space, not live-device access.
class ArchivedDeathView {
    WorldBinding binding_;
    storage::integrated_archive::HostState source_;

    ArchivedDeathView(WorldBinding binding,
                      storage::integrated_archive::HostState source)
        : binding_(std::move(binding)), source_(std::move(source)) {}
public:
    static ArchivedDeathView open(const std::string& copied_directory,
                                  const storage::Bytes& independent_manifest) {
        const auto expected = storage::identity_manifest::decode(independent_manifest);
        if (!expected.valid) throw std::runtime_error(expected.error);
        if (expected.identity.official)
            throw std::runtime_error("official archive attachment unavailable");
        // Reuse authoritative identity, prefix, fingerprint, genealogy and
        // adjacent-generation validation. Never scan uncommitted segments.
        auto source = storage::integrated_archive::load_host(
            copied_directory, expected.identity);
        if (source.degraded || !source.data.simulation || !source.history)
            throw std::runtime_error("archive is not a verified publication source");
        const auto& w = source.data.simulation->state().world;
        WorldBinding binding{uuid_text(expected.identity.uuid), w.seed,
            "pgia-pgci-rules-" + std::to_string(storage::integrated_checkpoint::rules),
            WorldKind::experimental};
        return ArchivedDeathView(std::move(binding), std::move(source));
    }
    const WorldBinding& binding() const noexcept { return binding_; }
    std::uint64_t generation() const noexcept { return source_.data.generation; }
    std::uint64_t tick() const noexcept {
        return source_.data.simulation->state().world.tick;
    }
    std::uint64_t retired_count() const noexcept { return source_.data.prefix; }
    std::size_t resident_count() const noexcept {
        return source_.data.simulation->state().world.archive_count;
    }
    std::uint64_t next_pixel_id() const noexcept {
        return source_.data.simulation->state().world.next_citizen_id;
    }
    // Copy living state; no mutable pointer to the engine escapes.
    std::optional<Citizen> living(std::uint64_t id) const {
        const auto& w = source_.data.simulation->state().world;
        if (const auto* c = live_citizen(w, id)) return *c;
        return std::nullopt;
    }
    // A bounded lookup; copy the disk index's borrowed row before returning.
    // Missing death evidence is not proof that a Pixel never existed.
    std::optional<DeathEvidence> find(std::uint64_t id) const {
        if (const auto* retired = source_.history->find(id))
            return DeathEvidence{*retired, DeathLocation::retired};
        const auto& w = source_.data.simulation->state().world;
        for (std::size_t i = 0; i < w.archive_count; ++i)
            if (w.archive[i].citizen.id == id)
                return DeathEvidence{w.archive[i], DeathLocation::resident};
        return std::nullopt;
    }
};
} // namespace genesis::observatory
