#pragma once
// Canonical JSON for the read-only observatory. Encoding does not tick or mutate a world.
#include "hall.hpp"
#include <cstdio>
#include <string_view>

namespace genesis::observatory {

inline std::string json_string(std::string_view text) {
    std::string out = "\"";
    for (unsigned char c : text) {
        switch (c) {
        case '"': out += "\\\""; break;
        case '\\': out += "\\\\"; break;
        case '\n': out += "\\n"; break;
        case '\r': out += "\\r"; break;
        case '\t': out += "\\t"; break;
        default:
            if (c < 0x20) {
                char buffer[8];
                std::snprintf(buffer, sizeof buffer, "\\u%04x", c);
                out += buffer;
            } else {
                out += static_cast<char>(c);
            }
        }
    }
    out += '"';
    return out;
}

namespace detail {
class Writer {
public:
    void begin_object() { out_ += '{'; fresh_.push_back(true); }
    void end_object() { out_ += '}'; fresh_.pop_back(); }
    void begin_array() { out_ += '['; fresh_.push_back(true); }
    void end_array() { out_ += ']'; fresh_.pop_back(); }
    void key(const char* name) {
        separate();
        out_ += json_string(name);
        out_ += ':';
    }
    void string(std::string_view value) { out_ += json_string(value); }
    void uint_string(std::uint64_t value) {
        out_ += '"';
        out_ += std::to_string(value);
        out_ += '"';
    }
    void boolean(bool value) { out_ += value ? "true" : "false"; }
    void null() { out_ += "null"; }
    void number(unsigned value) { out_ += std::to_string(value); }
    void string_or_null(const std::string& value) {
        if (value.empty()) null();
        else string(value);
    }
    void uint_or_null(const std::optional<std::uint64_t>& value) {
        if (value) uint_string(*value);
        else null();
    }
    void uint16_or_null(const std::optional<std::uint16_t>& value) {
        if (value) uint_string(*value);
        else null();
    }
    void index_or_null(const std::optional<unsigned>& value) {
        if (value) uint_string(*value);
        else null();
    }
    void item() { separate(); }
    void element_number(unsigned value) { separate(); number(value); }
    void element_string(std::string_view value) { separate(); string(value); }
    template<class Range>
    void string_array(const Range& values) {
        begin_array();
        for (const char* value : values) element_string(value);
        end_array();
    }
    void personality(bool present, const std::array<std::uint8_t, 6>& traits) {
        if (!present) {
            null();
            return;
        }
        begin_array();
        for (auto trait : traits) element_number(trait);
        end_array();
    }
    const std::string& text() const { return out_; }
private:
    void separate() {
        if (!fresh_.back()) out_ += ',';
        fresh_.back() = false;
    }
    std::string out_;
    std::vector<bool> fresh_;
};

inline bool identity_event(EventCategory category) noexcept {
    return category == EventCategory::founder_identity || category == EventCategory::pixel_birth ||
           category == EventCategory::pixel_death;
}

inline void write_event(Writer& json, const Event& event) {
    json.begin_object();
    json.key("ordinal"); json.uint_string(event.ordinal);
    json.key("category"); json.string(category_name(event.category));
    json.key("kind"); json.string(event.kind);
    json.key("tick"); json.uint_string(event.tick);
    json.key("subject_id"); json.uint_string(event.subject_id);
    json.key("source"); json.string(event.source);
    json.key("capture"); json.string(event.capture);
    json.key("parent_ids");
    json.begin_array();
    if (identity_event(event.category)) {
        json.element_string(std::to_string(event.parent1));
        json.element_string(std::to_string(event.parent2));
    }
    json.end_array();
    json.key("birth_tick");
    if (identity_event(event.category)) json.uint_string(event.birth_tick);
    else json.null();
    json.key("death_cause");
    if (event.category == EventCategory::pixel_death && event.death_cause)
        json.string(death_cause_name(static_cast<DeathCause>(*event.death_cause)));
    else json.null();
    json.key("fatal_at_birth"); json.boolean(event.fatal_at_birth);
    json.key("personality_at_capture"); json.personality(event.has_personality, event.personality);
    json.key("purpose_at_capture");
    if (event.has_personality) json.string(event.purpose);
    else json.null();
    json.key("x"); json.uint16_or_null(event.x);
    json.key("y"); json.uint16_or_null(event.y);
    json.key("technology_index"); json.index_or_null(event.technology_index);
    json.key("technology_name"); json.string_or_null(event.technology_name);
    json.key("building_kind"); json.index_or_null(event.building_kind);
    json.key("building_name"); json.string_or_null(event.building_name);
    json.key("tile"); json.uint16_or_null(event.tile);
    json.key("meteoritic_iron_delivered"); json.uint_or_null(event.delivered);
    json.key("food_lost"); json.uint_or_null(event.food_lost);
    json.key("wood_lost"); json.uint_or_null(event.wood_lost);
    json.key("unsupported"); json.string_array(event.unsupported);
    json.end_object();
}

inline void write_pixel(Writer& json, const PixelRecord& pixel) {
    json.begin_object();
    json.key("pixel_id"); json.uint_string(pixel.pixel_id);
    json.key("founder"); json.boolean(pixel.founder);
    json.key("parent_ids");
    json.begin_array();
    json.element_string(std::to_string(pixel.parent1));
    json.element_string(std::to_string(pixel.parent2));
    json.end_array();
    json.key("birth_tick"); json.uint_string(pixel.birth_tick);
    json.key("birth_event"); json.uint_or_null(pixel.birth_event);
    json.key("death_tick"); json.uint_or_null(pixel.death_tick);
    json.key("death_cause");
    if (pixel.death_cause) json.string(death_cause_name(static_cast<DeathCause>(*pixel.death_cause)));
    else json.null();
    json.key("death_event"); json.uint_or_null(pixel.death_event);
    json.key("fatal_at_birth"); json.boolean(pixel.fatal_at_birth);
    json.key("survival"); json.string(pixel.survival);
    json.key("display_name");
    if (pixel.name_status == "name_v1") json.string(pixel.display_name);
    else json.null();
    json.key("name_status"); json.string(pixel.name_status);
    json.key("history_incomplete"); json.boolean(pixel.history_incomplete);
    json.key("snapshot_tick"); json.uint_string(pixel.snapshot_tick);
    json.key("purpose_at_last_observation"); json.string_or_null(pixel.purpose_at_last_observation);
    json.key("personality_at_first_capture"); json.personality(pixel.has_personality, pixel.personality_first);
    json.key("personality_first_tick");
    if (pixel.has_personality) json.uint_string(pixel.personality_first_tick);
    else json.null();
    json.key("personality_at_last_observation"); json.personality(pixel.has_personality, pixel.personality_last);
    json.key("personality_last_tick");
    if (pixel.has_personality) json.uint_string(pixel.personality_last_tick);
    else json.null();
    json.key("location_at_last_observation");
    if (pixel.x && pixel.y) {
        json.begin_object();
        json.key("x"); json.uint_string(*pixel.x);
        json.key("y"); json.uint_string(*pixel.y);
        json.end_object();
    } else json.null();
    json.key("unsupported"); json.string_array(pixel_unsupported);
    json.end_object();
}
} // namespace detail

inline std::optional<std::string> to_json(const Journal& journal, const HallResult& hall) {
    const std::string scope = journal.coverage().history_scope ? journal.coverage().history_scope : "";
    if (hall.all_time || journal.coverage().ticks_per_year != ticks_per_year) return std::nullopt;
    if (scope != scope_continuous && scope != scope_resident && scope != scope_unavailable) return std::nullopt;
    if (hall.history_scope != scope_continuous && hall.history_scope != scope_resident &&
        hall.history_scope != scope_unavailable) return std::nullopt;
    if (hall.unavailable.empty()) return std::nullopt;
    for (const auto& event : journal.events()) {
        if (!category_name(event.category) || event.kind.empty() || !event.source || event.capture.empty())
            return std::nullopt;
        if (event.category == EventCategory::pixel_death) {
            if (!event.death_cause || !death_cause_name(static_cast<DeathCause>(*event.death_cause)))
                return std::nullopt;
        }
    }
    for (const auto& pixel : journal.pixels()) {
        if (pixel.second.death_cause && !death_cause_name(static_cast<DeathCause>(*pixel.second.death_cause)))
            return std::nullopt;
        if (pixel.second.survival != "alive_at_last_observation" && pixel.second.survival != "deceased")
            return std::nullopt;
    }
    detail::Writer json;
    json.begin_object();
    json.key("schema_version"); json.number(schema_version);
    json.key("schema_id"); json.string(schema_id);
    json.key("binding");
    json.begin_object();
    json.key("world_id"); json.string(journal.binding().world_id);
    json.key("seed"); json.uint_string(journal.binding().seed);
    json.key("rules_label"); json.string(journal.binding().rules_label);
    json.key("world_kind"); json.string("experimental");
    json.end_object();
    json.key("coverage");
    json.begin_object();
    json.key("attached_tick"); json.uint_string(journal.coverage().attached_tick);
    json.key("through_tick"); json.uint_string(journal.coverage().through_tick);
    json.key("ticks_per_year"); json.uint_string(journal.coverage().ticks_per_year);
    json.key("continuous_from_founding"); json.boolean(journal.coverage().continuous_from_founding);
    json.key("history_scope"); json.string(scope);
    json.key("all_time"); json.boolean(false);
    json.key("gaps");
    json.begin_array();
    for (const auto& gap : journal.gaps()) {
        json.item();
        json.begin_object();
        json.key("code"); json.string(gap.code);
        json.key("detail"); json.string(gap.detail);
        json.key("tick"); json.uint_string(gap.tick);
        json.key("first_id"); json.uint_string(gap.first_id);
        json.key("last_id"); json.uint_string(gap.last_id);
        json.end_object();
    }
    json.end_array();
    json.end_object();
    json.key("apocalypse");
    json.begin_object();
    json.key("status"); json.string(apocalypse_status);
    json.key("blocker"); json.string(apocalypse_blocker);
    json.end_object();
    json.key("engine_gaps"); json.string_array(engine_gaps);
    json.key("census");
    json.begin_object();
    json.key("available"); json.boolean(journal.census().available);
    json.key("classification"); json.string("census");
    if (!journal.census().available) {
        json.key("reason"); json.string("no population observation");
    } else {
        json.key("tick"); json.uint_string(journal.census().tick);
        json.key("living_mortals"); json.uint_string(journal.census().living_mortals);
        json.key("resident_death_records"); json.uint_string(journal.census().resident_death_records);
        json.key("founders_alive"); json.uint_string(journal.census().founders_alive);
        json.key("zero_living_mortals"); json.boolean(journal.census().zero_living_mortals);
    }
    json.end_object();
    json.key("events");
    json.begin_array();
    for (const auto& event : journal.events()) {
        json.item();
        detail::write_event(json, event);
    }
    json.end_array();
    json.key("pixels");
    json.begin_array();
    for (const auto& entry : journal.pixels()) {
        json.item();
        detail::write_pixel(json, entry.second);
    }
    json.end_array();
    json.key("hall_of_fame");
    json.begin_object();
    json.key("available"); json.boolean(hall.ok);
    json.key("all_time"); json.boolean(false);
    json.key("history_scope"); json.string(hall.history_scope);
    if (!hall.ok) {
        json.key("error"); json.string(hall.error.empty() ? "Hall of Fame could not be reconciled." : hall.error);
    }
    json.key("entries");
    json.begin_array();
    if (hall.ok) {
        for (const auto& entry : hall.entries) {
            json.item();
            json.begin_object();
            json.key("category"); json.string(entry.category);
            json.key("pixel_id"); json.uint_string(entry.pixel_id);
            json.key("display_name"); json.string_or_null(entry.display_name);
            json.key("event_tick"); json.uint_string(entry.event_tick);
            json.key("age_ticks"); json.uint_or_null(entry.age_ticks);
            json.key("achievement"); json.string(entry.achievement);
            json.key("evidence_ordinal"); json.uint_or_null(entry.evidence_ordinal);
            json.key("evidence_source"); json.string(entry.evidence_source);
            json.end_object();
        }
    }
    json.end_array();
    json.key("unavailable");
    json.begin_array();
    for (const auto& missing : hall.unavailable) {
        json.item();
        json.begin_object();
        json.key("category"); json.string(missing.category);
        json.key("reason"); json.string(missing.reason);
        json.end_object();
    }
    json.end_array();
    json.end_object();
    json.end_object();
    return json.text();
}

} // namespace genesis::observatory
