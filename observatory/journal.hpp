#pragma once
// Append-only host archive of events the engine has already emitted.
// No function in this header ticks a world or writes citizen state.
#include "history.hpp"
#include "../core/construction.hpp"
#include "../core/exceptional_fall.hpp"
#include "../core/population.hpp"
#include "../tools/lab_pixel_identity.hpp"
#include <algorithm>
#include <map>
#include <set>
#include <utility>

namespace genesis::observatory {

inline const char* technology_kind_name(discovery::EventKind kind) noexcept {
    switch (kind) {
    case discovery::EventKind::none: return "none";
    case discovery::EventKind::started: return "started";
    case discovery::EventKind::failed: return "failed";
    case discovery::EventKind::discovered: return "discovered";
    case discovery::EventKind::learned: return "learned";
    case discovery::EventKind::taught: return "taught";
    case discovery::EventKind::abandoned: return "abandoned";
    }
    return nullptr;
}
inline const char* construction_kind_name(construction::EventKind kind) noexcept {
    switch (kind) {
    case construction::EventKind::none: return "none";
    case construction::EventKind::started: return "started";
    case construction::EventKind::completed: return "completed";
    case construction::EventKind::abandoned: return "abandoned";
    case construction::EventKind::resumed: return "resumed";
    }
    return nullptr;
}
inline const char* fall_kind_name(exceptional::Kind kind) noexcept {
    switch (kind) {
    case exceptional::Kind::none: return "none";
    case exceptional::Kind::fragment: return "fragment";
    case exceptional::Kind::damaging_fall: return "damaging_fall";
    }
    return nullptr;
}
static_assert(static_cast<unsigned>(discovery::EventKind::abandoned) == 6, "discovery kinds");
static_assert(static_cast<unsigned>(construction::EventKind::resumed) == 4, "construction kinds");
static_assert(static_cast<unsigned>(exceptional::Kind::damaging_fall) == 2, "fall kinds");

class Journal {
public:
    static std::optional<Journal> open(WorldBinding binding, const World& world);

    bool observe_population(const World& world);
    bool record_technology(const World& world, const discovery::Event& event);
    bool record_construction(const World& world, const construction::Event& event);
    bool record_catastrophe(const World& world, const exceptional::Event& event);

    const WorldBinding& binding() const noexcept { return binding_; }
    const Coverage& coverage() const noexcept { return coverage_; }
    const std::vector<Event>& events() const noexcept { return events_; }
    const std::map<std::uint64_t, PixelRecord>& pixels() const noexcept { return pixels_; }
    const std::vector<Gap>& gaps() const noexcept { return gaps_; }
    const Census& census() const noexcept { return census_; }
    std::uint64_t cursor_tick() const noexcept { return cursor_tick_; }
    bool consistent_with(const World& world) const;

private:
    struct Snapshot {
        std::size_t events{};
        std::size_t gaps{};
        std::map<std::uint64_t, PixelRecord> pixels;
        std::set<std::string> keys;
        std::set<unsigned> discovered;
        std::uint64_t cursor_tick{};
        std::uint64_t cursor_next{};
        std::size_t cursor_archive{};
        Coverage coverage;
    };
    Snapshot capture() const;
    void restore(Snapshot snapshot);
    bool same_world(const World& world) const noexcept;
    std::optional<std::uint64_t> append(Event event);
    void note_gap(std::string code, std::string detail, std::uint64_t tick,
                  std::uint64_t first, std::uint64_t last);
    bool upsert(const Citizen& citizen, std::uint64_t tick, bool founder, bool incomplete);
    bool record_birth(const Citizen& citizen, std::uint64_t tick);
    bool record_death(const DeathRecord& death, const char* capture);
    bool refresh_living(const World& world);
    void refresh_names();
    void update_census(const World& world);

    WorldBinding binding_{};
    Coverage coverage_{};
    std::uint64_t cursor_tick_{};
    std::uint64_t cursor_next_{3};
    std::size_t cursor_archive_{};
    Census census_{};
    std::vector<Event> events_;
    std::map<std::uint64_t, PixelRecord> pixels_;
    std::vector<Gap> gaps_;
    std::set<std::string> keys_;
    std::set<unsigned> discovered_;
};

inline Journal::Snapshot Journal::capture() const {
    return {events_.size(), gaps_.size(), pixels_, keys_, discovered_,
            cursor_tick_, cursor_next_, cursor_archive_, coverage_};
}
inline void Journal::restore(Snapshot snapshot) {
    events_.resize(snapshot.events);
    gaps_.resize(snapshot.gaps);
    pixels_ = std::move(snapshot.pixels);
    keys_ = std::move(snapshot.keys);
    discovered_ = std::move(snapshot.discovered);
    cursor_tick_ = snapshot.cursor_tick;
    cursor_next_ = snapshot.cursor_next;
    cursor_archive_ = snapshot.cursor_archive;
    coverage_ = snapshot.coverage;
}
inline bool Journal::same_world(const World& world) const noexcept {
    return world.seed == binding_.seed && world.founders[0].id == 1 && world.founders[1].id == 2;
}
inline std::optional<std::uint64_t> Journal::append(Event event) {
    if (events_.size() == std::numeric_limits<std::uint64_t>::max()) return std::nullopt;
    event.ordinal = events_.size() + 1;
    events_.push_back(std::move(event));
    return events_.back().ordinal;
}
inline void Journal::note_gap(std::string code, std::string detail, std::uint64_t tick,
                              std::uint64_t first, std::uint64_t last) {
    gaps_.push_back({std::move(code), std::move(detail), tick, first, last});
}
inline bool Journal::upsert(const Citizen& citizen, std::uint64_t tick, bool founder, bool incomplete) {
    auto& pixel = pixels_[citizen.id];
    if (!pixel.pixel_id) {
        pixel.pixel_id = citizen.id;
        pixel.founder = founder;
        pixel.parent1 = citizen.parent1;
        pixel.parent2 = citizen.parent2;
        pixel.birth_tick = citizen.birth_tick;
        pixel.survival = "alive_at_last_observation";
        pixel.history_incomplete = incomplete;
    } else if (pixel.founder != founder || pixel.parent1 != citizen.parent1 ||
               pixel.parent2 != citizen.parent2 || pixel.birth_tick != citizen.birth_tick) {
        return false;
    }
    remember_pixel_observation(pixel, citizen, tick);
    return true;
}
inline bool Journal::record_birth(const Citizen& citizen, std::uint64_t tick) {
    if (citizen.id < 3 || citizen.birth_tick != tick) return false;
    const auto key = "birth:" + std::to_string(citizen.id);
    if (keys_.count(key)) return false;
    Event event;
    event.category = EventCategory::pixel_birth;
    event.kind = "live_birth";
    event.tick = tick;
    event.subject_id = citizen.id;
    event.source = source_descendants;
    event.capture = "live";
    event.parent1 = citizen.parent1;
    event.parent2 = citizen.parent2;
    event.birth_tick = citizen.birth_tick;
    event.unsupported.assign(pixel_unsupported.begin(), pixel_unsupported.end());
    capture_personality(event, citizen);
    const auto ordinal = append(event);
    if (!ordinal) return false;
    keys_.insert(key);
    if (!upsert(citizen, tick, false, false)) return false;
    auto& pixel = pixels_.at(citizen.id);
    pixel.birth_event = *ordinal;
    pixel.survival = "alive_at_last_observation";
    pixel.history_incomplete = false;
    return true;
}
inline bool Journal::record_death(const DeathRecord& death, const char* capture) {
    const auto& citizen = death.citizen;
    if (citizen.id < 3 || !death_cause_name(death.cause)) return false;
    const auto key = "death:" + std::to_string(citizen.id);
    if (keys_.count(key)) return false;
    if (const auto it = pixels_.find(citizen.id); it != pixels_.end()) {
        const auto& pixel = it->second;
        if (pixel.founder || pixel.death_tick || pixel.parent1 != citizen.parent1 ||
            pixel.parent2 != citizen.parent2 || pixel.birth_tick != citizen.birth_tick) return false;
    }
    const bool fatal = death.cause == DeathCause::childbirth && death.death_tick == citizen.birth_tick;
    Event event;
    event.category = EventCategory::pixel_death;
    event.kind = death_cause_name(death.cause);
    event.tick = death.death_tick;
    event.subject_id = citizen.id;
    event.source = source_archive;
    event.capture = capture;
    event.parent1 = citizen.parent1;
    event.parent2 = citizen.parent2;
    event.birth_tick = citizen.birth_tick;
    event.death_cause = static_cast<std::uint8_t>(death.cause);
    event.fatal_at_birth = fatal;
    event.unsupported.assign(pixel_unsupported.begin(), pixel_unsupported.end());
    capture_personality(event, citizen);
    const auto ordinal = append(event);
    if (!ordinal) return false;
    keys_.insert(key);
    const bool attached = std::string(capture) == "attachment_resident_tail";
    if (!upsert(citizen, death.death_tick, false, attached)) return false;
    auto& pixel = pixels_.at(citizen.id);
    pixel.death_tick = death.death_tick;
    pixel.death_cause = static_cast<std::uint8_t>(death.cause);
    pixel.death_event = *ordinal;
    pixel.fatal_at_birth = fatal;
    pixel.survival = "deceased";
    if (attached || (!pixel.birth_event && !fatal)) pixel.history_incomplete = true;
    return true;
}
inline bool Journal::refresh_living(const World& world) {
    for (const auto& founder : world.founders) {
        if (!upsert(founder, world.tick, true, false)) return false;
    }
    for (std::size_t i = 0; i < world.descendant_count; ++i) {
        if (!upsert(world.descendants[i], world.tick, false, false)) return false;
    }
    return true;
}
inline void Journal::refresh_names() {
    const auto clear = [this] {
        for (auto& entry : pixels_) {
            entry.second.display_name.clear();
            entry.second.name_status = "unavailable";
        }
    };
    if (!coverage_.continuous_from_founding) { clear(); return; }
    for (const auto& entry : pixels_) {
        if (entry.second.history_incomplete) { clear(); return; }
    }
    std::uint64_t expect = 1;
    for (const auto& entry : pixels_) {
        if (entry.first != expect) { clear(); return; }
        ++expect;
    }
    try {
        lab::identity::Registry names(binding_.seed);
        for (const auto& entry : pixels_) {
            Citizen citizen{};
            citizen.id = entry.first;
            citizen.parent1 = entry.second.parent1;
            citizen.parent2 = entry.second.parent2;
            names.add(citizen);
        }
        for (auto& entry : pixels_) {
            entry.second.display_name = names.display(entry.first);
            entry.second.name_status = "name_v1";
        }
    } catch (const std::runtime_error&) {
        clear();
    }
}
inline void Journal::update_census(const World& world) {
    census_.available = true;
    census_.tick = world.tick;
    census_.living_mortals = 0;
    for (std::size_t i = 0; i < world.descendant_count; ++i)
        census_.living_mortals += world.descendants[i].health != 0;
    census_.resident_death_records = world.archive_count;
    census_.founders_alive = 0;
    for (const auto& founder : world.founders) census_.founders_alive += founder.health != 0;
    census_.zero_living_mortals = census_.living_mortals == 0;
}
inline std::optional<Journal> Journal::open(WorldBinding binding, const World& world) {
    if (!valid_binding(binding) || world.seed != binding.seed || !valid_population(world))
        return std::nullopt;
    Journal journal;
    journal.binding_ = std::move(binding);
    journal.coverage_.attached_tick = world.tick;
    journal.coverage_.through_tick = world.tick;
    journal.coverage_.ticks_per_year = ticks_per_year;
    const bool founding = world.tick == 0 && world.next_citizen_id == 3 &&
                          world.archive_count == 0 && world.descendant_count == 0;
    journal.coverage_.continuous_from_founding = founding;
    journal.coverage_.history_scope = founding ? scope_continuous : scope_resident;
    for (const auto& founder : world.founders) {
        Event event;
        event.category = EventCategory::founder_identity;
        event.kind = "founder";
        event.tick = world.tick;
        event.subject_id = founder.id;
        event.source = source_founders;
        event.capture = "live";
        event.parent1 = founder.parent1;
        event.parent2 = founder.parent2;
        event.birth_tick = founder.birth_tick;
        event.unsupported.assign(pixel_unsupported.begin(), pixel_unsupported.end());
        capture_personality(event, founder);
        if (!journal.append(std::move(event)) || !journal.upsert(founder, world.tick, true, !founding))
            return std::nullopt;
    }
    if (!founding) {
        journal.note_gap("attached_after_founding",
                         "Events before attachment were not observed and are not reconstructed.",
                         world.tick, 0, 0);
        for (std::size_t i = 0; i < world.archive_count; ++i) {
            if (!journal.record_death(world.archive[i], "attachment_resident_tail")) return std::nullopt;
        }
        for (std::size_t i = 0; i < world.descendant_count; ++i) {
            const auto& citizen = world.descendants[i];
            if (!journal.upsert(citizen, world.tick, false, true)) return std::nullopt;
            journal.note_gap("birth_not_observed",
                             "Citizen was already living at attachment. citizen.birth_tick is state, not a birth event.",
                             world.tick, citizen.id, citizen.id);
        }
    }
    journal.cursor_tick_ = world.tick;
    journal.cursor_next_ = world.next_citizen_id;
    journal.cursor_archive_ = world.archive_count;
    journal.update_census(world);
    journal.refresh_names();
    return journal;
}
inline bool Journal::observe_population(const World& world) {
    if (!same_world(world) || !valid_population(world)) return false;
    if (world.tick < cursor_tick_ || world.archive_count < cursor_archive_ ||
        world.next_citizen_id < cursor_next_) return false;
    if (world.tick == cursor_tick_ && world.archive_count == cursor_archive_ &&
        world.next_citizen_id == cursor_next_) {
        auto saved = capture();
        if (!refresh_living(world)) { restore(std::move(saved)); return false; }
        update_census(world);
        return true;
    }
    auto saved = capture();
    if (world.tick > cursor_tick_ + 1) {
        note_gap("observation_interval",
                 "Ticks " + std::to_string(cursor_tick_) + " through " + std::to_string(world.tick) +
                     " were not all observed. Only identities and death records still present are archived.",
                 world.tick, 0, 0);
    }
    std::vector<const Citizen*> births;
    std::vector<std::uint64_t> late;
    for (auto id = cursor_next_; id < world.next_citizen_id; ++id) {
        if (const auto* live = live_citizen(world, id)) {
            if (live->birth_tick == world.tick) births.push_back(live);
            else late.push_back(id);
        } else {
            bool found = false;
            for (std::size_t i = cursor_archive_; i < world.archive_count; ++i) {
                if (world.archive[i].citizen.id == id) { found = true; break; }
            }
            if (!found) { restore(std::move(saved)); return false; }
        }
    }
    for (const auto* citizen : births) {
        if (!record_birth(*citizen, world.tick)) { restore(std::move(saved)); return false; }
    }
    for (const auto id : late) {
        const auto* citizen = live_citizen(world, id);
        if (!citizen || !upsert(*citizen, world.tick, false, true)) {
            restore(std::move(saved));
            return false;
        }
        note_gap("birth_not_observed",
                 "Identity was first seen after citizen.birth_tick. No birth event is recorded.",
                 world.tick, id, id);
    }
    for (std::size_t i = cursor_archive_; i < world.archive_count; ++i) {
        if (!record_death(world.archive[i], "live")) { restore(std::move(saved)); return false; }
    }
    if (!refresh_living(world)) { restore(std::move(saved)); return false; }
    cursor_tick_ = world.tick;
    cursor_next_ = world.next_citizen_id;
    cursor_archive_ = world.archive_count;
    coverage_.through_tick = world.tick;
    update_census(world);
    refresh_names();
    return true;
}
inline bool Journal::record_technology(const World& world, const discovery::Event& event) {
    if (!same_world(world) || world.tick != cursor_tick_) return false;
    if (event.kind == discovery::EventKind::none) return true;
    const auto* kind = technology_kind_name(event.kind);
    if (!kind || event.tech >= discovery::tech_count || !event.founder) return false;
    const auto key = std::string("tech:") + kind + ":" + std::to_string(event.tech) + ":" +
                     std::to_string(world.tick) + ":" + std::to_string(event.founder);
    if (keys_.count(key)) return true;
    if (event.kind == discovery::EventKind::discovered && discovered_.count(event.tech)) return false;
    Event row;
    row.category = EventCategory::technology;
    row.kind = kind;
    row.tick = world.tick;
    row.subject_id = event.founder;
    row.source = source_discovery;
    row.capture = "live";
    row.technology_index = event.tech;
    row.technology_name = discovery::rules[event.tech].name;
    row.unsupported.assign(technology_unsupported.begin(), technology_unsupported.end());
    if (!append(std::move(row))) return false;
    keys_.insert(key);
    if (event.kind == discovery::EventKind::discovered) discovered_.insert(event.tech);
    return true;
}
inline bool Journal::record_construction(const World& world, const construction::Event& event) {
    if (!same_world(world) || world.tick != cursor_tick_) return false;
    if (event.kind == construction::EventKind::none) return true;
    const auto* kind = construction_kind_name(event.kind);
    if (!kind || event.type >= construction::kind_count || event.tile >= width * height || !event.builder)
        return false;
    const auto key = std::string("build:") + kind + ":" + std::to_string(event.type) + ":" +
                     std::to_string(event.tile) + ":" + std::to_string(world.tick) + ":" +
                     std::to_string(event.builder);
    if (keys_.count(key)) return true;
    Event row;
    row.category = EventCategory::construction;
    row.kind = kind;
    row.tick = world.tick;
    row.subject_id = event.builder;
    row.source = source_construction;
    row.capture = "live";
    row.building_kind = event.type;
    row.building_name = construction::blueprints[event.type].name;
    row.tile = event.tile;
    row.x = static_cast<std::uint16_t>(event.tile % width);
    row.y = static_cast<std::uint16_t>(event.tile / width);
    if (!append(std::move(row))) return false;
    keys_.insert(key);
    return true;
}
inline bool Journal::record_catastrophe(const World& world, const exceptional::Event& event) {
    if (!same_world(world) || world.tick != cursor_tick_) return false;
    if (event.kind == exceptional::Kind::none) return true;
    const auto* kind = fall_kind_name(event.kind);
    if (!kind || event.tick != world.tick || event.tile >= width * height) return false;
    const auto key = std::string("fall:") + kind + ":" + std::to_string(event.tile) + ":" +
                     std::to_string(event.tick) + ":" + std::to_string(event.delivered) + ":" +
                     std::to_string(event.food_lost) + ":" + std::to_string(event.wood_lost);
    if (keys_.count(key)) return true;
    Event row;
    row.category = EventCategory::catastrophe;
    row.kind = kind;
    row.tick = event.tick;
    row.subject_id = 0;
    row.source = source_exceptional;
    row.capture = "live";
    row.tile = event.tile;
    row.x = static_cast<std::uint16_t>(event.tile % width);
    row.y = static_cast<std::uint16_t>(event.tile / width);
    row.delivered = event.delivered;
    row.food_lost = event.food_lost;
    row.wood_lost = event.wood_lost;
    row.unsupported.assign(catastrophe_unsupported.begin(), catastrophe_unsupported.end());
    if (!append(std::move(row))) return false;
    keys_.insert(key);
    return true;
}
inline bool Journal::consistent_with(const World& world) const {
    if (!same_world(world) || world.tick != cursor_tick_ || world.archive_count != cursor_archive_ ||
        world.next_citizen_id != cursor_next_) return false;
    for (const auto& founder : world.founders) {
        const auto it = pixels_.find(founder.id);
        if (it == pixels_.end() || !it->second.founder || it->second.death_tick) return false;
    }
    for (std::size_t i = 0; i < world.descendant_count; ++i) {
        const auto& citizen = world.descendants[i];
        const auto it = pixels_.find(citizen.id);
        if (it == pixels_.end() || it->second.death_tick || it->second.birth_tick != citizen.birth_tick)
            return false;
    }
    for (std::size_t i = 0; i < world.archive_count; ++i) {
        const auto& death = world.archive[i];
        const auto it = pixels_.find(death.citizen.id);
        if (it == pixels_.end() || !it->second.death_tick || *it->second.death_tick != death.death_tick)
            return false;
        if (!it->second.death_cause || *it->second.death_cause != static_cast<std::uint8_t>(death.cause))
            return false;
    }
    return true;
}

} // namespace genesis::observatory
