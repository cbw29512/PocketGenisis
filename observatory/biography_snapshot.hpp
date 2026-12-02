#pragma once
// Host projection only. A checkpoint supplies known facts, not a full life story.
#include "archived_death_view.hpp"
#include "export.hpp"
#include <algorithm>
#include <limits>

namespace genesis::observatory {
struct BiographySnapshot {
    Citizen citizen;
    std::uint64_t observed_tick{};
    std::optional<std::uint64_t> death_tick;
    std::optional<DeathCause> cause;
    std::optional<DeathLocation> death_location;
};
inline std::optional<BiographySnapshot> biography(const ArchivedDeathView& view,
                                                  std::uint64_t id) {
    if (auto c = view.living(id))
        return BiographySnapshot{*c, view.tick(), {}, {}, {}};
    if (auto d = view.find(id))
        return BiographySnapshot{d->record.citizen, d->record.death_tick,
            d->record.death_tick, d->record.cause, d->location};
    return std::nullopt;
}

struct ChildrenPage {
    std::vector<std::uint64_t> ids;
    std::uint64_t scanned_through{};
    bool complete{};
};
// Bound scanned identities as well as returned IDs; a sparse family may
// produce an empty nonterminal page. Cursor belongs to this immutable view.
inline ChildrenPage direct_children(const ArchivedDeathView& view,
                                    std::uint64_t parent,
                                    std::uint64_t after_id = 0) {
    constexpr std::uint64_t scan_limit = 128;
    if (!biography(view, parent)) throw std::runtime_error("unknown parent identity");
    const auto last = view.next_pixel_id() - 1;
    if (after_id > last) throw std::runtime_error("invalid genealogy cursor");
    ChildrenPage page;
    page.scanned_through = std::max(parent, after_id);
    const auto steps = std::min(scan_limit, last - page.scanned_through);
    for (std::uint64_t i = 0; i < steps; ++i) {
        const auto candidate = biography(view, ++page.scanned_through);
        if (!candidate) throw std::runtime_error("committed identity unexpectedly missing");
        const auto& c = candidate->citizen;
        if (c.parent1 == parent || c.parent2 == parent) page.ids.push_back(c.id);
    }
    page.complete = page.scanned_through == last;
    return page;
}

// Separate versioned snapshot from history.v1 event journal. Do not invent
// journal ordinals, names, careers, birth-time personality or achievements.
inline std::optional<std::string> biography_json(const ArchivedDeathView& view,
                                                 std::uint64_t id,
                                                 std::uint64_t children_after = 0) {
    const auto b = biography(view, id);
    if (!b) return std::nullopt;
    const auto& c = b->citizen;
    const bool founder = c.id <= 2;
    const auto children = direct_children(view, id, children_after);
    detail::Writer out;
    out.begin_object();
    out.key("schema_id"); out.string("pocketgenesis.biography_snapshot.v1");
    out.key("world_id"); out.string(view.binding().world_id);
    out.key("world_kind"); out.string("experimental");
    out.key("generation"); out.uint_string(view.generation());
    out.key("through_tick"); out.uint_string(view.tick());
    out.key("pixel_id"); out.uint_string(c.id);
    out.key("founder"); out.boolean(founder);
    out.key("display_name"); out.null();
    out.key("parent_ids"); out.begin_array();
    if (!founder) {
        out.element_string(std::to_string(c.parent1));
        out.element_string(std::to_string(c.parent2));
    }
    out.end_array();
    out.key("birth_tick"); if (founder) out.null(); else out.uint_string(c.birth_tick);
    out.key("death_tick"); out.uint_or_null(b->death_tick);
    out.key("death_cause"); if (b->cause) out.string(death_cause_name(*b->cause)); else out.null();
    out.key("survival"); out.string(b->death_tick ? "deceased" : "alive_at_snapshot");
    out.key("age_ticks"); if (founder) out.null(); else out.uint_string(b->observed_tick - c.birth_tick);
    out.key("observed_tick"); out.uint_string(b->observed_tick);
    out.key("evidence_source");
    out.string(!b->death_location ? "checkpoint.living" :
        *b->death_location == DeathLocation::retired ? "committed_archive" : "checkpoint.resident_archive");
    out.key("personality_at_observation");
    if (founder) out.null(); else out.personality(true, c.personality);
    out.key("purpose_at_observation");
    if (founder) out.null(); else out.string(purpose_name(c.purpose));
    out.key("child_ids"); out.begin_array();
    for (auto child : children.ids) out.element_string(std::to_string(child));
    out.end_array();
    out.key("children_scanned_through"); out.uint_string(children.scanned_through);
    out.key("children_page_complete"); out.boolean(children.complete);
    out.key("history_incomplete"); out.boolean(true);
    out.key("all_time"); out.boolean(false);
    out.key("unavailable"); out.begin_array();
    for (const char* gap : {"display_name", "career_history", "skill_history",
        "personality_change_events", "mortal_attribute_scores", "accomplishments",
        "discovery_history"}) out.element_string(gap);
    out.end_array();
    out.end_object();
    return out.text();
}
} // namespace genesis::observatory
