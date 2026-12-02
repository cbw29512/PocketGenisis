#include "../observatory/history.hpp"
#include <fstream>
#include <iostream>
#include <sstream>
#include <stdexcept>
using namespace genesis;
using namespace genesis::observatory;

static void check(bool ok, const char* message) {
    if (!ok) throw std::runtime_error(message);
}

static std::string read_file(const char* path) {
    std::ifstream in(path);
    if (!in) throw std::runtime_error(path);
    std::ostringstream buffer;
    buffer << in.rdbuf();
    return buffer.str();
}

int main() {
    try {
        check(schema_version == 1, "schema version");
        check(std::string(schema_id) == "pocketgenesis.history.v1", "schema id");
        check(std::string(apocalypse_status) == "not_emitted_by_engine", "apocalypse status");
        check(apocalypse_blocker[0] != '\0' && pixel_of_year_blocker[0] != '\0', "blockers");
        check(!is_recordable_category("apocalypse"), "apocalypse is not a category");
        check(!is_recordable_category("story") && !is_recordable_category("score"), "no invented categories");
        check(!is_recordable_category("pixel_of_year"), "pixel of the year is not an event");
        const char* categories[] = {
            "founder_identity", "pixel_birth", "pixel_death", "technology", "construction", "catastrophe"};
        for (const char* name : categories) check(is_recordable_category(name), name);
        check(category_name(EventCategory::catastrophe) == std::string("catastrophe"), "category spelling");

        check(death_cause_name(DeathCause::starvation) == std::string("starvation"), "cause 1");
        check(death_cause_name(DeathCause::dehydration) == std::string("dehydration"), "cause 2");
        check(death_cause_name(DeathCause::old_age) == std::string("old_age"), "cause 3");
        check(death_cause_name(DeathCause::childbirth) == std::string("childbirth"), "cause 4");
        check(death_cause_name(DeathCause::disease) == std::string("disease"), "cause 5");
        check(death_cause_name(DeathCause::parental_childbirth) == std::string("parental_childbirth"), "cause 6");
        check(static_cast<unsigned>(DeathCause::starvation) == 1, "cause ordinal");
        check(static_cast<unsigned>(DeathCause::parental_childbirth) == 6, "last cause ordinal");
        check(purpose_name(Purpose::none) && purpose_name(Purpose::inventor), "purpose names");

        check(canonical_uuid("11111111-1111-4111-8111-111111111111"), "uuid");
        check(!canonical_uuid("11111111-1111-4111-8111-11111111111"), "short uuid");
        check(!canonical_uuid("11111111-1111-4111-8111-11111111111G"), "uppercase uuid");
        WorldBinding binding{"11111111-1111-4111-8111-111111111111", 43, "host-lab", WorldKind::experimental};
        check(valid_binding(binding), "experimental binding");
        binding.rules_label.clear();
        check(!valid_binding(binding), "empty rules label");
        binding.rules_label = "host\nlab";
        check(!valid_binding(binding), "control character");
        binding.rules_label = "host-lab";
        binding.world_id = "not-a-uuid";
        check(!valid_binding(binding), "bad world id");

        check(std::string(scope_continuous) == "continuous_from_founding", "continuous scope");
        check(std::string(scope_resident) == "resident_and_observed", "resident scope");
        check(engine_gaps.size() == 24, "gap count");
        const std::string audit = read_file("docs/HISTORY_TRACKING_AUDIT.md");
        const std::string contract = read_file("docs/HISTORICAL_EVENT_CONTRACT.md");
        const std::string schema = read_file("observatory/schema/history_v1.schema.json");
        const std::string checklist = read_file("docs/ENGINE_GAP_CHECKLIST.md");
        check(checklist.find("unavailable") != std::string::npos && checklist.find("implemented") != std::string::npos &&
                  checklist.find("integrated") != std::string::npos && checklist.find("verified") != std::string::npos,
              "gap status vocabulary");
        check(checklist.find("additive") != std::string::npos, "gaps flip through an additive contract");
        for (const char* gap : engine_gaps) {
            check(audit.find(gap) != std::string::npos, "audit omits a gap");
            check(contract.find(gap) != std::string::npos, "contract omits a gap");
            check(checklist.find(std::string("`") + gap + "` | unavailable |") != std::string::npos,
                  "a gap is not tracked as unavailable");
        }
        check(schema.find("\"pocketgenesis.history.v1\"") != std::string::npos, "schema id file");
        check(schema.find("\"not_emitted_by_engine\"") != std::string::npos, "schema apocalypse");
        check(schema.find("\"all_time\"") != std::string::npos && schema.find("\"const\": false") != std::string::npos,
              "schema refuses all-time");
        const auto category_at = schema.find("\"founder_identity\"");
        check(category_at != std::string::npos, "category enum");
        const auto category_end = schema.find(']', category_at);
        const auto category_enum = schema.substr(category_at, category_end - category_at);
        check(category_enum.find("apocalypse") == std::string::npos, "apocalypse is not an event category");
        check(category_enum.find("pixel_of_year") == std::string::npos, "pixel of the year is not an event");
        check(schema.find("pixel_of_year") == std::string::npos, "schema does not score pixel of the year");
        check(contract.find("pixel_of_year") != std::string::npos, "contract names the missing ranking");
        check(contract.find("Elecrow") != std::string::npos || audit.find("Elecrow") != std::string::npos, "authority");
        check(audit.find("does not change simulation mechanics") != std::string::npos, "audit boundary");
        HallResult hall;
        hall.all_time = false;
        hall.unavailable.push_back({"pixel_of_year", pixel_of_year_blocker});
        check(!hall.all_time && hall.unavailable.size() == 1, "hall view starts unavailable");
        std::cout << "PASS: historical contract v1 rejects invented categories and keeps engine gaps explicit\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "FAIL: " << error.what() << '\n';
        return 1;
    }
}
