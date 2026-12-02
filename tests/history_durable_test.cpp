#include "../core/lifecycle.hpp"
#include "../core/mortality.hpp"
#include "../observatory/durable.hpp"
#include "../observatory/export.hpp"
#include <fstream>
#include <iomanip>
#include <iostream>
#include <memory>
#include <sstream>
#include <stdexcept>
using namespace genesis;
using namespace genesis::observatory;

static void check(bool ok, const char* message) {
    if (!ok) throw std::runtime_error(message);
}

static WorldBinding bind(std::uint64_t seed) {
    return {"11111111-1111-4111-8111-111111111111", seed, "host-lab", WorldKind::experimental};
}

static std::unique_ptr<World> founded(std::uint64_t seed) {
    auto world = std::make_unique<World>();
    initialize(*world, seed);
    check(valid_population(*world), "initialized world");
    return world;
}

static std::string temp_dir() {
    std::string path = "/tmp/pgob-XXXXXX";
    if (!::mkdtemp(path.data())) throw std::runtime_error("temp directory");
    return path;
}

static std::string read_bytes(const std::string& path) {
    std::ifstream in(path, std::ios::binary);
    if (!in) throw std::runtime_error(path.c_str());
    return std::string(std::istreambuf_iterator<char>(in), {});
}

static std::size_t count_category(const Journal& journal, EventCategory category) {
    std::size_t count = 0;
    for (const auto& event : journal.events()) count += event.category == category;
    return count;
}

int main() {
    try {
        std::uint64_t live_seed = 0;
        std::uint64_t fatal_seed = 0;
        for (std::uint64_t seed = 1; seed < 8000 && (!live_seed || !fatal_seed); ++seed) {
            auto world = founded(seed);
            advance_clock(*world);
            deliver(*world, world->founders[0], world->founders[1]);
            if (!valid_population(*world)) continue;
            if (world->archive_count == 1 && world->archive[0].cause == DeathCause::childbirth) fatal_seed = seed;
            else if (world->descendant_count == 1 && world->archive_count == 0) live_seed = seed;
        }
        check(live_seed && fatal_seed, "engine did not produce both birth outcomes");

        {
            auto world = founded(live_seed);
            const auto food = world->tiles[0].food;
            const auto next_id = world->next_citizen_id;
            const auto dir = temp_dir();
            auto archive = DurableArchive::create(dir, bind(live_seed), *world);
            check(archive.has_value(), "create archive");
            check(world->tiles[0].food == food && world->next_citizen_id == next_id, "create does not touch the world");
            check(archive->segment_count() == 1, "founding segment");
            check(archive->journal().events().size() == 2, "two founders");
            check(archive->journal().pixels().at(1).display_name == "Aven #1", "name restored from segment");
            const auto sealed = archive->segment_bytes(1);
            check(sealed.find("pocketgenesis.history.segment.v1") != std::string::npos, "segment schema");
            check(sealed.find("all_time") == std::string::npos, "segment does not claim all-time");
            check(sealed.find("technology_level") == std::string::npos, "segment does not invent a level");
            check(archive->commit(), "unchanged commit");
            check(archive->segment_count() == 1 && archive->segment_bytes(1) == sealed, "unchanged commit writes nothing");
            check(!DurableArchive::create(dir, bind(live_seed), *world), "refuse a second archive on the same manifest");

            world->tick = 5;
            check(archive->journal().observe_population(*world), "observe a gap");
            check(archive->commit(CommitStop::segment_linked), "link segment before the manifest");
            const auto staged = read_bytes(dir + "/segments/00000002.pgob");
            check(staged.find("observation_interval") != std::string::npos, "staged gap");
            archive.reset();
            auto recovered = DurableArchive::open(dir);
            check(recovered.has_value(), "recover committed prefix");
            check(recovered->segment_count() == 1, "unlisted segment is not history");
            check(recovered->journal().cursor_tick() == 0 && recovered->journal().gaps().empty(), "cursor stays at the manifest");
            check(recovered->journal().observe_population(*world), "replay the interrupted observation");
            check(recovered->commit(), "adopt the matching uncommitted segment");
            check(recovered->segment_count() == 2, "manifest advanced");
            check(recovered->segment_bytes(1) == sealed, "sealed segment was not rewritten");
            check(recovered->segment_bytes(2) == staged, "retry reused the crashed segment bytes");
            check(recovered->journal().cursor_tick() == 5, "cursor resumed");
            recovered.reset();
            auto resumed = DurableArchive::open(dir);
            check(resumed.has_value() && resumed->journal().cursor_tick() == 5, "reopen resumes the cursor");
            check(resumed->journal().gaps().size() == 1 && resumed->journal().gaps()[0].code == "observation_interval",
                  "gap survived restart");
            const auto events = resumed->journal().events().size();
            check(resumed->journal().observe_population(*world), "idempotent reopen");
            check(resumed->commit() && resumed->segment_count() == 2 && resumed->journal().events().size() == events,
                  "duplicate observation does not append");
        }

        {
            auto world = founded(live_seed);
            const auto dir = temp_dir();
            auto archive = DurableArchive::create(dir, bind(live_seed), *world);
            check(archive.has_value(), "death archive");
            world->tick = 10;
            deliver(*world, world->founders[0], world->founders[1]);
            check(valid_population(*world) && world->descendant_count == 1, "live delivery");
            check(archive->journal().observe_population(*world), "observe birth");
            const auto id = world->descendants[0].id;
            check(archive->commit(), "commit birth");
            update_mortality(*world, NoRecoveryBonus{}, [&](const World&, const Citizen& citizen) noexcept {
                return citizen.id == id;
            });
            check(world->archive_count == 1 && world->descendant_count == 0, "engine archived the death");
            check(archive->journal().observe_population(*world), "observe death");
            check(archive->commit(), "commit death");
            const auto ordinal = archive->journal().pixels().at(id).death_event;
            const auto segments_after_death = archive->segment_count();
            const auto first = archive->segment_bytes(1);
            check(ordinal.has_value(), "death ordinal");
            archive.reset();
            auto restored = DurableArchive::open(dir);
            check(restored.has_value(), "reopen after death");
            const auto& pixel = restored->journal().pixels().at(id);
            check(pixel.survival == "deceased" && pixel.death_event == ordinal, "deceased pixel remains after restart");
            check(pixel.death_cause && *pixel.death_cause == static_cast<std::uint8_t>(DeathCause::old_age), "cause remains");
            check(count_category(restored->journal(), EventCategory::pixel_death) == 1, "one death record");
            check(restored->journal().consistent_with(*world), "restored journal matches the world");
            auto ranked = hall(restored->journal(), world.get(), nullptr);
            check(ranked.ok && !ranked.all_time, "hall still refuses all-time");
            bool longest = false;
            for (const auto& entry : ranked.entries) {
                longest = longest || (entry.category == "longest_completed_lifespan" && entry.pixel_id == id);
            }
            check(longest, "longest life cites the archived death");
            check(!ranked.unavailable.empty() && ranked.unavailable.front().category == "pixel_of_year",
                  "pixel of the year stays unscored");
            const auto before = restored->journal().events().size();
            check(restored->journal().observe_population(*world) && restored->commit(), "second commit after restart");
            check(restored->journal().events().size() == before && restored->segment_count() == segments_after_death,
                  "restart does not duplicate the death");
            std::vector<std::string> sealed_prefix;
            for (std::uint64_t index = 1; index <= restored->segment_count(); ++index)
                sealed_prefix.push_back(restored->segment_bytes(index));
            for (int step = 0; step < 6; ++step) {
                world->tick += 2;
                check(restored->journal().observe_population(*world), "rotate forward");
                check(restored->commit(), "seal the next segment");
            }
            check(restored->segment_count() == segments_after_death + 6, "rotation opened new segments");
            for (std::uint64_t index = 1; index <= sealed_prefix.size(); ++index)
                check(restored->segment_bytes(index) == sealed_prefix[index - 1], "rotation does not rewrite a sealed segment");
            restored.reset();
            auto rotated = DurableArchive::open(dir);
            check(rotated.has_value() && rotated->journal().pixels().at(id).survival == "deceased",
                  "deceased pixel remains after rotation and restart");
            check(rotated->journal().pixels().at(id).death_event == ordinal, "death ordinal is stable across rotation");
            for (std::uint64_t index = 1; index <= sealed_prefix.size(); ++index)
                check(rotated->segment_bytes(index) == sealed_prefix[index - 1], "reopen sees the original segment bytes");
            rotated.reset();
            restored = DurableArchive::open(dir);
            check(restored.has_value(), "resume after rotation");
            const auto next_index = restored->segment_count() + 1;
            std::ostringstream next_name;
            next_name << dir << "/segments/" << std::setw(8) << std::setfill('0') << next_index << ".pgob";
            {
                std::ofstream planted(next_name.str(), std::ios::binary);
                planted << "{not the next commit}";
            }
            world->tick += 2;
            check(restored->journal().observe_population(*world), "later observation");
            check(!restored->commit(), "foreign segment is not overwritten");
            check(read_bytes(next_name.str()) == "{not the next commit}", "foreign bytes kept");
            check(restored->segment_bytes(1) == first, "refusal keeps the sealed prefix");
            restored.reset();
            auto still = DurableArchive::open(dir);
            check(still.has_value() && still->journal().pixels().at(id).survival == "deceased",
                  "failed commit does not drop the deceased pixel");
            auto damaged = still->segment_bytes(1);
            check(!damaged.empty(), "segment readable");
            damaged.back() = damaged.back() == 'a' ? 'b' : 'a';
            {
                std::ofstream out(dir + "/segments/00000001.pgob", std::ios::binary | std::ios::trunc);
                out << damaged;
            }
            check(!DurableArchive::open(dir), "crc failure is not a silent skip");
            check(read_bytes(dir + "/segments/00000001.pgob") == damaged, "corrupt segment is not deleted");
        }

        {
            auto world = founded(fatal_seed);
            const auto dir = temp_dir();
            auto archive = DurableArchive::create(dir, bind(fatal_seed), *world);
            check(archive.has_value(), "fatal archive");
            advance_clock(*world);
            deliver(*world, world->founders[0], world->founders[1]);
            check(valid_population(*world), "fatal delivery");
            check(archive->journal().observe_population(*world) && archive->commit(), "commit fatal birth");
            check(count_category(archive->journal(), EventCategory::pixel_birth) == 0, "fatal birth is only a death");
            const auto id = archive->journal().events().back().subject_id;
            archive.reset();
            auto restored = DurableArchive::open(dir);
            check(restored.has_value(), "reopen fatal birth");
            const auto& pixel = restored->journal().pixels().at(id);
            check(pixel.survival == "deceased" && pixel.fatal_at_birth && !pixel.birth_event, "fatal identity remains");
            check(!pixel.history_incomplete, "seen fatal birth stays complete");
        }

        {
            auto world = founded(43);
            const auto dir = temp_dir();
            auto archive = DurableArchive::create(dir, bind(43), *world);
            check(archive.has_value(), "research archive");
            world->tick = 1;
            check(archive->journal().observe_population(*world), "research clock");
            discovery::State research;
            discovery::Event emitted{};
            for (int step = 0; step < 40 && emitted.kind == discovery::EventKind::none; ++step) {
                if (world->tick != archive->journal().cursor_tick())
                    check(archive->journal().observe_population(*world), "follow research tick");
                emitted = discovery::advance(*world, research, 1);
                if (emitted.kind == discovery::EventKind::none) advance_clock(*world);
            }
            check(emitted.kind != discovery::EventKind::none, "engine emitted a technology event");
            const auto attempts = research.attempts;
            check(archive->journal().record_technology(*world, emitted) && archive->commit(), "commit technology");
            check(research.attempts == attempts, "disk commit does not research");
            const auto segments = archive->segment_count();
            const auto recorded = archive->journal().events().size();
            archive.reset();
            auto restored = DurableArchive::open(dir);
            check(restored.has_value(), "reopen technology");
            check(restored->journal().record_technology(*world, emitted), "idempotent after restart");
            check(restored->journal().events().size() == recorded, "duplicate technology adds no event");
            check(restored->commit() && restored->segment_count() == segments, "duplicate technology adds no segment");
            auto encoded = to_json(restored->journal(), hall(restored->journal(), world.get(), &research));
            check(encoded.has_value(), "v1 export after recovery");
            check(encoded->find("\"schema_id\":\"pocketgenesis.history.v1\"") != std::string::npos, "v1 remains readable");
            check(encoded->find("\"all_time\":false") != std::string::npos, "all-time stays false");
            check(encoded->find("disk_backed_all_time_aggregation") != std::string::npos, "aggregation gap stays listed");
            check(encoded->find("external_retired_death_import") != std::string::npos, "pghs import stays listed");
            check(encoded->find("\"technology_level\"") == std::string::npos, "level still withheld");
        }

        std::cout << "PASS: durable history resumes, rejects duplicates, and keeps deceased Pixels\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "FAIL: " << error.what() << '\n';
        return 1;
    }
}
