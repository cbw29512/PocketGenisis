#include "../../observatory/biography_snapshot.hpp"
#include <filesystem>
#include <iostream>
#include <memory>
#include <stdexcept>
using namespace genesis;
namespace ia = storage::integrated_archive;
namespace id = storage::world_identity;
using observatory::ArchivedDeathView;
using observatory::DeathLocation;
struct Temp {
    std::string dir = "/tmp/pg-death-view-XXXXXX";
    Temp() {
        if (!::mkdtemp(dir.data())) throw std::runtime_error("mkdtemp failed");
    }
    ~Temp() {
        std::error_code ec;
        std::filesystem::remove_all(dir, ec);
    }
};
static void check(bool ok, const char* why) {
    if (!ok) throw std::runtime_error(why);
}
template<class Fn> static void reject(const Fn& fn, const char* why) {
    try { fn(); } catch (const std::exception&) { return; }
    throw std::runtime_error(why);
}
int main() {
    try {
        Temp dir;
        id::Uuid entropy{};
        entropy[0] = 42;
        const auto identity = id::make(entropy, 123, false);
        const auto manifest = storage::identity_manifest::encode(identity);
        auto sim = std::make_unique<integrated::Simulation>();
        check(sim->create(42), "admit world");
        for (unsigned i = 0; i < 120; ++i) check(sim->step(60), "advance");
        // Controlled archive fixture, not naturally evolved history.
        auto state = std::make_unique<integrated::State>(sim->state());
        auto& w = state->world;
        w.tick = 25 * ticks_per_year;
        w.archive_count = 65;
        w.next_citizen_id = 69;
        w.descendant_count = 1;
        for (std::size_t i = 0; i < w.archive_count; ++i) {
            Citizen c{};
            c.id = i + 3;
            c.parent1 = 1;
            c.parent2 = 2;
            c.birth_tick = 1;
            c.health = 0;
            c.thirst = 100;
            w.archive[i] = {c, 20 * ticks_per_year + 100, DeathCause::dehydration};
        }
        auto& child = w.descendants[0];
        child.id = 68;
        child.parent1 = 3;
        child.parent2 = 4;
        child.birth_tick = 20 * ticks_per_year;
        const auto empty = storage::DiskHistoryIndex::load(dir.dir, w.seed, 0, w.next_citizen_id);
        storage::identified_checkpoint::HostSlots slots(dir.dir, true);
        const auto initial = ia::encode(identity, *state, {}, empty, 1);
        slots.publish(0, initial);
        storage::HistorySegment pending{w.seed, 0, {w.archive.begin(), w.archive.begin() + 64}};
        storage::publish_segment(dir.dir, pending);
        {
            auto view = ArchivedDeathView::open(dir.dir, manifest);
            check(view.generation() == 1 && view.retired_count() == 0 &&
                  view.resident_count() == 65, "pending segment not committed");
            const auto d = view.find(3);
            check(d && d->location == DeathLocation::resident, "resident before retirement");
        }
        auto retired = ia::cycle_host(dir.dir, identity, 120, 60);
        auto view = ArchivedDeathView::open(dir.dir, manifest);
        check(view.generation() == 2 && view.tick() == w.tick &&
              view.retired_count() == 64 && view.resident_count() == 1,
              "committed retirement reflected without advancing tick");
        check(view.binding().world_id == observatory::uuid_text(identity.uuid), "preserve UUID");
        const auto first = view.find(3);
        const auto last = view.find(66);
        const auto resident = view.find(67);
        check(first && last && resident && first->location == DeathLocation::retired &&
              last->location == DeathLocation::retired &&
              resident->location == DeathLocation::resident, "both archive locations accessible");
        check(first->record.citizen.id == 3 && first->record.citizen.parent1 == 1 &&
              first->record.citizen.parent2 == 2 &&
              first->record.citizen.birth_tick == 1 &&
              first->record.death_tick == w.archive[0].death_tick &&
              first->record.cause == DeathCause::dehydration, "death evidence preserved by value");
        check(!view.find(68) && !view.find(69), "no fabricated death for living or unissued identity");
        const auto dead_bio = observatory::biography(view, 3);
        const auto live_bio = observatory::biography(view, 68);
        check(dead_bio && dead_bio->death_tick && live_bio && !live_bio->death_tick &&
              live_bio->citizen.parent1 == 3, "living and deceased biography evidence");
        const auto children = observatory::direct_children(view, 3);
        check(children.complete && children.ids == std::vector<std::uint64_t>{68},
              "retired parent retains living child link");
        const auto founders = observatory::direct_children(view, 1);
        check(founders.complete && founders.ids.size() == 65,
              "founder children include resident and retired deaths");
        check(observatory::direct_children(view, 3, 68).ids.empty(),
              "completed cursor does not duplicate children");
        const auto json = observatory::biography_json(view, 3);
        check(json && json->find("\"child_ids\":[\"68\"]") != std::string::npos &&
              json->find("\"evidence_source\":\"committed_archive\"") != std::string::npos &&
              json->find("\"history_incomplete\":true") != std::string::npos &&
              json->find("\"display_name\":null") != std::string::npos &&
              json->find("\"all_time\":false") != std::string::npos,
              "snapshot JSON preserves evidence and honest gaps");
        check(!observatory::biography_json(view, 69), "unissued biography unavailable");
        std::cout << "PASS biography snapshot: living child of retired parent, bounded genealogy, honest gaps\n";
        entropy[0] = 43;
        const auto foreign = storage::identity_manifest::encode(id::make(entropy, 123, false));
        reject([&]{ArchivedDeathView::open(dir.dir, foreign);}, "foreign UUID refused");
        reject([&]{ArchivedDeathView::open(dir.dir, {});}, "missing manifest refused");
        check(slots.read(0).bytes == initial && slots.read(1).bytes == retired.committed &&
              storage::read_file(storage::history_path(dir.dir, 0)).bytes ==
                  storage::encode_segment(pending), "source files unchanged by observer");
        std::filesystem::remove(storage::history_path(dir.dir, 0));
        reject([&]{ArchivedDeathView::open(dir.dir, manifest);}, "missing committed death segment refused");
        std::cout << "PASS archived death view: 64 retired, 1 resident, UUID and committed prefix verified\n";
        return 0;
    } catch (const std::exception& e) {
        std::cerr << "FAIL archived death view: " << e.what() << '\n';
        return 1;
    }
}
