#pragma once
// Read-only Hall of Fame. Rows cite journal events or the living citizen
// record. This function does not append events or change a world.
#include "journal.hpp"
#include <map>
#include <utility>

namespace genesis::observatory {

inline HallResult hall(const Journal& journal, const World* world, const discovery::State* research) {
    HallResult result;
    result.all_time = false;
    result.history_scope = journal.coverage().history_scope ? journal.coverage().history_scope
                                                            : scope_unavailable;
    result.unavailable.push_back({"pixel_of_year", pixel_of_year_blocker});
    if (world && !journal.consistent_with(*world)) {
        result.error = "Journal does not match the supplied world.";
        return result;
    }

    std::map<unsigned, const Event*> discoveries;
    for (const auto& event : journal.events()) {
        if (event.category != EventCategory::technology || event.kind != "discovered") continue;
        if (!event.technology_index || *event.technology_index >= discovery::tech_count || !event.subject_id ||
            event.technology_name.empty()) {
            result.error = "Discovery event is missing technology or actor.";
            return result;
        }
        const auto index = *event.technology_index;
        if (!discoveries.emplace(index, &event).second) {
            result.error = "The journal has two first discoveries for one technology.";
            return result;
        }
    }
    if (research) {
        for (unsigned index = 0; index < discovery::tech_count; ++index) {
            const auto& record = research->first[index];
            const auto found = discoveries.find(index);
            const bool emitted = found != discoveries.end();
            const bool retained = record.founder != 0;
            if (emitted != retained ||
                (retained && (record.founder != found->second->subject_id || record.tick != found->second->tick))) {
                result.error = "discovery::State::first does not match the journal.";
                return result;
            }
        }
    }

    const Event* longest = nullptr;
    std::uint64_t longest_age = 0;
    for (const auto& event : journal.events()) {
        if (event.category != EventCategory::pixel_death) continue;
        if (event.subject_id <= 2 || event.tick < event.birth_tick) {
            result.error = "Death event cannot be ranked.";
            return result;
        }
        const auto age = event.tick - event.birth_tick;
        if (!longest || age > longest_age || (age == longest_age && event.subject_id < longest->subject_id)) {
            longest = &event;
            longest_age = age;
        }
    }

    const Citizen* oldest = nullptr;
    std::uint64_t oldest_age = 0;
    if (!world) {
        result.unavailable.push_back(
            {"oldest_living_mortal", "No authoritative population snapshot was supplied."});
    } else {
        for (std::size_t i = 0; i < world->descendant_count; ++i) {
            const auto& citizen = world->descendants[i];
            if (citizen.id <= 2 || !citizen.health) continue;
            if (world->tick < citizen.birth_tick) {
                result.error = "Living citizen birth tick is after the observation tick.";
                return result;
            }
            const auto age = world->tick - citizen.birth_tick;
            if (!oldest || age > oldest_age || (age == oldest_age && citizen.id < oldest->id)) {
                oldest = &citizen;
                oldest_age = age;
            }
        }
    }

    const auto name_of = [&](std::uint64_t id) {
        const auto it = journal.pixels().find(id);
        return it == journal.pixels().end() ? std::string() : it->second.display_name;
    };
    for (const auto& entry : discoveries) {
        const auto* event = entry.second;
        HallEntry row;
        row.category = "first_discovery";
        row.pixel_id = event->subject_id;
        row.display_name = name_of(event->subject_id);
        row.event_tick = event->tick;
        row.achievement = event->technology_name;
        row.evidence_ordinal = event->ordinal;
        row.evidence_source = source_discovery;
        result.entries.push_back(std::move(row));
    }
    if (oldest) {
        HallEntry row;
        row.category = "oldest_living_mortal";
        row.pixel_id = oldest->id;
        row.display_name = name_of(oldest->id);
        row.event_tick = world->tick;
        row.age_ticks = oldest_age;
        row.achievement = "Oldest living mortal";
        row.evidence_source = source_descendants;
        result.entries.push_back(std::move(row));
    }
    if (longest) {
        HallEntry row;
        row.category = "longest_completed_lifespan";
        row.pixel_id = longest->subject_id;
        row.display_name = name_of(longest->subject_id);
        row.event_tick = longest->tick;
        row.age_ticks = longest_age;
        row.achievement = "Longest completed mortal lifespan";
        row.evidence_ordinal = longest->ordinal;
        row.evidence_source = source_archive;
        result.entries.push_back(std::move(row));
    }
    result.ok = true;
    return result;
}

} // namespace genesis::observatory
