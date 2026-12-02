#pragma once
// Host observatory contract. This header does not tick, mutate, or reset a world.
#include "../core/world.hpp"
#include <array>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace genesis::observatory {

inline constexpr unsigned schema_version = 1;
inline constexpr const char* schema_id = "pocketgenesis.history.v1";
inline constexpr const char* apocalypse_status = "not_emitted_by_engine";
inline constexpr const char* apocalypse_blocker =
    "The authoritative engine does not emit an apocalypse or civilization-collapse event. "
    "A census can report zero living mortals, but that census is not an apocalypse, has no "
    "separate cause, duration, survivor list, or recovery, and must not be counted as one.";
inline constexpr const char* pixel_of_year_blocker =
    "Pixel of the Year has no owner-approved ranking rule. The category is unavailable and is not scored.";

// Stable gap identifiers. The website may display these as unavailable.
// It must not replace any of them with a zero, a story, or an inferred event.
// Status for milestone 6 lives in docs/ENGINE_GAP_CHECKLIST.md. A row flips to
// recorded only through an additive contract after the engine emits that event.
inline constexpr std::array<const char*, 6> technology_unsupported{{
    "technology_level_on_emitted_event",
    "technology_costs_on_emitted_event",
    "technology_effects_on_emitted_event",
    "technology_contributor_lists",
    "knowledge_loss_events",
    "knowledge_rediscovery_events",
}};
inline constexpr std::array<const char*, 5> catastrophe_unsupported{{
    "catastrophe_casualties",
    "catastrophe_duration",
    "catastrophe_survivors",
    "catastrophe_knowledge_loss",
    "catastrophe_recovery",
}};
inline constexpr std::array<const char*, 4> pixel_unsupported{{
    "personality_change_events",
    "career_history",
    "skill_history",
    "mortal_attribute_scores",
}};

inline constexpr std::array<const char*, 24> engine_gaps{{
    "personality_change_events",
    "career_history",
    "skill_history",
    "mortal_attribute_scores",
    "technology_level_on_emitted_event",
    "technology_costs_on_emitted_event",
    "technology_effects_on_emitted_event",
    "technology_contributor_lists",
    "knowledge_loss_events",
    "knowledge_rediscovery_events",
    "apocalypse_or_collapse_events",
    "catastrophe_casualties",
    "catastrophe_duration",
    "catastrophe_survivors",
    "catastrophe_knowledge_loss",
    "catastrophe_recovery",
    "guardian_transition_events",
    "pregnancy_loss_events",
    "disease_events_on_integrated_observation",
    "durable_discovery_records_in_canonical_checkpoint",
    "world_uuid_in_authoritative_state",
    "pixel_of_year_ranking_rule",
    "disk_backed_all_time_aggregation",
    "external_retired_death_import",
}};

enum class WorldKind : std::uint8_t { experimental };
enum class EventCategory : std::uint8_t {
    founder_identity = 1,
    pixel_birth = 2,
    pixel_death = 3,
    technology = 4,
    construction = 5,
    catastrophe = 6,
};

inline constexpr const char* source_founders = "world.founders";
inline constexpr const char* source_descendants = "world.descendants";
inline constexpr const char* source_archive = "world.archive";
inline constexpr const char* source_discovery = "discovery.event";
inline constexpr const char* source_construction = "construction.event";
inline constexpr const char* source_exceptional = "exceptional.event";
inline constexpr const char* scope_continuous = "continuous_from_founding";
inline constexpr const char* scope_resident = "resident_and_observed";
inline constexpr const char* scope_unavailable = "unavailable";

inline const char* category_name(EventCategory category) noexcept {
    switch (category) {
    case EventCategory::founder_identity: return "founder_identity";
    case EventCategory::pixel_birth: return "pixel_birth";
    case EventCategory::pixel_death: return "pixel_death";
    case EventCategory::technology: return "technology";
    case EventCategory::construction: return "construction";
    case EventCategory::catastrophe: return "catastrophe";
    }
    return nullptr;
}

inline bool is_recordable_category(std::string_view name) noexcept {
    return name == "founder_identity" || name == "pixel_birth" || name == "pixel_death" ||
           name == "technology" || name == "construction" || name == "catastrophe";
}

inline const char* death_cause_name(DeathCause cause) noexcept {
    switch (cause) {
    case DeathCause::starvation: return "starvation";
    case DeathCause::dehydration: return "dehydration";
    case DeathCause::old_age: return "old_age";
    case DeathCause::childbirth: return "childbirth";
    case DeathCause::disease: return "disease";
    case DeathCause::parental_childbirth: return "parental_childbirth";
    }
    return nullptr;
}

inline const char* purpose_name(Purpose purpose) noexcept {
    switch (purpose) {
    case Purpose::none: return "none";
    case Purpose::gatherer: return "gatherer";
    case Purpose::builder: return "builder";
    case Purpose::inventor: return "inventor";
    }
    return nullptr;
}

inline bool canonical_uuid(std::string_view text) noexcept {
    auto hex = [](char c) noexcept {
        return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'f');
    };
    constexpr int groups[] = {8, 4, 4, 4, 12};
    std::size_t at = 0;
    for (int group = 0; group < 5; ++group) {
        if (group && (at >= text.size() || text[at++] != '-')) return false;
        for (int i = 0; i < groups[group]; ++i) {
            if (at >= text.size() || !hex(text[at++])) return false;
        }
    }
    return at == text.size();
}

struct WorldBinding {
    std::string world_id;
    std::uint64_t seed{};
    std::string rules_label;
    WorldKind world_kind{WorldKind::experimental};
};

inline bool valid_rules_label(std::string_view label) noexcept {
    if (label.empty() || label.size() > 128) return false;
    for (unsigned char c : label) {
        if (c < 0x20 || c > 0x7e) return false;
    }
    return true;
}

inline bool valid_binding(const WorldBinding& binding) noexcept {
    return binding.world_kind == WorldKind::experimental &&
           canonical_uuid(binding.world_id) && valid_rules_label(binding.rules_label);
}

struct Coverage {
    std::uint64_t attached_tick{};
    std::uint64_t through_tick{};
    std::uint64_t ticks_per_year{ticks_per_year};
    bool continuous_from_founding{};
    const char* history_scope{scope_unavailable};
};

struct Gap {
    std::string code;
    std::string detail;
    std::uint64_t tick{};
    std::uint64_t first_id{};
    std::uint64_t last_id{};
};

struct Census {
    bool available{false};
    std::uint64_t tick{};
    std::uint64_t living_mortals{};
    std::uint64_t resident_death_records{};
    std::uint64_t founders_alive{};
    bool zero_living_mortals{false};
};

struct Event {
    std::uint64_t ordinal{};
    EventCategory category{};
    std::string kind;
    std::uint64_t tick{};
    std::uint64_t subject_id{};
    const char* source{};
    std::string capture;
    std::uint64_t parent1{};
    std::uint64_t parent2{};
    std::uint64_t birth_tick{};
    std::optional<std::uint8_t> death_cause;
    bool fatal_at_birth{false};
    bool has_personality{false};
    std::array<std::uint8_t, 6> personality{};
    std::string purpose;
    std::optional<std::uint16_t> x;
    std::optional<std::uint16_t> y;
    std::optional<unsigned> technology_index;
    std::string technology_name;
    std::optional<unsigned> building_kind;
    std::string building_name;
    std::optional<std::uint16_t> tile;
    std::optional<std::uint64_t> delivered;
    std::optional<std::uint64_t> food_lost;
    std::optional<std::uint64_t> wood_lost;
    std::vector<const char*> unsupported;
};

struct PixelRecord {
    std::uint64_t pixel_id{};
    bool founder{false};
    std::uint64_t parent1{};
    std::uint64_t parent2{};
    std::uint64_t birth_tick{};
    std::optional<std::uint64_t> birth_event;
    std::optional<std::uint64_t> death_tick;
    std::optional<std::uint8_t> death_cause;
    std::optional<std::uint64_t> death_event;
    bool fatal_at_birth{false};
    std::string survival;
    std::string display_name;
    std::string name_status{"unavailable"};
    bool history_incomplete{false};
    std::uint64_t snapshot_tick{};
    bool has_personality{false};
    std::array<std::uint8_t, 6> personality_first{};
    std::array<std::uint8_t, 6> personality_last{};
    std::uint64_t personality_first_tick{};
    std::uint64_t personality_last_tick{};
    std::string purpose_at_last_observation;
    std::optional<std::uint16_t> x;
    std::optional<std::uint16_t> y;
};

struct HallEntry {
    std::string category;
    std::uint64_t pixel_id{};
    std::string display_name;
    std::uint64_t event_tick{};
    std::optional<std::uint64_t> age_ticks;
    std::string achievement;
    std::optional<std::uint64_t> evidence_ordinal;
    std::string evidence_source;
};

struct UnavailableCategory {
    std::string category;
    std::string reason;
};

struct HallResult {
    bool ok{false};
    std::string error;
    bool all_time{false};
    std::string history_scope{scope_unavailable};
    std::vector<HallEntry> entries;
    std::vector<UnavailableCategory> unavailable;
};

inline void capture_personality(Event& event, const Citizen& citizen) {
    event.has_personality = true;
    event.personality = citizen.personality;
    event.purpose = purpose_name(citizen.purpose);
    event.x = citizen.x;
    event.y = citizen.y;
}

inline void remember_pixel_observation(PixelRecord& pixel, const Citizen& citizen, std::uint64_t tick) {
    if (!pixel.has_personality) {
        pixel.has_personality = true;
        pixel.personality_first = citizen.personality;
        pixel.personality_first_tick = tick;
    }
    pixel.personality_last = citizen.personality;
    pixel.personality_last_tick = tick;
    pixel.purpose_at_last_observation = purpose_name(citizen.purpose);
    pixel.x = citizen.x;
    pixel.y = citizen.y;
    pixel.snapshot_tick = tick;
}

} // namespace genesis::observatory
