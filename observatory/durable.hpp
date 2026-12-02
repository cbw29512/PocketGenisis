#pragma once
// Host observatory disk log. This is not PGHS, not Elecrow storage, and not an all-time certificate.
// Sealed segment files are create-only. The manifest is the resumable cursor and is the only replaced file.
#include "journal.hpp"
#include <cerrno>
#include <cstdio>
#include <cstring>
#include <limits>
#include <stdexcept>
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <utility>

namespace genesis::observatory {

inline constexpr const char* segment_schema_id = "pocketgenesis.history.segment.v1";
inline constexpr const char* manifest_schema_id = "pocketgenesis.history.manifest.v1";

enum class CommitStop { segment_linked, committed };

namespace disk_detail {
inline std::uint32_t crc32(std::string_view bytes) noexcept {
    std::uint32_t crc = 0xffffffffu;
    for (unsigned char c : bytes) {
        crc ^= c;
        for (int bit = 0; bit < 8; ++bit) crc = (crc >> 1) ^ (0xedb88320u & (0u - (crc & 1u)));
    }
    return ~crc;
}
inline std::string crc_hex(std::string_view bytes) {
    std::ostringstream out;
    out << std::hex << std::setfill('0') << std::setw(8) << crc32(bytes);
    return out.str();
}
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
inline std::string quoted_u64(std::uint64_t value) { return json_string(std::to_string(value)); }

inline bool read_file(const std::string& path, std::string& out) {
    const int fd = ::open(path.c_str(), O_RDONLY | O_CLOEXEC | O_NOFOLLOW);
    if (fd < 0) return false;
    out.clear();
    char buffer[4096];
    while (true) {
        const auto n = ::read(fd, buffer, sizeof buffer);
        if (n < 0 && errno == EINTR) continue;
        if (n < 0) { ::close(fd); return false; }
        if (n == 0) break;
        out.append(buffer, static_cast<std::size_t>(n));
    }
    ::close(fd);
    return true;
}
inline bool fsync_path(const std::string& path) {
    const int fd = ::open(path.c_str(), O_RDONLY | O_CLOEXEC | O_DIRECTORY);
    if (fd < 0) return false;
    const bool ok = ::fsync(fd) == 0;
    ::close(fd);
    return ok;
}
inline bool publish_new(const std::string& directory, const std::string& final_path, const std::string& bytes) {
    std::string existing;
    if (read_file(final_path, existing)) return existing == bytes;
    std::string temp = directory + "/.commit-XXXXXX";
    const int fd = ::mkstemp(temp.data());
    if (fd < 0) return false;
    std::size_t offset = 0;
    bool ok = true;
    while (offset < bytes.size()) {
        const auto n = ::write(fd, bytes.data() + offset, bytes.size() - offset);
        if (n < 0 && errno == EINTR) continue;
        if (n <= 0) { ok = false; break; }
        offset += static_cast<std::size_t>(n);
    }
    ok = ok && ::fsync(fd) == 0;
    ::close(fd);
    std::string readback;
    ok = ok && read_file(temp, readback) && readback == bytes;
    if (ok && ::link(temp.c_str(), final_path.c_str()) != 0) {
        std::string raced;
        ok = read_file(final_path, raced) && raced == bytes;
    }
    ::unlink(temp.c_str());
    return ok && fsync_path(directory);
}
inline bool replace_manifest(const std::string& directory, const std::string& bytes) {
    std::string temp = directory + "/.manifest-XXXXXX";
    const int fd = ::mkstemp(temp.data());
    if (fd < 0) return false;
    std::size_t offset = 0;
    bool ok = true;
    while (offset < bytes.size()) {
        const auto n = ::write(fd, bytes.data() + offset, bytes.size() - offset);
        if (n < 0 && errno == EINTR) continue;
        if (n <= 0) { ok = false; break; }
        offset += static_cast<std::size_t>(n);
    }
    ok = ok && ::fsync(fd) == 0;
    ::close(fd);
    std::string readback;
    ok = ok && read_file(temp, readback) && readback == bytes;
    if (ok && ::rename(temp.c_str(), (directory + "/manifest.json").c_str()) != 0) ok = false;
    if (!ok) ::unlink(temp.c_str());
    return ok && fsync_path(directory);
}

struct Value {
    enum class Kind { null, boolean, number, string, array, object };
    Kind kind{Kind::null};
    bool flag{};
    std::string text;
    std::vector<Value> array;
    std::vector<std::pair<std::string, Value>> fields;
    const Value* find(std::string_view key) const {
        for (const auto& field : fields) {
            if (field.first == key) return &field.second;
        }
        return nullptr;
    }
};

class Parser {
public:
    explicit Parser(std::string_view text) : text_(text) {}
    Value parse() {
        auto value = read_value();
        skip();
        if (at_ != text_.size()) fail("trailing data");
        return value;
    }
private:
    std::string_view text_;
    std::size_t at_{};
    [[noreturn]] void fail(const char* message) { throw std::runtime_error(message); }
    void skip() {
        while (at_ < text_.size() && (text_[at_] == ' ' || text_[at_] == '\n' || text_[at_] == '\r' || text_[at_] == '\t'))
            ++at_;
    }
    char get() {
        if (at_ >= text_.size()) fail("truncated json");
        return text_[at_++];
    }
    Value read_value() {
        skip();
        if (at_ >= text_.size()) fail("truncated json");
        const char c = text_[at_];
        if (c == '{') return read_object();
        if (c == '[') return read_array();
        if (c == '"') return read_string();
        if (c == 't' || c == 'f') return read_bool();
        if (c == 'n') return read_null();
        if (c == '-' || (c >= '0' && c <= '9')) return read_number();
        fail("invalid json");
    }
    Value read_object() {
        if (get() != '{') fail("object");
        Value value;
        value.kind = Value::Kind::object;
        skip();
        if (at_ < text_.size() && text_[at_] == '}') { ++at_; return value; }
        while (true) {
            skip();
            auto key = read_string();
            skip();
            if (get() != ':') fail("colon");
            for (const auto& field : value.fields) {
                if (field.first == key.text) fail("duplicate key");
            }
            value.fields.push_back({std::move(key.text), read_value()});
            skip();
            const char end = get();
            if (end == '}') break;
            if (end != ',') fail("object separator");
        }
        return value;
    }
    Value read_array() {
        if (get() != '[') fail("array");
        Value value;
        value.kind = Value::Kind::array;
        skip();
        if (at_ < text_.size() && text_[at_] == ']') { ++at_; return value; }
        while (true) {
            value.array.push_back(read_value());
            skip();
            const char end = get();
            if (end == ']') break;
            if (end != ',') fail("array separator");
        }
        return value;
    }
    Value read_string() {
        if (get() != '"') fail("string");
        Value value;
        value.kind = Value::Kind::string;
        while (true) {
            const char c = get();
            if (c == '"') break;
            if (c == '\\') {
                const char esc = get();
                if (esc == '"' || esc == '\\' || esc == '/') value.text += esc;
                else if (esc == 'n') value.text += '\n';
                else if (esc == 'r') value.text += '\r';
                else if (esc == 't') value.text += '\t';
                else if (esc == 'u') {
                    int code = 0;
                    for (int i = 0; i < 4; ++i) {
                        const char hex = get();
                        code <<= 4;
                        if (hex >= '0' && hex <= '9') code += hex - '0';
                        else if (hex >= 'a' && hex <= 'f') code += hex - 'a' + 10;
                        else fail("hex");
                    }
                    if (code > 0x7f) fail("non-ascii escape");
                    value.text += static_cast<char>(code);
                } else fail("escape");
            } else if (static_cast<unsigned char>(c) < 0x20) fail("raw control");
            else value.text += c;
        }
        return value;
    }
    Value read_bool() {
        Value value;
        value.kind = Value::Kind::boolean;
        if (text_.substr(at_, 4) == "true") { at_ += 4; value.flag = true; return value; }
        if (text_.substr(at_, 5) == "false") { at_ += 5; value.flag = false; return value; }
        fail("bool");
    }
    Value read_null() {
        if (text_.substr(at_, 4) != "null") fail("null");
        at_ += 4;
        return {};
    }
    Value read_number() {
        const auto start = at_;
        if (text_[at_] == '-') ++at_;
        if (at_ >= text_.size() || text_[at_] < '0' || text_[at_] > '9') fail("number");
        if (text_[at_] == '0') ++at_;
        else while (at_ < text_.size() && text_[at_] >= '0' && text_[at_] <= '9') ++at_;
        if (at_ < text_.size() && (text_[at_] == '.' || text_[at_] == 'e' || text_[at_] == 'E')) fail("integer only");
        Value value;
        value.kind = Value::Kind::number;
        value.text = std::string(text_.substr(start, at_ - start));
        return value;
    }
};

inline const Value& need(const Value& object, const char* key) {
    const auto* value = object.find(key);
    if (!value) throw std::runtime_error(key);
    return *value;
}
inline std::uint64_t parse_u64(const std::string& text) {
    if (text.empty() || (text.size() > 1 && text[0] == '0')) throw std::runtime_error("uint");
    std::uint64_t value = 0;
    for (char c : text) {
        if (c < '0' || c > '9') throw std::runtime_error("uint");
        const auto digit = static_cast<std::uint64_t>(c - '0');
        if (value > (std::numeric_limits<std::uint64_t>::max() - digit) / 10) throw std::runtime_error("uint");
        value = value * 10 + digit;
    }
    return value;
}
inline std::uint64_t u64_string(const Value& value) {
    if (value.kind != Value::Kind::string) throw std::runtime_error("uint string");
    return parse_u64(value.text);
}
inline std::optional<std::uint64_t> optional_u64(const Value& value) {
    if (value.kind == Value::Kind::null) return std::nullopt;
    return u64_string(value);
}
inline std::uint8_t byte_number(const Value& value) {
    if (value.kind != Value::Kind::number) throw std::runtime_error("byte");
    const auto parsed = parse_u64(value.text);
    if (parsed > 100) throw std::runtime_error("byte");
    return static_cast<std::uint8_t>(parsed);
}

inline void encode_binding(std::string& out, const WorldBinding& binding) {
    out += "{\"world_id\":";
    out += json_string(binding.world_id);
    out += ",\"seed\":";
    out += quoted_u64(binding.seed);
    out += ",\"rules_label\":";
    out += json_string(binding.rules_label);
    out += ",\"world_kind\":\"experimental\"}";
}
inline WorldBinding decode_binding(const Value& value) {
    if (value.kind != Value::Kind::object) throw std::runtime_error("binding");
    WorldBinding binding;
    binding.world_id = need(value, "world_id").text;
    binding.seed = u64_string(need(value, "seed"));
    binding.rules_label = need(value, "rules_label").text;
    if (need(value, "world_kind").text != "experimental" || !valid_binding(binding))
        throw std::runtime_error("binding");
    if (value.fields.size() != 4) throw std::runtime_error("binding keys");
    return binding;
}
inline void encode_event(std::string& out, const Event& event) {
    out += "{\"ordinal\":";
    out += quoted_u64(event.ordinal);
    out += ",\"category\":";
    out += json_string(category_name(event.category));
    out += ",\"kind\":";
    out += json_string(event.kind);
    out += ",\"tick\":";
    out += quoted_u64(event.tick);
    out += ",\"subject_id\":";
    out += quoted_u64(event.subject_id);
    out += ",\"source\":";
    out += json_string(event.source ? event.source : "");
    out += ",\"capture\":";
    out += json_string(event.capture);
    out += ",\"parent1\":";
    out += quoted_u64(event.parent1);
    out += ",\"parent2\":";
    out += quoted_u64(event.parent2);
    out += ",\"birth_tick\":";
    out += quoted_u64(event.birth_tick);
    out += ",\"death_cause\":";
    if (event.death_cause) out += json_string(death_cause_name(static_cast<DeathCause>(*event.death_cause)));
    else out += "null";
    out += ",\"fatal_at_birth\":";
    out += event.fatal_at_birth ? "true" : "false";
    out += ",\"has_personality\":";
    out += event.has_personality ? "true" : "false";
    out += ",\"personality\":";
    if (!event.has_personality) out += "null";
    else {
        out += '[';
        for (std::size_t i = 0; i < event.personality.size(); ++i) {
            if (i) out += ',';
            out += std::to_string(event.personality[i]);
        }
        out += ']';
    }
    out += ",\"purpose\":";
    out += event.has_personality ? json_string(event.purpose) : "null";
    auto opt16 = [&](const std::optional<std::uint16_t>& value) {
        if (value) out += quoted_u64(*value);
        else out += "null";
    };
    out += ",\"x\":";
    opt16(event.x);
    out += ",\"y\":";
    opt16(event.y);
    out += ",\"technology_index\":";
    if (event.technology_index) out += quoted_u64(*event.technology_index);
    else out += "null";
    out += ",\"technology_name\":";
    out += event.technology_name.empty() ? "null" : json_string(event.technology_name);
    out += ",\"building_kind\":";
    if (event.building_kind) out += quoted_u64(*event.building_kind);
    else out += "null";
    out += ",\"building_name\":";
    out += event.building_name.empty() ? "null" : json_string(event.building_name);
    out += ",\"tile\":";
    opt16(event.tile);
    auto opt64 = [&](const std::optional<std::uint64_t>& value) {
        if (value) out += quoted_u64(*value);
        else out += "null";
    };
    out += ",\"delivered\":";
    opt64(event.delivered);
    out += ",\"food_lost\":";
    opt64(event.food_lost);
    out += ",\"wood_lost\":";
    opt64(event.wood_lost);
    out += ",\"unsupported\":[";
    for (std::size_t i = 0; i < event.unsupported.size(); ++i) {
        if (i) out += ',';
        out += json_string(event.unsupported[i]);
    }
    out += "]}";
}
inline Event decode_event(const Value& value) {
    if (value.kind != Value::Kind::object || value.fields.size() != 26) throw std::runtime_error("event keys");
    Event event;
    event.ordinal = u64_string(need(value, "ordinal"));
    const auto category = need(value, "category").text;
    if (category == "founder_identity") event.category = EventCategory::founder_identity;
    else if (category == "pixel_birth") event.category = EventCategory::pixel_birth;
    else if (category == "pixel_death") event.category = EventCategory::pixel_death;
    else if (category == "technology") event.category = EventCategory::technology;
    else if (category == "construction") event.category = EventCategory::construction;
    else if (category == "catastrophe") event.category = EventCategory::catastrophe;
    else throw std::runtime_error("category");
    event.kind = need(value, "kind").text;
    event.tick = u64_string(need(value, "tick"));
    event.subject_id = u64_string(need(value, "subject_id"));
    event.source = canonical_source(need(value, "source").text);
    event.capture = need(value, "capture").text;
    event.parent1 = u64_string(need(value, "parent1"));
    event.parent2 = u64_string(need(value, "parent2"));
    event.birth_tick = u64_string(need(value, "birth_tick"));
    const auto& cause = need(value, "death_cause");
    if (cause.kind == Value::Kind::string) {
        const char* names[] = {"starvation", "dehydration", "old_age", "childbirth", "disease", "parental_childbirth"};
        bool matched = false;
        for (std::uint8_t i = 0; i < 6; ++i) {
            if (cause.text == names[i]) {
                event.death_cause = static_cast<std::uint8_t>(i + 1);
                matched = true;
            }
        }
        if (!matched) throw std::runtime_error("cause");
    } else if (cause.kind != Value::Kind::null) throw std::runtime_error("cause");
    event.fatal_at_birth = need(value, "fatal_at_birth").flag;
    event.has_personality = need(value, "has_personality").flag;
    const auto& personality = need(value, "personality");
    if (event.has_personality) {
        if (personality.kind != Value::Kind::array || personality.array.size() != 6) throw std::runtime_error("personality");
        for (std::size_t i = 0; i < 6; ++i) event.personality[i] = byte_number(personality.array[i]);
        event.purpose = need(value, "purpose").text;
    } else if (personality.kind != Value::Kind::null || need(value, "purpose").kind != Value::Kind::null) {
        throw std::runtime_error("personality");
    }
    auto opt16 = [](const Value& item) -> std::optional<std::uint16_t> {
        auto parsed = optional_u64(item);
        if (!parsed) return std::nullopt;
        if (*parsed > std::numeric_limits<std::uint16_t>::max()) throw std::runtime_error("u16");
        return static_cast<std::uint16_t>(*parsed);
    };
    event.x = opt16(need(value, "x"));
    event.y = opt16(need(value, "y"));
    auto opt_index = [](const Value& item) -> std::optional<unsigned> {
        auto parsed = optional_u64(item);
        if (!parsed) return std::nullopt;
        if (*parsed > std::numeric_limits<unsigned>::max()) throw std::runtime_error("index");
        return static_cast<unsigned>(*parsed);
    };
    event.technology_index = opt_index(need(value, "technology_index"));
    const auto& tech_name = need(value, "technology_name");
    if (tech_name.kind == Value::Kind::string) event.technology_name = tech_name.text;
    else if (tech_name.kind != Value::Kind::null) throw std::runtime_error("technology name");
    event.building_kind = opt_index(need(value, "building_kind"));
    const auto& building = need(value, "building_name");
    if (building.kind == Value::Kind::string) event.building_name = building.text;
    else if (building.kind != Value::Kind::null) throw std::runtime_error("building name");
    event.tile = opt16(need(value, "tile"));
    event.delivered = optional_u64(need(value, "delivered"));
    event.food_lost = optional_u64(need(value, "food_lost"));
    event.wood_lost = optional_u64(need(value, "wood_lost"));
    const auto& unsupported = need(value, "unsupported");
    if (unsupported.kind != Value::Kind::array) throw std::runtime_error("unsupported");
    std::vector<std::string> names;
    for (const auto& item : unsupported.array) {
        if (item.kind != Value::Kind::string || item.text.empty()) throw std::runtime_error("unsupported");
        names.push_back(item.text);
    }
    auto matches = [&](const auto& expected) {
        if (names.size() != expected.size()) return false;
        for (std::size_t i = 0; i < expected.size(); ++i) {
            if (names[i] != expected[i]) return false;
        }
        return true;
    };
    if (event.category == EventCategory::technology) {
        if (!matches(technology_unsupported)) throw std::runtime_error("unsupported");
        event.unsupported.assign(technology_unsupported.begin(), technology_unsupported.end());
    } else if (event.category == EventCategory::catastrophe) {
        if (!matches(catastrophe_unsupported)) throw std::runtime_error("unsupported");
        event.unsupported.assign(catastrophe_unsupported.begin(), catastrophe_unsupported.end());
    } else if (event.category == EventCategory::construction) {
        if (!names.empty()) throw std::runtime_error("unsupported");
    } else {
        if (!matches(pixel_unsupported)) throw std::runtime_error("unsupported");
        event.unsupported.assign(pixel_unsupported.begin(), pixel_unsupported.end());
    }
    return event;
}
inline void encode_pixel(std::string& out, const PixelRecord& pixel) {
    out += "{\"pixel_id\":";
    out += quoted_u64(pixel.pixel_id);
    out += ",\"founder\":";
    out += pixel.founder ? "true" : "false";
    out += ",\"parent1\":";
    out += quoted_u64(pixel.parent1);
    out += ",\"parent2\":";
    out += quoted_u64(pixel.parent2);
    out += ",\"birth_tick\":";
    out += quoted_u64(pixel.birth_tick);
    auto opt = [&](const std::optional<std::uint64_t>& value) {
        if (value) out += quoted_u64(*value);
        else out += "null";
    };
    out += ",\"birth_event\":";
    opt(pixel.birth_event);
    out += ",\"death_tick\":";
    opt(pixel.death_tick);
    out += ",\"death_cause\":";
    if (pixel.death_cause) out += json_string(death_cause_name(static_cast<DeathCause>(*pixel.death_cause)));
    else out += "null";
    out += ",\"death_event\":";
    opt(pixel.death_event);
    out += ",\"fatal_at_birth\":";
    out += pixel.fatal_at_birth ? "true" : "false";
    out += ",\"survival\":";
    out += json_string(pixel.survival);
    out += ",\"history_incomplete\":";
    out += pixel.history_incomplete ? "true" : "false";
    out += ",\"snapshot_tick\":";
    out += quoted_u64(pixel.snapshot_tick);
    out += ",\"has_personality\":";
    out += pixel.has_personality ? "true" : "false";
    auto traits = [&](const std::array<std::uint8_t, 6>& values, bool present) {
        if (!present) { out += "null"; return; }
        out += '[';
        for (std::size_t i = 0; i < values.size(); ++i) {
            if (i) out += ',';
            out += std::to_string(values[i]);
        }
        out += ']';
    };
    out += ",\"personality_first\":";
    traits(pixel.personality_first, pixel.has_personality);
    out += ",\"personality_last\":";
    traits(pixel.personality_last, pixel.has_personality);
    out += ",\"personality_first_tick\":";
    if (pixel.has_personality) out += quoted_u64(pixel.personality_first_tick);
    else out += "null";
    out += ",\"personality_last_tick\":";
    if (pixel.has_personality) out += quoted_u64(pixel.personality_last_tick);
    else out += "null";
    out += ",\"purpose\":";
    out += pixel.has_personality ? json_string(pixel.purpose_at_last_observation) : "null";
    out += ",\"x\":";
    if (pixel.x) out += quoted_u64(*pixel.x);
    else out += "null";
    out += ",\"y\":";
    if (pixel.y) out += quoted_u64(*pixel.y);
    else out += "null";
    out += '}';
}
inline PixelRecord decode_pixel(const Value& value) {
    if (value.kind != Value::Kind::object || value.fields.size() != 21) throw std::runtime_error("pixel keys");
    PixelRecord pixel;
    pixel.pixel_id = u64_string(need(value, "pixel_id"));
    pixel.founder = need(value, "founder").flag;
    pixel.parent1 = u64_string(need(value, "parent1"));
    pixel.parent2 = u64_string(need(value, "parent2"));
    pixel.birth_tick = u64_string(need(value, "birth_tick"));
    pixel.birth_event = optional_u64(need(value, "birth_event"));
    pixel.death_tick = optional_u64(need(value, "death_tick"));
    const auto& cause = need(value, "death_cause");
    if (cause.kind == Value::Kind::string) {
        const char* names[] = {"starvation", "dehydration", "old_age", "childbirth", "disease", "parental_childbirth"};
        bool matched = false;
        for (std::uint8_t i = 0; i < 6; ++i) {
            if (cause.text == names[i]) { pixel.death_cause = static_cast<std::uint8_t>(i + 1); matched = true; }
        }
        if (!matched) throw std::runtime_error("pixel cause");
    } else if (cause.kind != Value::Kind::null) throw std::runtime_error("pixel cause");
    pixel.death_event = optional_u64(need(value, "death_event"));
    pixel.fatal_at_birth = need(value, "fatal_at_birth").flag;
    pixel.survival = need(value, "survival").text;
    pixel.name_status = "unavailable";
    pixel.history_incomplete = need(value, "history_incomplete").flag;
    pixel.snapshot_tick = u64_string(need(value, "snapshot_tick"));
    pixel.has_personality = need(value, "has_personality").flag;
    auto traits = [&](const char* key, std::array<std::uint8_t, 6>& dest) {
        const auto& item = need(value, key);
        if (!pixel.has_personality) {
            if (item.kind != Value::Kind::null) throw std::runtime_error(key);
            return;
        }
        if (item.kind != Value::Kind::array || item.array.size() != 6) throw std::runtime_error(key);
        for (std::size_t i = 0; i < 6; ++i) dest[i] = byte_number(item.array[i]);
    };
    traits("personality_first", pixel.personality_first);
    traits("personality_last", pixel.personality_last);
    if (pixel.has_personality) {
        pixel.personality_first_tick = u64_string(need(value, "personality_first_tick"));
        pixel.personality_last_tick = u64_string(need(value, "personality_last_tick"));
        pixel.purpose_at_last_observation = need(value, "purpose").text;
    } else if (need(value, "personality_first_tick").kind != Value::Kind::null ||
               need(value, "personality_last_tick").kind != Value::Kind::null ||
               need(value, "purpose").kind != Value::Kind::null) {
        throw std::runtime_error("pixel personality");
    }
    auto coord = [](const Value& item) -> std::optional<std::uint16_t> {
        auto parsed = optional_u64(item);
        if (!parsed) return std::nullopt;
        if (*parsed > std::numeric_limits<std::uint16_t>::max()) throw std::runtime_error("coord");
        return static_cast<std::uint16_t>(*parsed);
    };
    pixel.x = coord(need(value, "x"));
    pixel.y = coord(need(value, "y"));
    return pixel;
}

inline std::string encode_segment(std::uint64_t index, std::uint64_t first_ordinal, const Journal::Image& state,
                                  std::size_t event_begin, std::size_t gap_begin) {
    std::string out = "{\"schema_id\":";
    out += json_string(segment_schema_id);
    out += ",\"schema_version\":1,\"segment_index\":";
    out += quoted_u64(index);
    out += ",\"first_ordinal\":";
    out += quoted_u64(first_ordinal);
    out += ",\"binding\":";
    encode_binding(out, state.binding);
    out += ",\"events\":[";
    for (std::size_t i = event_begin; i < state.events.size(); ++i) {
        if (i != event_begin) out += ',';
        encode_event(out, state.events[i]);
    }
    out += "],\"gaps\":[";
    for (std::size_t i = gap_begin; i < state.gaps.size(); ++i) {
        if (i != gap_begin) out += ',';
        const auto& gap = state.gaps[i];
        out += "{\"code\":";
        out += json_string(gap.code);
        out += ",\"detail\":";
        out += json_string(gap.detail);
        out += ",\"tick\":";
        out += quoted_u64(gap.tick);
        out += ",\"first_id\":";
        out += quoted_u64(gap.first_id);
        out += ",\"last_id\":";
        out += quoted_u64(gap.last_id);
        out += '}';
    }
    out += "],\"pixels\":[";
    bool first_pixel = true;
    for (const auto& entry : state.pixels) {
        if (!first_pixel) out += ',';
        first_pixel = false;
        encode_pixel(out, entry.second);
    }
    out += "],\"cursor\":{\"tick\":";
    out += quoted_u64(state.cursor_tick);
    out += ",\"next_citizen_id\":";
    out += quoted_u64(state.cursor_next);
    out += ",\"archive_count\":";
    out += quoted_u64(state.cursor_archive);
    out += ",\"attached_tick\":";
    out += quoted_u64(state.coverage.attached_tick);
    out += ",\"through_tick\":";
    out += quoted_u64(state.coverage.through_tick);
    out += ",\"ticks_per_year\":";
    out += quoted_u64(state.coverage.ticks_per_year);
    out += ",\"continuous_from_founding\":";
    out += state.coverage.continuous_from_founding ? "true" : "false";
    out += ",\"history_scope\":";
    out += json_string(state.coverage.history_scope ? state.coverage.history_scope : "");
    out += "},\"census\":{\"available\":true,\"tick\":";
    out += quoted_u64(state.census.tick);
    out += ",\"living_mortals\":";
    out += quoted_u64(state.census.living_mortals);
    out += ",\"resident_death_records\":";
    out += quoted_u64(state.census.resident_death_records);
    out += ",\"founders_alive\":";
    out += quoted_u64(state.census.founders_alive);
    out += ",\"zero_living_mortals\":";
    out += state.census.zero_living_mortals ? "true" : "false";
    out += "}}";
    return out;
}

inline bool same_event_prefix(const std::vector<Event>& current, const std::vector<Event>& baseline) {
    if (current.size() < baseline.size()) return false;
    for (std::size_t i = 0; i < baseline.size(); ++i) {
        const auto& a = current[i];
        const auto& b = baseline[i];
        if (a.ordinal != b.ordinal || a.category != b.category || a.kind != b.kind || a.tick != b.tick ||
            a.subject_id != b.subject_id || a.capture != b.capture || a.death_cause != b.death_cause ||
            a.fatal_at_birth != b.fatal_at_birth)
            return false;
    }
    return true;
}
inline bool same_gap_prefix(const std::vector<Gap>& current, const std::vector<Gap>& baseline) {
    if (current.size() < baseline.size()) return false;
    for (std::size_t i = 0; i < baseline.size(); ++i) {
        const auto& a = current[i];
        const auto& b = baseline[i];
        if (a.code != b.code || a.detail != b.detail || a.tick != b.tick || a.first_id != b.first_id ||
            a.last_id != b.last_id)
            return false;
    }
    return true;
}
inline bool same_pixel(const PixelRecord& a, const PixelRecord& b) {
    return a.pixel_id == b.pixel_id && a.founder == b.founder && a.parent1 == b.parent1 && a.parent2 == b.parent2 &&
           a.birth_tick == b.birth_tick && a.birth_event == b.birth_event && a.death_tick == b.death_tick &&
           a.death_cause == b.death_cause && a.death_event == b.death_event && a.fatal_at_birth == b.fatal_at_birth &&
           a.survival == b.survival && a.history_incomplete == b.history_incomplete && a.snapshot_tick == b.snapshot_tick &&
           a.has_personality == b.has_personality && a.personality_first == b.personality_first &&
           a.personality_last == b.personality_last && a.personality_first_tick == b.personality_first_tick &&
           a.personality_last_tick == b.personality_last_tick &&
           a.purpose_at_last_observation == b.purpose_at_last_observation && a.x == b.x && a.y == b.y;
}
inline bool same_snapshot(const Journal::Image& a, const Journal::Image& b) {
    if (a.events.size() != b.events.size() || a.gaps.size() != b.gaps.size() || a.cursor_tick != b.cursor_tick ||
        a.cursor_next != b.cursor_next || a.cursor_archive != b.cursor_archive ||
        a.coverage.through_tick != b.coverage.through_tick || a.census.tick != b.census.tick ||
        a.census.living_mortals != b.census.living_mortals ||
        a.census.resident_death_records != b.census.resident_death_records ||
        a.census.founders_alive != b.census.founders_alive || a.census.zero_living_mortals != b.census.zero_living_mortals ||
        a.pixels.size() != b.pixels.size())
        return false;
    for (const auto& entry : a.pixels) {
        const auto it = b.pixels.find(entry.first);
        if (it == b.pixels.end() || !same_pixel(entry.second, it->second)) return false;
    }
    return true;
}

struct ListedSegment {
    std::string name;
    std::string crc;
    std::uint64_t events{};
    std::uint64_t gaps{};
};

inline std::string encode_manifest(const WorldBinding& binding, const std::vector<ListedSegment>& segments) {
    std::string out = "{\"schema_id\":";
    out += json_string(manifest_schema_id);
    out += ",\"schema_version\":1,\"binding\":";
    encode_binding(out, binding);
    out += ",\"segments\":[";
    for (std::size_t i = 0; i < segments.size(); ++i) {
        if (i) out += ',';
        out += "{\"name\":";
        out += json_string(segments[i].name);
        out += ",\"crc32\":";
        out += json_string(segments[i].crc);
        out += ",\"events\":";
        out += quoted_u64(segments[i].events);
        out += ",\"gaps\":";
        out += quoted_u64(segments[i].gaps);
        out += '}';
    }
    out += "]}";
    return out;
}
} // namespace disk_detail

class DurableArchive {
public:
    static std::optional<DurableArchive> create(const std::string& directory, WorldBinding binding, const World& world) {
        if (!prepare_directory(directory)) return std::nullopt;
        auto journal = Journal::open(std::move(binding), world);
        if (!journal) return std::nullopt;
        DurableArchive archive;
        archive.directory_ = directory;
        archive.journal_ = std::move(*journal);
        if (!archive.commit()) return std::nullopt;
        return archive;
    }
    static std::optional<DurableArchive> open(const std::string& directory) {
        try {
            std::string manifest_bytes;
            if (!disk_detail::read_file(directory + "/manifest.json", manifest_bytes)) return std::nullopt;
            const auto manifest = disk_detail::Parser(manifest_bytes).parse();
            if (manifest.kind != disk_detail::Value::Kind::object || manifest.fields.size() != 4) return std::nullopt;
            if (disk_detail::need(manifest, "schema_id").text != manifest_schema_id) return std::nullopt;
            if (disk_detail::need(manifest, "schema_version").text != "1") return std::nullopt;
            DurableArchive archive;
            archive.directory_ = directory;
            Journal::Image image;
            image.binding = disk_detail::decode_binding(disk_detail::need(manifest, "binding"));
            const auto& listed = disk_detail::need(manifest, "segments");
            if (listed.kind != disk_detail::Value::Kind::array || listed.array.empty()) return std::nullopt;
            std::uint64_t event_total = 0;
            std::uint64_t gap_total = 0;
            bool started = false;
            for (std::size_t i = 0; i < listed.array.size(); ++i) {
                const auto& row = listed.array[i];
                if (row.kind != disk_detail::Value::Kind::object || row.fields.size() != 4) return std::nullopt;
                disk_detail::ListedSegment ref;
                ref.name = disk_detail::need(row, "name").text;
                ref.crc = disk_detail::need(row, "crc32").text;
                ref.events = disk_detail::u64_string(disk_detail::need(row, "events"));
                ref.gaps = disk_detail::u64_string(disk_detail::need(row, "gaps"));
                if (ref.name != segment_name(i + 1)) return std::nullopt;
                std::string bytes;
                if (!disk_detail::read_file(directory + "/segments/" + ref.name, bytes)) return std::nullopt;
                if (disk_detail::crc_hex(bytes) != ref.crc) return std::nullopt;
                const auto segment = disk_detail::Parser(bytes).parse();
                if (segment.kind != disk_detail::Value::Kind::object || segment.fields.size() != 10) return std::nullopt;
                if (disk_detail::need(segment, "schema_id").text != segment_schema_id) return std::nullopt;
                if (disk_detail::need(segment, "schema_version").text != "1") return std::nullopt;
                if (disk_detail::u64_string(disk_detail::need(segment, "segment_index")) != i + 1) return std::nullopt;
                if (disk_detail::u64_string(disk_detail::need(segment, "first_ordinal")) != event_total + 1)
                    return std::nullopt;
                auto binding = disk_detail::decode_binding(disk_detail::need(segment, "binding"));
                if (binding.world_id != image.binding.world_id || binding.seed != image.binding.seed ||
                    binding.rules_label != image.binding.rules_label)
                    return std::nullopt;
                const auto& events = disk_detail::need(segment, "events");
                const auto& gaps = disk_detail::need(segment, "gaps");
                if (events.kind != disk_detail::Value::Kind::array || gaps.kind != disk_detail::Value::Kind::array)
                    return std::nullopt;
                if (events.array.size() != ref.events || gaps.array.size() != ref.gaps) return std::nullopt;
                for (const auto& item : events.array) image.events.push_back(disk_detail::decode_event(item));
                for (const auto& item : gaps.array) {
                    if (item.kind != disk_detail::Value::Kind::object || item.fields.size() != 5) return std::nullopt;
                    Gap gap;
                    gap.code = disk_detail::need(item, "code").text;
                    gap.detail = disk_detail::need(item, "detail").text;
                    gap.tick = disk_detail::u64_string(disk_detail::need(item, "tick"));
                    gap.first_id = disk_detail::u64_string(disk_detail::need(item, "first_id"));
                    gap.last_id = disk_detail::u64_string(disk_detail::need(item, "last_id"));
                    image.gaps.push_back(std::move(gap));
                }
                image.pixels.clear();
                const auto& pixels = disk_detail::need(segment, "pixels");
                if (pixels.kind != disk_detail::Value::Kind::array) return std::nullopt;
                for (const auto& item : pixels.array) {
                    auto pixel = disk_detail::decode_pixel(item);
                    const auto id = pixel.pixel_id;
                    if (!image.pixels.emplace(id, std::move(pixel)).second) return std::nullopt;
                }
                const auto& cursor = disk_detail::need(segment, "cursor");
                if (cursor.kind != disk_detail::Value::Kind::object || cursor.fields.size() != 8) return std::nullopt;
                image.cursor_tick = disk_detail::u64_string(disk_detail::need(cursor, "tick"));
                image.cursor_next = disk_detail::u64_string(disk_detail::need(cursor, "next_citizen_id"));
                image.cursor_archive = static_cast<std::size_t>(disk_detail::u64_string(disk_detail::need(cursor, "archive_count")));
                image.coverage.attached_tick = disk_detail::u64_string(disk_detail::need(cursor, "attached_tick"));
                image.coverage.through_tick = disk_detail::u64_string(disk_detail::need(cursor, "through_tick"));
                image.coverage.ticks_per_year = disk_detail::u64_string(disk_detail::need(cursor, "ticks_per_year"));
                image.coverage.continuous_from_founding = disk_detail::need(cursor, "continuous_from_founding").flag;
                const auto scope = disk_detail::need(cursor, "history_scope").text;
                if (scope == scope_continuous) image.coverage.history_scope = scope_continuous;
                else if (scope == scope_resident) image.coverage.history_scope = scope_resident;
                else return std::nullopt;
                const auto& census = disk_detail::need(segment, "census");
                if (census.kind != disk_detail::Value::Kind::object || census.fields.size() != 6) return std::nullopt;
                if (!disk_detail::need(census, "available").flag) return std::nullopt;
                image.census.available = true;
                image.census.tick = disk_detail::u64_string(disk_detail::need(census, "tick"));
                image.census.living_mortals = disk_detail::u64_string(disk_detail::need(census, "living_mortals"));
                image.census.resident_death_records = disk_detail::u64_string(disk_detail::need(census, "resident_death_records"));
                image.census.founders_alive = disk_detail::u64_string(disk_detail::need(census, "founders_alive"));
                image.census.zero_living_mortals = disk_detail::need(census, "zero_living_mortals").flag;
                if (started && (image.coverage.attached_tick != archive.attached_tick_ ||
                                image.coverage.continuous_from_founding != archive.continuous_))
                    return std::nullopt;
                archive.attached_tick_ = image.coverage.attached_tick;
                archive.continuous_ = image.coverage.continuous_from_founding;
                started = true;
                event_total += ref.events;
                gap_total += ref.gaps;
                archive.segments_.push_back(std::move(ref));
            }
            image.binding.world_kind = WorldKind::experimental;
            auto restored = Journal::restore(std::move(image));
            if (!restored) return std::nullopt;
            archive.journal_ = std::move(*restored);
            archive.baseline_ = archive.journal_.image();
            return archive;
        } catch (const std::exception&) {
            return std::nullopt;
        }
    }

    Journal& journal() noexcept { return journal_; }
    const Journal& journal() const noexcept { return journal_; }
    std::uint64_t segment_count() const noexcept { return segments_.size(); }
    std::string segment_bytes(std::uint64_t index) const {
        std::string bytes;
        if (index == 0 || index > segments_.size()) return {};
        disk_detail::read_file(directory_ + "/segments/" + segments_[index - 1].name, bytes);
        return bytes;
    }
    // Links the next sealed segment, then stops before replacing the manifest.
    // A later commit of the same delta adopts the file instead of rewriting it.
    bool commit(CommitStop stop = CommitStop::committed) {
        try {
            const auto state = journal_.image();
            if (state.binding.world_id != baseline_.binding.world_id && !baseline_.binding.world_id.empty())
                return false;
            if (!disk_detail::same_event_prefix(state.events, baseline_.events) ||
                !disk_detail::same_gap_prefix(state.gaps, baseline_.gaps))
                return false;
            if (disk_detail::same_snapshot(state, baseline_)) return true;
            const auto index = segments_.size() + 1;
            const auto name = segment_name(index);
            const auto bytes = disk_detail::encode_segment(index, baseline_.events.size() + 1, state,
                                                           baseline_.events.size(), baseline_.gaps.size());
            if (!disk_detail::publish_new(directory_ + "/segments", directory_ + "/segments/" + name, bytes))
                return false;
            if (stop == CommitStop::segment_linked) return true;
            auto listed = segments_;
            disk_detail::ListedSegment ref;
            ref.name = name;
            ref.crc = disk_detail::crc_hex(bytes);
            ref.events = state.events.size() - baseline_.events.size();
            ref.gaps = state.gaps.size() - baseline_.gaps.size();
            listed.push_back(ref);
            if (!disk_detail::replace_manifest(directory_, disk_detail::encode_manifest(state.binding, listed)))
                return false;
            segments_ = std::move(listed);
            baseline_ = state;
            return true;
        } catch (const std::exception&) {
            return false;
        }
    }

    DurableArchive(const DurableArchive&) = delete;
    DurableArchive& operator=(const DurableArchive&) = delete;
    DurableArchive(DurableArchive&&) = default;
    DurableArchive& operator=(DurableArchive&&) = default;

private:
    DurableArchive() = default;
    static std::string segment_name(std::uint64_t index) {
        std::ostringstream out;
        out << std::setw(8) << std::setfill('0') << index << ".pgob";
        return out.str();
    }
    static bool prepare_directory(const std::string& directory) {
        if (::mkdir(directory.c_str(), 0700) != 0 && errno != EEXIST) return false;
        if (::mkdir((directory + "/segments").c_str(), 0700) != 0 && errno != EEXIST) return false;
        std::string existing;
        if (disk_detail::read_file(directory + "/manifest.json", existing)) return false;
        return disk_detail::fsync_path(directory);
    }

    std::string directory_;
    Journal journal_{};
    Journal::Image baseline_{};
    std::vector<disk_detail::ListedSegment> segments_;
    std::uint64_t attached_tick_{};
    bool continuous_{};
};

} // namespace genesis::observatory
