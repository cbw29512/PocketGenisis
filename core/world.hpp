#if defined(PG_LAB_GENESIS_ORIGIN_EXPERIMENT) && (!defined(PG_DISPOSABLE_SCALE_PROBE) || defined(ARDUINO) || defined(ESP_PLATFORM) || defined(PG_ELECROW_GENESIS_TRIAL))
#error "Genesis origin experiment requires the disposable host layout"
#endif
#pragma once
#include "rng.hpp"
#ifdef PG_LAB_CAREER_TIME_EXPERIMENT
#if !defined(PG_DISPOSABLE_4096_PROBE) || !defined(PG_D1000_RESEARCH_PROBE) || defined(ARDUINO) || defined(ESP_PLATFORM) || defined(PG_ELECROW_GENESIS_TRIAL)
#error "Career work time requires the disposable full-engine host"
#endif
#include "career_work_time.hpp"
#endif
#include "season_calendar.hpp"
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
#include "military_inclination.hpp"
#include "military_service.hpp"
#include "clothing_policy.hpp"
#endif
#if defined(PG_LAB_PERSONALITY_PARENTHOOD_EXPERIMENT) && !defined(PG_LAB_PERSONALITY_DEVELOPMENT_EXPERIMENT)
#error "Parenthood personality requires the versioned personality state profile"
#endif
#if defined(PG_LAB_PERSONALITY_DEVELOPMENT_EXPERIMENT) && (!defined(PG_DISPOSABLE_SCALE_PROBE) || !defined(PG_LAB_PRIMITIVE_MORTALITY) || defined(ARDUINO) || defined(ESP_PLATFORM) || defined(PG_ELECROW_GENESIS_TRIAL))
#error "Personality development persistence requires the isolated full-engine host profile"
#endif
#if defined(PG_INHERITED_ENDURANCE_PROBE) || defined(PG_INHERITED_PERCEPTION_PROBE) || defined(PG_INHERITED_CONSTITUTION_PROBE) || defined(PG_INHERITED_STRENGTH_PROBE) || defined(PG_INHERITED_INTELLIGENCE_PROBE)
#include "inherited_capability.hpp"
#endif
#ifdef PG_SKILLS_PROBE
#include "skill_book.hpp"
#endif
#include <array>
#include <limits>

namespace genesis {
namespace founder_policy { struct Sanctuary; }
#ifdef PG_LAB_THERMAL_EXPERIMENT
namespace thermal { struct Context; }
#endif
inline constexpr std::uint16_t width = 100, height = 60;
inline constexpr std::uint64_t ticks_per_year = calendar::year_ticks; // 1 tick/real second
#ifdef PG_PHYSICAL_SURFACE_PROBE
enum class Surface : std::uint8_t { land,river,lake,ocean };
inline constexpr std::uint16_t physical_surface_rules_id=1;
#endif
// Stable numeric stream order is part of the versioned replay contract.
enum Stream : std::size_t { terrain, traits, environment, decisions, reproduction, research, health_events, immunity_traits, disease_events, parental_health_events, stream_count };
struct Tile {
    std::uint16_t food{}, wood{}, water{}, stone{};
#ifdef PG_PHYSICAL_SURFACE_PROBE
    Surface surface{Surface::land};
    std::uint16_t water_body_id{};
#endif
};
enum class Action : std::uint8_t { idle, move, eat, drink, care
#ifdef PG_FATIGUE_PROBE
    ,rest
#endif
#ifdef PG_PORTABLE_SUPPLIES_PROBE
    ,gather
#endif
#ifdef PG_BUILDING_UPKEEP_PROBE
    ,maintain,learn_maintenance
#endif
#ifdef PG_SKILLS_PROBE
    ,teach_skill,learn_skill
#endif
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    ,process_material,prospect
#endif
};
enum class Purpose : std::uint8_t { none, gatherer, builder, inventor };
enum class LifeStage : std::uint8_t { infant, child, adolescent, adult, elder };
enum class BirthOutcome : std::uint8_t { normal, complicated, fatal };
inline constexpr std::size_t disease_count=2;
struct DiseaseState {
    std::uint16_t illness{}, immunity{};
    std::uint8_t resistance{50};
};
#ifdef PG_RESOURCE_MEMORY_PROBE
// One remembered observed natural source per resource, zero = unknown.
// Tile index + 1 avoids a sentinel collision with tile zero.
struct ResourceMemory {std::uint16_t food{},water{};
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    // A real reported prey location can become stale. Separate from
    // ordinary vegetation memory; no global current-stock knowledge.
    std::uint16_t prey{};std::uint64_t prey_until{};
#endif
};
#endif
#ifdef PG_PORTABLE_SUPPLIES_PROBE
inline constexpr unsigned carried_food_capacity=2,carried_water_capacity=1;
struct PortableSupplies {
    std::uint64_t food_until{};
    std::uint8_t food{},water{};
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    // Historical source of the one carried portion, not current tile stock.
    std::uint16_t water_source_plus_one{};
    std::uint64_t water_source_burden{};
#endif
};
struct SupplyLedger {
    std::uint64_t gathered_food{},gathered_water{},consumed_food{},consumed_water{};
    std::uint64_t shared_food{},shared_water{},spoiled_food{};
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    // A subset of gathered_food, not a second inventory balance.
    std::uint64_t community_ration_food{};
#endif
#ifdef PG_LAB_EXTERNAL_SUPPLY_ACCOUNTING
    // Derived from the verified immutable archive, never serialized as independent stock.
    std::uint64_t external_dead_food{},external_dead_water{};
#endif
};
#endif
enum class Capability : std::uint8_t { endurance,perception,constitution,strength,intelligence,count };
struct Citizen {
    std::uint64_t id{};
    std::uint16_t x{}, y{};
    std::array<std::uint8_t, 6> personality{};
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    // Natal willingness predisposition, not consent or a military rank.
    std::uint8_t combat_inclination{};
    // Derived from actual failed recovery episodes; retained at death.
    std::uint8_t permanent_wound_points{};
    military::service::Book military_service{};
    clothing::Book garment{};
#endif
#ifdef PG_LAB_PERSONALITY_DEVELOPMENT_EXPERIMENT
    // Immutable natal predisposition; personality remains the active behavioral array.
    std::array<std::uint8_t, 6> birth_personality{};
    std::uint64_t personality_sequence{},personality_tick{};
#endif
#ifdef PG_INHERITED_ENDURANCE_PROBE
    std::uint8_t endurance{50};
#endif
#ifdef PG_INHERITED_PERCEPTION_PROBE
    std::uint8_t perception{50};
#endif
#ifdef PG_INHERITED_CONSTITUTION_PROBE
    std::uint8_t constitution{50};
#endif
#ifdef PG_INHERITED_STRENGTH_PROBE
    std::uint8_t strength{50};
#endif
#ifdef PG_INHERITED_INTELLIGENCE_PROBE
    std::uint8_t intelligence{50};
#endif
#ifdef PG_PARENTAL_DEVELOPMENT_PROBE
    // Permanent natural aptitude adjustment, separate from the 3d6 roll.
    std::array<std::int8_t,static_cast<unsigned>(Capability::count)> parental_aptitude{};
    std::uint16_t childhood_meals{};
#endif
#ifdef PG_DEPRIVATION_CLOCK_PROBE
    std::uint16_t food_exposure{},water_exposure{};
    std::uint8_t recovery_ticks{};
#endif
#ifdef PG_SKILLS_PROBE
    skills::Book skills{};
#endif
#ifdef PG_LAB_CAREER_TIME_EXPERIMENT
    career::work_time::Book career_time{};
#endif
    std::uint8_t hunger{}, thirst{};
#ifdef PG_RESOURCE_MEMORY_PROBE
    ResourceMemory remembered{};
#endif
#ifdef PG_PORTABLE_SUPPLIES_PROBE
    PortableSupplies carried{};
#endif
#ifdef PG_FATIGUE_PROBE
    std::uint8_t fatigue{}, rest_intent{};
#endif
#ifdef PG_REPRODUCTIVE_DRIVE_PROBE
    std::uint8_t reproductive_drive{};
#endif
#ifdef PG_LAB_FAMILY_WINDOW_EXPERIMENT
    // Absolute tick of the last actual initiation draw; follows the identity.
    std::uint64_t last_conception_tick{};
#endif
#ifdef PG_MORTAL_FARMING_PROBE
    // Observed plant/tend/harvest lessons; no inherited or global knowledge.
    std::uint8_t farming_lessons{};
#endif
#ifdef PG_BUILDING_UPKEEP_PROBE
    std::uint8_t maintenance_learned{};
#endif
#ifdef PG_ADVANCED_GEOLOGY_LAB_PROBE
    // Disposable industrial admission stamp follows the Citizen identity
    // through active-array compaction. No persistent codec or device use.
    std::uint64_t last_industrial_tick{};
#endif
    Action action{Action::idle};
    std::uint64_t parent1{}, parent2{}, birth_tick{};
#ifdef PG_LAB_GENESIS_ORIGIN_EXPERIMENT
    // Actual identity arrival tick remains birth_tick for legacy storage.
    // Nonzero cohort identity explicitly distinguishes Founder creation.
    std::uint64_t genesis_generation_id{};
    std::uint8_t initial_age_years{};
#endif
    std::uint64_t guardian_id{}, guardian_since_tick{};
    Purpose purpose{Purpose::none};
    std::uint8_t health{100}, lifespan_years{70};
    BirthOutcome birth_outcome{BirthOutcome::normal};
    std::array<DiseaseState,disease_count> diseases{};
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    // First contaminated drink in the current scheduled disease window.
    struct PendingWaterExposure {
        std::uint64_t tick{},burden{};
        std::uint16_t tile_plus_one{},water_before{};
        std::uint16_t prevention_faces{};
    } pending_water{};
#endif
};
using Founder = Citizen;
// Alternate capacities are only for isolated, disposable CPU benchmark builds.
// Do not link differently configured World definitions into one executable.
#ifdef PG_DISPOSABLE_SCALE_PROBE
#ifdef PG_DISPOSABLE_4096_PROBE
inline constexpr std::size_t descendant_capacity=4096;
inline constexpr std::size_t history_capacity=8192;
#else
inline constexpr std::size_t descendant_capacity=2048;
inline constexpr std::size_t history_capacity=4096;
#endif
#else
inline constexpr std::size_t descendant_capacity=254;
inline constexpr std::size_t history_capacity=512;
#endif
// The legacy identity index reserves its high bit for archived records.
static_assert(history_capacity<0x8000 && descendant_capacity<=history_capacity);
#if defined(PG_LAB_WILDLIFE_FATALITY_EXPERIMENT) && (!defined(PG_DISPOSABLE_4096_PROBE) || defined(ARDUINO) || defined(ESP_PLATFORM) || defined(PG_ELECROW_GENESIS_TRIAL))
#error "Wildlife fatality schema requires disposable host profile"
#endif
#if defined(PG_LAB_SHARED_HAZARD_EXPERIMENT) && !defined(PG_LAB_WILDLIFE_FATALITY_EXPERIMENT)
#error "Shared hazard schema requires the qualified wildlife host profile"
#endif
enum class DeathCause : std::uint8_t { starvation=1, dehydration=2, old_age=3, childbirth=4, disease=5, parental_childbirth=6
#ifdef PG_LAB_WILDLIFE_FATALITY_EXPERIMENT
    , wildlife=7
#endif
#ifdef PG_LAB_SHARED_HAZARD_EXPERIMENT
    , accident=8, violence=9, warfare=10, disaster=11
#endif
};
#ifdef PG_LAB_SHARED_HAZARD_EXPERIMENT
inline constexpr unsigned death_cause_count=11;
#elif defined(PG_LAB_WILDLIFE_FATALITY_EXPERIMENT)
inline constexpr unsigned death_cause_count=7;
#else
inline constexpr unsigned death_cause_count=6;
#endif
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
// Source-specific event identity is separate from the broad death cause.
// Nuclear warfare is a reserved history type, not an enabled mechanic.
enum class DeathEventKind : std::uint8_t { none,hazard,asteroid,nuclear_warfare,strategic_warfare };
inline constexpr const char* death_event_name(DeathEventKind kind) noexcept {
    switch(kind){
    case DeathEventKind::none:return "none";
    case DeathEventKind::hazard:return "hazard";
    case DeathEventKind::asteroid:return "asteroid";
    case DeathEventKind::nuclear_warfare:return "nuclear_warfare";
    case DeathEventKind::strategic_warfare:return "strategic_warfare";
    }
    return "invalid";
}
inline constexpr bool valid_death_event(DeathCause cause,DeathEventKind kind,
        std::uint64_t event) noexcept {
    switch(kind){
    case DeathEventKind::none:return !event;
    case DeathEventKind::hazard:return event&&unsigned(cause)>=7&&unsigned(cause)<=11;
    case DeathEventKind::asteroid:return event&&cause==DeathCause::disaster;
    case DeathEventKind::nuclear_warfare:
    case DeathEventKind::strategic_warfare:return event&&cause==DeathCause::warfare;
    }
    return false;
}
#endif
struct DeathRecord {
    Citizen citizen{};
    std::uint64_t death_tick{};
    DeathCause cause{DeathCause::old_age};
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    std::uint64_t event_id{};
    DeathEventKind event_kind{};
#endif
};
#ifdef PG_REALISTIC_GESTATION_PROBE
// 38 weeks (~266 days) from conception on a 43,200-tick biological year.
// Rounded to 31,500 ticks; no change to fertility, risk or random draws.
inline constexpr std::uint64_t gestation_ticks=31500;
#else
inline constexpr std::uint64_t gestation_ticks=16200;
#endif
inline Purpose choose_purpose(const Citizen& c) noexcept {
    // Fixed tie ordering makes assignment reproducible.
    if(c.personality[0]>=c.personality[1] && c.personality[0]>=c.personality[2])
        return Purpose::inventor;
    return c.personality[1]>=c.personality[2]?Purpose::builder:Purpose::gatherer;
}
inline constexpr unsigned genesis_initial_age=18,genesis_cohort_size=20;
inline bool founder_created([[maybe_unused]] const Citizen& c) noexcept {
#ifdef PG_LAB_GENESIS_ORIGIN_EXPERIMENT
    return c.genesis_generation_id!=0;
#else
    return false;
#endif
}
inline bool valid_origin([[maybe_unused]] const Citizen& c) noexcept {
#ifdef PG_LAB_GENESIS_ORIGIN_EXPERIMENT
    if(!founder_created(c))return c.initial_age_years==0&&
        (c.id<3||c.parent1!=1||c.parent2!=2);
    return c.id>=3&&c.parent1==1&&c.parent2==2&&
        c.genesis_generation_id>=3&&c.genesis_generation_id<=c.id&&
        c.id-c.genesis_generation_id<genesis_cohort_size&&
        c.initial_age_years==genesis_initial_age&&c.birth_outcome==BirthOutcome::normal;
#else
    return true;
#endif
}
inline bool valid_arrival(const Citizen& c,std::uint64_t tick) noexcept {
    return c.birth_tick<=tick&&(c.birth_tick!=0||founder_created(c));
}
// Exact age for historical longevity displays. Preserve the actual arrival
// tick for event chronology, and saturate only at the integer boundary.
inline std::uint64_t biological_age_ticks(const Citizen& c,std::uint64_t tick) noexcept {
    if(tick<c.birth_tick)return 0;
    const auto elapsed=tick-c.birth_tick;
#ifdef PG_LAB_GENESIS_ORIGIN_EXPERIMENT
    const auto offset=std::uint64_t(c.initial_age_years)*ticks_per_year;
    return elapsed>UINT64_MAX-offset?UINT64_MAX:elapsed+offset;
#else
    return elapsed;
#endif
}
inline std::uint64_t biological_age_years(const Citizen& c,std::uint64_t tick) noexcept {
    if(tick<c.birth_tick)return 0;
    const auto elapsed=(tick-c.birth_tick)/ticks_per_year;
#ifdef PG_LAB_GENESIS_ORIGIN_EXPERIMENT
    return elapsed+c.initial_age_years;
#else
    return elapsed;
#endif
}
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
inline bool valid_clothing(const Citizen& c,std::uint64_t observed) noexcept {
    const auto& b=c.garment;
    if(c.id<3)return !b.made&&!b.received&&!b.issued;
    if(b.made>c.career_time.ticks[career::work_time::index(10)])return false;
    if(!b.received)return !b.issued;
    return b.issued&&b.issued<=observed&&b.issued>=c.birth_tick&&
        b.received-1<=(b.issued-c.birth_tick)/ticks_per_year;
}
// Civilian and service credits share the adult lifetime action budget.
inline bool valid_military_service(const Citizen& c,std::uint64_t observed) noexcept {
    const auto& b=c.military_service;
    if(!military::service::valid(b,c.id,c.birth_tick,observed))return false;
    if(b.status==military::service::Status::never)return true;
    if(biological_age_years(c,b.first_enlisted)<18||
       (!military::service::empty(b.admission)&&
        (b.admission.chair==c.id||b.admission.inclination!=c.combat_inclination))||
       (b.prior_occupation&&!career::work_time::tracked(b.prior_occupation))||
       (b.last_action&&b.last_action==c.career_time.last_tick)||
       (b.status==military::service::Status::active&&c.career_time.retired_since))return false;
    auto total=b.training+b.duty;
    for(auto n:c.career_time.ticks){if(n>UINT64_MAX-total)return false;total+=n;}
    if(!total)return true;
    unsigned initial_age=0;
#ifdef PG_LAB_GENESIS_ORIGIN_EXPERIMENT
    initial_age=c.initial_age_years;
#endif
    const auto years=initial_age<18?18-initial_age:0;
    if(years&&ticks_per_year>(UINT64_MAX-c.birth_tick)/years)return false;
    const auto adult=c.birth_tick+std::uint64_t(years)*ticks_per_year;
    const auto first=adult?adult:1;
    const auto last=std::max(b.last_action,c.career_time.last_tick);
    return last>=first&&last<=observed&&total<=last-first+1;
}
inline bool civilian_work_available(const Citizen& c,std::uint64_t tick) noexcept {
    return c.military_service.status!=military::service::Status::active&&
        (!c.military_service.last_action||c.military_service.last_action<tick);
}
#endif
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
inline constexpr std::uint64_t tracking_base_ticks=100,tracking_max_ticks=105;
inline bool valid_tracking_memory(const Citizen& c,std::uint64_t observed) noexcept {
    const auto& m=c.remembered;
    return bool(m.prey)==bool(m.prey_until)&&m.prey<=std::size_t(width)*height&&
        (!m.prey||(c.id>=3&&m.prey_until>c.birth_tick&&
        (m.prey_until<=observed||m.prey_until-observed<=tracking_max_ticks)));
}
#endif
#ifdef PG_LAB_CAREER_TIME_EXPERIMENT
inline bool valid_career_time(const Citizen& c,std::uint64_t observed) noexcept {
    unsigned initial_age=0;
#ifdef PG_LAB_GENESIS_ORIGIN_EXPERIMENT
    initial_age=c.initial_age_years;
#endif
    return career::work_time::valid(c.career_time,c.id,c.birth_tick,initial_age,ticks_per_year,observed);
}
#endif
inline LifeStage life_stage(const Citizen& c,std::uint64_t tick) noexcept {
    if(c.id==1 || c.id==2) return LifeStage::adult;
    const auto age=biological_age_years(c,tick);
    if(age<2) return LifeStage::infant;
    if(age<12) return LifeStage::child;
    if(age<18) return LifeStage::adolescent;
    return age<55?LifeStage::adult:LifeStage::elder;
}
// Derive maturity from the authoritative birth tick; do not mutate potential.
inline unsigned maturity_quarters(const Citizen& c,std::uint64_t tick) noexcept {
    const auto stage=life_stage(c,tick);
    return stage==LifeStage::infant?1u:stage==LifeStage::child?2u:
           stage==LifeStage::adolescent?3u:4u;
}
inline unsigned developed_score(const Citizen& c,unsigned potential,std::uint64_t tick) noexcept {
#ifdef PG_RPG_MATURATION_PROBE
    return potential*maturity_quarters(c,tick)/4;
#else
    (void)c;(void)tick;return potential;
#endif
}
// Core birth potential is never changed by parenting or development.
inline unsigned adjusted_potential(const Citizen& c,unsigned raw,Capability kind) noexcept {
#ifdef PG_PARENTAL_DEVELOPMENT_PROBE
    int adjustment=c.parental_aptitude[static_cast<unsigned>(kind)];
    if(kind==Capability::endurance||kind==Capability::constitution)
        adjustment+=int(std::min(4u,unsigned(c.childhood_meals)/1024));
    return static_cast<unsigned>(std::clamp(int(raw)+adjustment,0,100));
#else
    (void)c;(void)kind;return raw;
#endif
}
// Age is derived, so no mutable age or loss of original stats is required.
inline unsigned capability_percent(const Citizen& c,std::uint64_t tick,Capability kind) noexcept {
#ifdef PG_RPG_AGING_PROBE
    if(c.id==1||c.id==2)return 100; // Immortal founders never age.
    const auto years=biological_age_years(c,tick);
    if(years>=55){
        const bool ancient=years>=70;
        if(kind==Capability::intelligence)return ancient?90:100;
        if(kind==Capability::perception)return ancient?65:85;
        return ancient?50:75;
    }
#else
    (void)kind;
#endif
#ifdef PG_RPG_MATURATION_PROBE
    return maturity_quarters(c,tick)*25;
#else
    (void)c;(void)tick;return 100;
#endif
}
inline unsigned effective_score(const Citizen& c,unsigned raw,std::uint64_t tick,Capability kind) noexcept {
    auto score=adjusted_potential(c,raw,kind)*capability_percent(c,tick,kind)/100;
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    // Failed recovery reduces physical capability without rewriting natal
    // attributes, personality or intelligence. No extra random draw.
    if(kind==Capability::endurance||kind==Capability::strength)
        score=score*(100u-std::min<unsigned>(99,c.permanent_wound_points))/100;
#endif
    return score;
}
struct Pregnancy {
    std::uint64_t parent1{}, parent2{}, due_tick{};
};
inline constexpr std::size_t pregnancy_capacity=(descendant_capacity+2)/2;
struct World {
#ifdef PG_ELECROW_GENESIS_TRIAL
    // User-provided construction avoids aggregate expansion of the 4096
    // living and 8192 history slots by the older Xtensa GCC frontend.
    // Member defaults and per-element constructors still initialize all state.
    __attribute__((noinline)) World() noexcept {}
#endif
    std::uint64_t seed{}, tick{};
    // Borrowed only during a movement transaction; never serialized.
    const founder_policy::Sanctuary* movement_sanctuary{};
#ifdef PG_LAB_THERMAL_EXPERIMENT
    const thermal::Context* thermal_context{};
#endif
#ifdef PG_PHYSICAL_SURFACE_PROBE
    std::uint8_t sea_level{};
    std::uint16_t surface_rules{};
    mutable std::array<std::uint16_t,std::size_t(width)*height> surface_queue{};
    mutable std::array<std::uint8_t,std::size_t(width)*height> surface_visited{};
#endif
    std::array<Rng, stream_count> streams{};
    std::array<Tile, width * height> tiles{};
    std::array<Founder, 2> founders{};
#ifdef PG_DISPOSABLE_SCALE_PROBE
    // Default-construct elements in place; avoid GCC 8 expanding huge brace
    // initializers into thousands of literal-loading instructions.
    std::array<Citizen, descendant_capacity> descendants;
#else
    std::array<Citizen, descendant_capacity> descendants{};
#endif
    std::size_t descendant_count{};
#ifdef PG_DISPOSABLE_SCALE_PROBE
    std::array<DeathRecord, history_capacity> archive;
#else
    std::array<DeathRecord, history_capacity> archive{};
#endif
    std::size_t archive_count{};
    std::uint64_t next_citizen_id{3}, lost_gestations{};
    std::array<Pregnancy,pregnancy_capacity> pregnancies{};
    std::size_t pregnancy_count{};
#ifdef PG_PORTABLE_SUPPLIES_PROBE
    SupplyLedger supplies{};
#endif
};
// Call only for explicit creation of a disposable world. Never on load failure.
inline void initialize(World& w, std::uint64_t seed) noexcept {
    w.seed = seed;
#ifdef PG_LAB_THERMAL_EXPERIMENT
    w.thermal_context=nullptr;
#endif
#ifdef PG_PHYSICAL_SURFACE_PROBE
    w.sea_level=0;
    w.surface_rules=0;
#endif
#ifdef PG_PORTABLE_SUPPLIES_PROBE
    w.supplies={};
#endif
    w.tick = 0;
    w.descendant_count=0;
    w.archive_count=0;
    for(auto& d:w.archive) d=DeathRecord{};
    w.next_citizen_id=3;
    w.pregnancies.fill(Pregnancy{});
    w.pregnancy_count=0;
    w.lost_gestations=0;
    for(auto& c:w.descendants) c=Citizen{};
    Rng root{seed};
    for (auto& s : w.streams) s.state = root.next();
    auto& map = w.streams[terrain];
    for (auto& t : w.tiles) {
        std::uint32_t v{};
        map.bounded(41, v); t.food = static_cast<std::uint16_t>(60 + v);
        map.bounded(41, v); t.wood = static_cast<std::uint16_t>(60 + v);
        map.bounded(41, v); t.water = static_cast<std::uint16_t>(60 + v);
        map.bounded(41, v); t.stone = static_cast<std::uint16_t>(20 + v);
#ifdef PG_PHYSICAL_SURFACE_PROBE
        t.surface=Surface::land;
        t.water_body_id=0;
#endif
    }
    for (std::size_t i = 0; i < w.founders.size(); ++i) {
        auto& f = w.founders[i];
        f = Founder{}; // Clear transient state on explicit disposable initialization.
        f.id = i + 1;
#ifdef PG_INHERITED_ENDURANCE_PROBE
        f.endurance=capability::founding_endurance(seed,f.id);
#endif
#ifdef PG_INHERITED_PERCEPTION_PROBE
        f.perception=capability::founding_score(seed,f.id,capability::perception_domain);
#endif
#ifdef PG_INHERITED_CONSTITUTION_PROBE
        f.constitution=capability::founding_score(seed,f.id,capability::constitution_domain);
#endif
#ifdef PG_INHERITED_STRENGTH_PROBE
        f.strength=capability::founding_score(seed,f.id,capability::strength_domain);
#endif
#ifdef PG_INHERITED_INTELLIGENCE_PROBE
        f.intelligence=capability::founding_score(seed,f.id,capability::intelligence_domain);
#endif
        f.x = static_cast<std::uint16_t>(width / 2 + i);
        f.y = height / 2;
        for (auto& trait : f.personality) {
            std::uint32_t v{};
            w.streams[traits].bounded(101, v);
            trait = static_cast<std::uint8_t>(v);
        }
        f.purpose=choose_purpose(f);
        for(auto& d:f.diseases) {
            std::uint32_t v{};w.streams[immunity_traits].bounded(101,v);
            d.resistance=static_cast<std::uint8_t>(v);
        }
    }
}
// Low-level clock primitive. Use step_world for complete simulation ticks.
inline bool advance_clock(World& w) noexcept {
    if (w.tick == std::numeric_limits<std::uint64_t>::max()) return false;
    ++w.tick;
    return true;
}
inline unsigned season(const World& w) noexcept {
    return calendar::global_season(w.tick);
}
} // namespace genesis
