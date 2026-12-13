#pragma once
#include "world.hpp"
#include "founder_policy.hpp"
#include "probability.hpp"
#include "technology_id.hpp"
#ifdef PG_LAB_SPARSE_RESEARCH_EXPERIMENT
#ifndef PG_LAB_WORD_KNOWLEDGE_EXPERIMENT
#error "Sparse research requires word knowledge and widened host IDs"
#endif
#include "sparse_annual_research.hpp"
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
#include "research_community_lifecycle.hpp"
#include "project_labor.hpp"
#include "career_equal_choice.hpp"
#include "land_movement.hpp"
#endif
#endif
#ifdef PG_LAB_WORD_KNOWLEDGE_EXPERIMENT
#if !defined(PG_D1000_RESEARCH_PROBE) || !defined(PG_DISPOSABLE_4096_PROBE) || defined(ARDUINO) || defined(ESP_PLATFORM) || defined(PG_ELECROW_GENESIS_TRIAL)
#error "Word knowledge requires the disposable mortal host profile"
#endif
#include "technology_knowledge_set.hpp"
#endif
#ifdef PG_D1000_RESEARCH_PROBE
#include "annual_research.hpp"
#include "career_role_registry.hpp"
#include <limits>
#ifdef PG_LAB_TECHNOLOGY_EVIDENCE
#include "research_event_evidence.hpp"
#endif
#endif
#include <algorithm>
#include <cstdlib>

namespace genesis::discovery {
enum Tech : TechId { fire,stone_tools,shelter,cooking,food_storage,
#ifdef PG_AGRICULTURE_PROBE
    farming,
#endif
#ifdef PG_IRRIGATION_PROBE
    irrigation,
#endif
#ifdef PG_LIVESTOCK_PROBE
    husbandry,
#endif
#ifdef PG_MANURE_PROBE
    soil_amendment,
#endif
#ifdef PG_FOOD_DRYING_PROBE
    heat_drying,
#endif
#ifdef PG_LAB_RECOVERY_RUNTIME_EXPERIMENT
    wound_care,
#endif
#ifdef PG_LAB_WATER_TREATMENT_EXPERIMENT
    water_boiling,
#endif
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    hide_processing,cordage,sewing,clothing,protective_armor,hafting,military_equipment,ore_recognition,oral_teaching,water_sources,waste_separation,food_identification,animal_tracking,cooperative_hunting,seasonal_observation,migration_routes,carrying,
#endif
    tech_count };
#ifdef PG_LAB_WORD_KNOWLEDGE_EXPERIMENT
using Mask=technology_knowledge::Set<tech_count>;
inline constexpr Mask tech_bit(Tech t) noexcept {return Mask::bit(unsigned(t));}
inline constexpr Mask knowledge_mask=Mask::registered();
inline constexpr std::size_t mask_wire_bytes=Mask::words*8;
#else
using Mask=std::uint16_t;
static_assert(tech_count<=16,"legacy technology mask capacity");
inline constexpr Mask tech_bit(Tech t) noexcept {
    return unsigned(t)<unsigned(tech_count)?static_cast<Mask>(1u<<unsigned(t)):0;
}
inline constexpr Mask knowledge_mask=static_cast<Mask>((1u<<tech_count)-1u);
inline constexpr std::size_t mask_wire_bytes=2;
#endif
inline constexpr bool valid_technology(Tech t) noexcept {return unsigned(t)<unsigned(tech_count);}
inline constexpr bool valid_knowledge(const Mask& known) noexcept {
    return !(known&static_cast<Mask>(~knowledge_mask));
}
struct Rule {
    const char* name;
    Mask prerequisites;
    unsigned wood,stone,food,chance;
};
inline constexpr std::array<Rule,tech_count> rules{{
    {"Fire",0,2,1,0,70},
    {"Stone tools",0,0,3,0,70},
    {"Basic shelter",tech_bit(stone_tools),4,2,0,50},
    {"Cooking",tech_bit(fire),1,0,2,50},
    {"Food storage",tech_bit(stone_tools),3,1,2,50}
#ifdef PG_AGRICULTURE_PROBE
    ,{"Farming",static_cast<Mask>(tech_bit(stone_tools)|tech_bit(food_storage)),2,1,4,35}
#endif
#ifdef PG_IRRIGATION_PROBE
    ,{"Irrigation",tech_bit(farming),3,2,2,30}
#endif
#ifdef PG_LIVESTOCK_PROBE
    ,{"Animal husbandry",tech_bit(farming),3,1,3,30}
#endif
#ifdef PG_MANURE_PROBE
    ,{"Soil amendment",static_cast<Mask>(tech_bit(farming)|tech_bit(husbandry)),1,1,2,40}
#endif
#ifdef PG_FOOD_DRYING_PROBE
    ,{"Heat-assisted drying",static_cast<Mask>(tech_bit(fire)|tech_bit(food_storage)),2,0,2,45}
#endif
#ifdef PG_LAB_RECOVERY_RUNTIME_EXPERIMENT
    ,{"Basic wound care",tech_bit(stone_tools),1,0,1,35}
#endif
#ifdef PG_LAB_WATER_TREATMENT_EXPERIMENT
    ,{"Water boiling",tech_bit(fire),1,1,0,35}
#endif
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    // Provisional existing simple-service research envelope; no balance claim.
    ,{"Hide processing",tech_bit(stone_tools),1,0,1,35}
    ,{"Cordage",tech_bit(stone_tools),1,0,1,35}
    ,{"Sewing",tech_bit(hide_processing)|tech_bit(cordage),1,0,1,35}
    ,{"Clothing",tech_bit(sewing),1,0,1,35}
    // Existing catalog capability; same provisional simple-service research
    // envelope. Discovery alone produces no finished protective asset.
    ,{"Protective armor",tech_bit(hide_processing)|tech_bit(sewing),1,0,1,35}
    // Append IDs, preserve previous technology identities and use the
    // existing provisional research envelope for fictional capabilities.
    ,{"Hafting",tech_bit(stone_tools)|tech_bit(cordage),1,0,1,35}
    ,{"Military equipment production",tech_bit(hafting),1,0,1,35}
    ,{"Ore recognition",tech_bit(stone_tools),1,0,1,35}
    ,{"Oral instruction",0,0,0,1,35}
    ,{"Water source recognition",0,0,0,1,35}
    ,{"Waste separation",tech_bit(water_sources),0,0,1,35}
    ,{"Edible food identification",0,0,0,1,35}
    ,{"Animal tracking",0,0,0,1,35}
    ,{"Cooperative hunting",tech_bit(animal_tracking)|tech_bit(oral_teaching),0,0,1,35}
    ,{"Seasonal observation",0,0,0,1,35}
    ,{"Seasonal migration",tech_bit(seasonal_observation)|tech_bit(water_sources),0,0,1,35}
    ,{"Carrying baskets and slings",tech_bit(cordage),1,0,1,35}
#endif
}};
inline constexpr unsigned work_required=30;
inline constexpr std::uint64_t normal_cadence=43200,probe_cadence=60,stall_limit=600;
struct Record {std::uint64_t tick{},founder{};};
struct Experiment {
    std::uint8_t owner{};
    TechId tech{};
    std::uint8_t work{};
    bool active{};
    std::uint64_t last_work_tick{};
#ifdef PG_D1000_RESEARCH_PROBE
    // Stable mortal id. Founder slots are not research owners.
    std::uint64_t researcher{};
    // Community that accepted this experiment. Annual eligibility is per
    // community and technology, so a second experiment cannot share it.
    std::uint16_t community{0xFFFF};
#endif
};
#ifdef PG_D1000_RESEARCH_PROBE
// One cooperating community, not one annual roll per citizen and not a
// world-wide unlock. Membership is the people who researched or were taught
// together. The table grows with admitted communities up to the active-world cap.
struct Community {
    std::uint64_t id{};
    // Distinct mortals who performed paid research work in this community
    // during the current simulation year. Year zero is stored as one.
    std::uint64_t contributors_year{},contributors{};
#ifdef PG_LAB_SPARSE_RESEARCH_EXPERIMENT
    SparseAnnualBook<tech_count> annual{};
#else
    std::array<genesis::annual_research::AnnualState,tech_count> annual{};
#endif
};
struct Holder {
    std::uint64_t id{};
    Mask known{};
    std::uint16_t community{0xFFFF};
    // Prevent one mortal from being counted twice after multiple projects.
    std::uint64_t contributed_year{};
};
inline constexpr std::uint16_t no_community=0xFFFF;
inline constexpr std::uint16_t contributor_policy_version=1;
#endif
struct State {
#ifdef PG_D1000_RESEARCH_PROBE
    std::array<Community,descendant_capacity> communities{};
    std::array<Holder,descendant_capacity> holders{};
    std::uint32_t community_count{},holder_count{};
    std::uint64_t next_community{1},seen_archive{};
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    community_lifecycle::Totals retired_communities{};
#endif
    Mask founder_archive{};
    std::uint64_t rediscoveries{},losses{},teachings{};
    std::uint64_t material_wood{},material_stone{},material_food{},abandoned_labor{};
    // One slot per living mortal. The cap is the population, not an invention limit.
    std::array<Experiment,descendant_capacity> experiments{};
    std::uint32_t experiment_count{};
    // Set by the caller for a citizen already assigned to construction this tick.
    std::uint64_t excluded_worker{};
#ifdef PG_LAB_SPARSE_RESEARCH_EXPERIMENT
    bool research_storage_fault{}; // transient fail-closed flag, never persisted
#endif
#endif
    // Founder masks stay addressable for construction and farming checks.
    // Mortal research does not write them: Watchers do not hold inventions.
    std::array<Mask,2> known{};
    std::array<Record,tech_count> first{};
    Experiment job{};
    std::uint64_t attempts{},successes{},failures{},abandoned{},last_opportunity{},last_teaching{};
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    std::uint16_t teaching_credit{};
    std::uint8_t teaching_interval{60};
#endif
};
#ifdef PG_D1000_RESEARCH_PROBE
// Only the real research/teaching transaction owner creates a record.
inline annual_research::AnnualState* reserve_annual(State& s,unsigned community,unsigned tech) noexcept {
    if(community>=s.community_count||tech>=tech_count)return nullptr;
#ifdef PG_LAB_SPARSE_RESEARCH_EXPERIMENT
    auto* record=s.communities[community].annual.ensure(tech);
    if(!record)s.research_storage_fault=true;
    return record;
#else
    return &s.communities[community].annual[tech];
#endif
}
inline void lose_annual_level(Community& community,unsigned tech) noexcept {
#ifdef PG_LAB_SPARSE_RESEARCH_EXPERIMENT
    if(auto* record=community.annual.find(tech))record->level=0;
#else
    community.annual[tech].level=0;
#endif
}
inline constexpr std::uint16_t founder_archive_version=1;
inline Mask first_discovery_archive(const State& s) noexcept {
    Mask archive{};
    for(unsigned k=0;k<tech_count;++k)
        if(s.first[k].founder)archive=static_cast<Mask>(archive|tech_bit(static_cast<Tech>(k)));
    return archive;
}
inline bool founder_archive_valid(const State& s) noexcept {
    return !(s.founder_archive&static_cast<Mask>(~knowledge_mask))&&
           s.founder_archive==first_discovery_archive(s);
}
#endif
enum class EventKind : std::uint8_t { none,started,failed,discovered,learned,taught,abandoned,rediscovered };
struct Event {EventKind kind{};TechId tech{};std::uint64_t founder{};};
inline bool available(const Citizen& c) noexcept {
    return c.health>=50&&c.hunger<12&&c.thirst<12&&c.action==Action::idle;
}
inline bool inside_sanctuary(const Citizen& c,
        const founder_policy::Sanctuary* sanctuary) noexcept {
    return sanctuary&&founder_policy::contains(*sanctuary,c.x,c.y);
}
// Count living working-age mortals outside Eden. Neither Founders nor
// minors nor deceased history can increase the population modifier.
// Called lazily only when resolving a paid experiment, once per tick.
inline std::uint32_t research_population(const World& w,
        const founder_policy::Sanctuary* sanctuary) noexcept {
    if(!sanctuary||!founder_policy::valid(*sanctuary))return 0;
    std::uint32_t count=0;
    for(std::size_t i=0;i<w.descendant_count;++i) {
        const auto& c=w.descendants[i];
        if(founder_policy::may_work(c,w.tick)&&!inside_sanctuary(c,sanctuary))++count;
    }
    return count;
}
// One global experiment used to stop every other discretionary task.
// Concurrent mortal experiments reserve only their own researcher.
inline bool economy_paused(const State& s,const World* world=nullptr,
                           const founder_policy::Sanctuary* sanctuary=nullptr) noexcept {
#ifdef PG_D1000_RESEARCH_PROBE
    (void)s;(void)world;(void)sanctuary;
    return false;
#else
    if(!s.job.active) return false;
    if(world&&sanctuary&&s.job.owner<world->founders.size()&&
       inside_sanctuary(world->founders[s.job.owner],sanctuary)) return false;
    return true;
#endif
}
inline bool eligible(Mask known,Tech tech) noexcept {
    if(!valid_technology(tech)||!valid_knowledge(known))return false;
    const auto& rule=rules[tech];
    return !(known&tech_bit(tech))&&(known&rule.prerequisites)==rule.prerequisites;
}
// Shared admission predicate for work reservation and actual material debit.
inline bool research_eligible(const State& s,unsigned owner,Tech tech,std::uint64_t tick) noexcept {
#ifdef PG_D1000_RESEARCH_PROBE
    // Founder indexes are not research owners. Mortal admission is separate.
    (void)s;(void)owner;(void)tech;(void)tick;
    return false;
#else
    (void)tick;
    return eligible(s.known[owner],tech);
#endif
}
inline bool affordable(const Tile& tile,const Rule& rule) noexcept {
    return tile.wood>=rule.wood&&tile.stone>=rule.stone&&tile.food>=rule.food;
}
inline unsigned chance(const Citizen& c,Tech tech,std::uint64_t tick=0) noexcept {
#ifdef PG_D1000_RESEARCH_PROBE
    // Founders have no biological aptitude or personality modifiers.
    if(c.id==1||c.id==2) return rules[tech].chance;
#endif
    // Centered traits add at most five percentage points either way.
    const int modifier=(int(c.personality[0])+int(c.personality[3])-100)/20;
    const auto baseline=static_cast<unsigned>(int(rules[tech].chance)+modifier);
#ifdef PG_INHERITED_INTELLIGENCE_PROBE
    // A completed, paid experiment can fail at any score. The reference
    // score preserves legacy odds; personality remains a separate effect.
    const auto percent=80u+(std::min(100u,effective_score(c,c.intelligence,tick,Capability::intelligence))*40u+50u)/100u;
    return std::clamp((baseline*percent+50u)/100u,1u,99u);
#else
    (void)tick;return baseline;
#endif
}
inline Tile& local(World& w,const Citizen& c) noexcept {
    return w.tiles[std::size_t(c.y)*width+c.x];
}
#ifdef PG_D1000_RESEARCH_PROBE
inline void add_sat(std::uint64_t& slot,std::uint64_t amount) noexcept {
    const auto limit=std::numeric_limits<std::uint64_t>::max();
    slot=amount>limit-slot?limit:slot+amount;
}
template<class WorldT>
inline auto find_mortal(WorldT& w,std::uint64_t id) noexcept -> decltype(&w.descendants[0]) {
    if(!founder_policy::is_mortal(id)||w.descendant_count>w.descendants.size()) return nullptr;
    std::size_t lo=0,hi=w.descendant_count;
    while(lo<hi) {
        const auto mid=lo+(hi-lo)/2;
        if(w.descendants[mid].id<id) lo=mid+1;
        else hi=mid;
    }
    return lo<w.descendant_count&&w.descendants[lo].id==id?&w.descendants[lo]:nullptr;
}
// Insertion point. Callers must compare the id before treating it as a hit.
inline std::uint32_t holder_index(const State& s,std::uint64_t id) noexcept {
    std::uint32_t lo=0,hi=s.holder_count;
    while(lo<hi) {
        const auto mid=lo+(hi-lo)/2;
        if(s.holders[mid].id<id) lo=mid+1;
        else hi=mid;
    }
    return lo;
}
inline const Holder* holder_at(const State& s,std::uint64_t id) noexcept {
    const auto at=holder_index(s,id);
    return at<s.holder_count&&s.holders[at].id==id?&s.holders[at]:nullptr;
}
inline Holder* insert_holder(State& s,std::uint64_t id) noexcept {
    const auto at=holder_index(s,id);
    if(at<s.holder_count&&s.holders[at].id==id) return &s.holders[at];
    if(s.holder_count>=descendant_capacity) return nullptr;
    for(std::uint32_t i=s.holder_count;i>at;--i) s.holders[i]=s.holders[i-1];
    s.holders[at]=Holder{};
    s.holders[at].id=id;
    ++s.holder_count;
    return &s.holders[at];
}
inline std::uint16_t community_on_tile(const World& w,const State& s,const Citizen& c) noexcept {
    std::uint16_t best=no_community;
    for(std::uint32_t i=0;i<s.holder_count;++i) {
        if(s.holders[i].id==c.id||s.holders[i].community==no_community) continue;
        const auto* other=find_mortal(w,s.holders[i].id);
        if(!other||other->x!=c.x||other->y!=c.y) continue;
        if(best==no_community||s.holders[i].community<best) best=s.holders[i].community;
    }
    return best;
}
// A person with no community joins the co-located one, or opens one.
// False means the lab cap has no room for another community or holder.
inline bool ensure_community(const World& w,State& s,Holder& holder,const Citizen& c) noexcept {
    if(holder.community!=no_community) return true;
    auto joined=community_on_tile(w,s,c);
    if(joined==no_community) {
        if(s.community_count>=descendant_capacity||s.next_community==0) return false;
        auto& community=s.communities[s.community_count];
        community=Community{};
        community.id=s.next_community++;
        joined=static_cast<std::uint16_t>(s.community_count++);
    }
    holder.community=joined;
    return true;
}
// Count unique researchers who actually completed paid work, not all residents.
// The +1 year encoding reserves zero as the uninitialized sentinel.
inline void mark_contributor(State& s,Holder& holder,std::uint64_t tick) noexcept {
    if(holder.community==no_community||holder.community>=s.community_count) return;
    const auto year=tick/normal_cadence+1;
    auto& community=s.communities[holder.community];
    if(community.contributors_year!=year) {
        community.contributors_year=year;
        community.contributors=0;
    }
    if(holder.contributed_year==year) return;
    holder.contributed_year=year;
    add_sat(community.contributors,1);
}
// A mortal uses a technology they hold, or one their own community retains.
// Another community's knowledge does not travel with them. Watchers are not holders.
inline bool actor_knows(const State& s,const Citizen& c,Tech tech) noexcept {
    if(!valid_technology(tech)||!founder_policy::is_mortal(c.id)||s.holder_count>s.holders.size()||s.community_count>s.communities.size()) return false;
    const auto* holder=holder_at(s,c.id);
    if(!holder) return false;
    const auto bit=tech_bit(tech);
    if(holder->known&bit) return true;
    const auto community=holder->community;
    return community!=no_community&&community<s.community_count&&
        s.communities[community].annual[tech].level>=1;
}
inline bool mortal_eligible(const State& s,const Holder* holder,Tech tech,std::uint64_t tick) noexcept {
    if(!valid_technology(tech)||s.community_count>s.communities.size()||
       (holder&&holder->community!=no_community&&holder->community>=s.community_count))return false;
    const Mask known=holder?holder->known:0;
    if(!valid_knowledge(known))return false;
    if((known&rules[tech].prerequisites)!=rules[tech].prerequisites) return false;
    if(!holder||holder->community==no_community) return true;
    const auto& annual=s.communities[holder->community].annual[tech];
    return (!annual.checked||annual.last_year<tick/normal_cadence)&&annual.level<5;
}
#ifdef PG_LAB_TECHNOLOGY_EVIDENCE
inline std::uint64_t evidence_community(const State& s,std::uint16_t index) noexcept {
    return index<s.community_count?s.communities[index].id:0;
}
#endif
inline void mirror_experiment(State& s) noexcept {
    if(s.experiment_count) s.job=s.experiments[0];
    else s.job={};
}
// Tests and the previous single slot write `job` directly. Adopt it once.
inline void adopt_experiment(State& s) noexcept {
    if(s.experiment_count||!s.job.active) return;
    s.experiments[0]=s.job;
    s.experiments[0].community=no_community;
    if(const auto* holder=holder_at(s,s.job.researcher))
        if(holder->community!=no_community) s.experiments[0].community=holder->community;
    s.experiment_count=1;
}
inline bool is_researcher(const State& s,std::uint64_t id) noexcept {
    if(!id) return false;
    for(std::uint32_t i=0;i<s.experiment_count;++i)
        if(s.experiments[i].active&&s.experiments[i].researcher==id) return true;
    return s.experiment_count==0&&s.job.active&&s.job.researcher==id;
}
inline bool community_tech_open(const State& s,std::uint16_t community,Tech tech) noexcept {
    if(community==no_community) return true;
    const auto kind=static_cast<TechId>(tech);
    for(std::uint32_t i=0;i<s.experiment_count;++i) {
        const auto& e=s.experiments[i];
        if(e.active&&e.community==community&&e.tech==kind) return false;
    }
    return true;
}
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
inline constexpr unsigned demand_version=1;
// One read-only topic list serves both a real research career offer and
// eventual admission. Prerequisites remain personal; annual and active
// vacancies are community-owned; resources are the worker's current tile.
struct ResearchOptions {
    std::array<career::LocalWorkOffer,tech_count> topics{};
    unsigned count{};
};
inline ResearchOptions research_options(const World& w,const State& s,const Citizen& c,
                                        std::uint64_t tick) noexcept {
    ResearchOptions result{};
    if(c.x>=width||c.y>=height||!land_walkable(w,c.x,c.y)||
       s.experiment_count>=descendant_capacity||s.research_storage_fault)return result;
    const auto* holder=holder_at(s,c.id);
    const auto community=holder&&holder->community!=no_community?holder->community:community_on_tile(w,s,c);
    if(community!=no_community&&community>=s.community_count)return result;
    const auto& stock=w.tiles[std::size_t(c.y)*width+c.x];
    for(unsigned k=0;k<tech_count;++k){
        const auto tech=static_cast<Tech>(k);
        if(!mortal_eligible(s,holder,tech,tick)||!affordable(stock,rules[k])||
           !community_tech_open(s,community,tech))continue;
        if(community!=no_community){
            const auto& annual=s.communities[community].annual[tech];
            if(annual.level>=5||(annual.checked&&annual.last_year>=tick/normal_cadence))continue;
        }
        result.topics[k]={career::scale,50,100,true};++result.count;
    }
    return result;
}
inline unsigned new_research_pressure(const World& w,const State& s,const Citizen& c,
        std::uint64_t cadence,const founder_policy::Sanctuary* sanctuary) noexcept {
    if(!cadence||w.tick==UINT64_MAX||s.last_opportunity>w.tick+1||
       w.tick+1-s.last_opportunity<cadence||!founder_policy::may_work(c,w.tick)||
       !available(c)||inside_sanctuary(c,sanctuary)||is_researcher(s,c.id)||
       c.id==s.excluded_worker)return 0;
    const auto options=research_options(w,s,c,w.tick+1);
    return career::shortage_bps(options.count,0);
}
inline unsigned select_topic(const ResearchOptions& options,const World& w,const Citizen& c,
        std::uint64_t tick) noexcept {
    if(!options.count)return tech_count;
    // Use the existing exact catalog-sized D100 selector with equal
    // weights. This is a Pixel's choice of subject, not the D1000 success
    // roll; no arbitrary Dn and no automatic discovery.
    return career::choose_local_work(options.topics,w.seed,c.id,tick,
                                     UINT64_C(0x5245534541524348));
}
#endif
inline void erase_experiment(State& s,std::uint32_t index) noexcept {
    s.experiments[index]=s.experiments[s.experiment_count-1];
    s.experiments[s.experiment_count-1]={};
    --s.experiment_count;
}
inline unsigned active_experiments(const State& s) noexcept {
    return s.experiment_count?s.experiment_count:unsigned(s.job.active);
}
inline bool world_holds(const State& s,Tech tech) noexcept {
    const auto bit=tech_bit(tech);
    for(std::uint32_t i=0;i<s.holder_count;++i) if(s.holders[i].known&bit) return true;
    return false;
}
// Drop holders who are no longer alive. Knowledge nobody still holds is lost.
// Called when the archive grows or the active researcher is already gone.
inline bool reconcile_holders(World& w,State& s) noexcept {
    bool missing=false;
    for(std::uint32_t i=0;i<s.experiment_count&&!missing;++i)
        missing=find_mortal(w,s.experiments[i].researcher)==nullptr;
    if(!missing&&s.experiment_count==0&&s.job.active)
        missing=find_mortal(w,s.job.researcher)==nullptr;
    const bool dirty=s.seen_archive!=w.archive_count||missing;
    if(!dirty) return false;
    Mask lost{};Mask surviving{};
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    // Validate references before compaction, then accumulate each surviving
    // community's knowledge exactly once. Scratch is bounded by live capacity.
    if(s.holder_count>s.holders.size()||s.community_count>s.communities.size()){
        s.research_storage_fault=true;return false;
    }
    for(std::uint32_t i=0;i<s.holder_count;++i){
        const auto& h=s.holders[i];
        if(h.community!=no_community&&h.community>=s.community_count){
            s.research_storage_fault=true;return false;
        }
    }
    std::array<Mask,descendant_capacity> retained{};
#endif
    std::uint32_t write=0;
    for(std::uint32_t i=0;i<s.holder_count;++i) {
        if(find_mortal(w,s.holders[i].id)) {
            if(write!=i) s.holders[write]=s.holders[i];
            surviving=static_cast<Mask>(surviving|s.holders[write].known);
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
            const auto& h=s.holders[write];
            if(h.community!=no_community)retained[h.community]|=h.known;
#endif
            ++write;
        } else lost=static_cast<Mask>(lost|s.holders[i].known);
    }
    #ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    // Dead holder IDs must not survive in unused resident slots.
    for(auto i=write;i<s.holder_count;++i)s.holders[i]={};
#endif
    s.holder_count=write;
    for(unsigned k=0;k<tech_count;++k) {
        const auto bit=tech_bit(static_cast<Tech>(k));
        if(!(lost&bit)) continue;
        const bool held=bool(surviving&bit);
        if(!held) ++s.losses;
        for(std::uint32_t c=0;c<s.community_count;++c) {
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
            if(retained[c]&bit)continue;
#else
            if(held) {
                bool still=false;
                for(std::uint32_t i=0;i<s.holder_count;++i)
                    if(s.holders[i].community==c&&(s.holders[i].known&bit)) { still=true;break; }
                if(still) continue;
            }
#endif
            lose_annual_level(s.communities[c],k);
        }
    }
    bool abandoned=false;
    adopt_experiment(s);
    for(std::uint32_t i=0;i<s.experiment_count;) {
        if(find_mortal(w,s.experiments[i].researcher)) { ++i; continue; }
#ifdef PG_LAB_TECHNOLOGY_EVIDENCE
        const auto& dropped=s.experiments[i];
        observe_research({w.tick,dropped.researcher,evidence_community(s,dropped.community),
                          EventKind::abandoned,dropped.tech,dropped.work});
#endif
        add_sat(s.abandoned_labor,s.experiments[i].work);
        erase_experiment(s,i);
        ++s.abandoned;abandoned=true;
    }
    s.seen_archive=w.archive_count;
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    if(!community_lifecycle::compact(s,w.tick/normal_cadence+1,no_community))
        s.research_storage_fault=true;
#endif
    return abandoned;
}
inline bool records_valid(const World& w,const State& s) noexcept {
#ifdef PG_LAB_SPARSE_RESEARCH_EXPERIMENT
    if(s.research_storage_fault)return false;
#endif
    if(s.holder_count>descendant_capacity||s.community_count>descendant_capacity) return false;
    if(s.experiment_count>descendant_capacity) return false;
    if(s.experiment_count==0) {
        if(s.job.active) {
            if(!founder_policy::is_mortal(s.job.researcher)||!find_mortal(w,s.job.researcher)) return false;
        } else if(s.job.researcher) return false;
    }
    for(std::uint32_t i=0;i<s.experiment_count;++i) {
        const auto& e=s.experiments[i];
        if(!e.active||e.tech>=tech_count||e.work>work_required||!founder_policy::is_mortal(e.researcher)||
           !find_mortal(w,e.researcher)) return false;
        if(e.community!=no_community) {
            if(e.community>=s.community_count) return false;
#ifdef PG_LAB_SPARSE_RESEARCH_EXPERIMENT
            if(!s.communities[e.community].annual.find(e.tech))return false;
#endif
            const auto* holder=holder_at(s,e.researcher);
            if(!holder||holder->community!=e.community) return false;
        }
        for(std::uint32_t j=0;j<i;++j) {
            if(s.experiments[j].researcher==e.researcher) return false;
            if(e.community!=no_community&&s.experiments[j].community==e.community&&
               s.experiments[j].tech==e.tech) return false;
        }
    }
    const auto current_contributor_year=w.tick/normal_cadence+1;
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    const auto& retired=s.retired_communities;
    const auto issued=s.next_community?s.next_community-1:UINT64_MAX;
    if(!community_lifecycle::valid(retired,current_contributor_year)||
       retired.communities>issued||issued-retired.communities!=s.community_count||
       retired.attempts>s.attempts)return false;
    std::array<bool,descendant_capacity> occupied{};
    // Retired archive batches are on disk, not resident capacity. Each
    // issued mortal identity can contribute to at most one community in
    // the current year under the existing permanent-holder assignment.
    if(w.next_citizen_id<3)return false;
    const auto lifetime_mortals=w.next_citizen_id-3;
    auto available_contributors=lifetime_mortals;
    if(retired.contributors_year==current_contributor_year){
        if(retired.contributors>available_contributors)return false;
        available_contributors-=retired.contributors;
    }
#endif
    std::uint64_t previous=0;
    for(std::uint32_t i=0;i<s.holder_count;++i) {
        const auto& holder=s.holders[i];
        if(!founder_policy::is_mortal(holder.id)||holder.id<=previous) return false;
        if(!valid_knowledge(holder.known)) return false;
        if(holder.community==no_community) {
            if(holder.known||holder.contributed_year) return false;
        } else if(holder.community>=s.community_count) return false;
        if(holder.contributed_year>current_contributor_year||
           (holder.contributed_year&&
            s.communities[holder.community].contributors_year<holder.contributed_year)) return false;
        previous=holder.id;
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
        if(holder.community!=no_community)occupied[holder.community]=true;
#endif
    }
    for(std::uint32_t c=0;c<s.community_count;++c) {
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
        if(!occupied[c])return false;
#endif
        const auto& community=s.communities[c];
        if(!community.id||(c&&community.id<=s.communities[c-1].id)||
           community.contributors_year>current_contributor_year||
           (community.contributors_year==0)!=(community.contributors==0)) return false;
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
        if(community.contributors>lifetime_mortals)return false;
        if(community.contributors_year==current_contributor_year){
            if(community.contributors>available_contributors)return false;
            available_contributors-=community.contributors;
        }
#else
        if(community.contributors>descendant_capacity+history_capacity)return false;
#endif
#ifdef PG_LAB_SPARSE_RESEARCH_EXPERIMENT
        if(!community.annual.valid())return false;
#endif
        for(const auto& tech:community.annual) {
            if(tech.level>5||tech.historical_max>5||tech.level>tech.historical_max) return false;
            if(!genesis::annual_research::exposure_valid(tech.configured_ppm,tech.attempts)||
               !genesis::annual_research::exposure_valid(tech.effective_ppm,tech.attempts)||
               tech.failures>tech.attempts||tech.advances!=tech.attempts-tech.failures) return false;
        }
    }
    return true;
}
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
inline constexpr unsigned teaching_work_version=1,base_teaching_interval=60;
inline bool teaching_due(const State& s,std::uint64_t tick) noexcept {
    return s.teaching_interval>=57&&s.teaching_interval<=60&&s.teaching_credit<probability::full&&
           tick>=s.last_teaching&&tick-s.last_teaching>=s.teaching_interval;
}
inline unsigned teaching_level(const State& s,const Citizen& c,std::uint64_t tick) noexcept {
    if(!career::work_time::can_credit(c.career_time,unsigned(career::registry::Role::teacher),tick))return 0;
    const auto* h=holder_at(s,c.id);
    if(!h||!(h->known&tech_bit(oral_teaching))||h->community>=s.community_count)return 0;
    const auto level=s.communities[h->community].annual[oral_teaching].level;
    return level<=5?level:0;
}
inline void mark_teaching_opportunity(State& s,std::uint64_t tick) noexcept {
    s.last_teaching=tick;s.teaching_interval=base_teaching_interval;
}
inline unsigned new_teaching_pressure(const World& w,const State& s,const Citizen& teacher,
                const founder_policy::Sanctuary* sanctuary) noexcept {
    if(w.tick==UINT64_MAX||s.teachings==UINT64_MAX||!teaching_due(s,w.tick+1)||!teaching_level(s,teacher,w.tick+1)||
       !founder_policy::may_work(teacher,w.tick)||!available(teacher)||is_researcher(s,teacher.id)||
       inside_sanctuary(teacher,sanctuary)||!land_walkable(w,teacher.x,teacher.y))return 0;
    const auto* source=holder_at(s,teacher.id);
    for(std::size_t i=0;i<w.descendant_count;++i){
        const auto& learner=w.descendants[i];
        if(learner.id==teacher.id||learner.x!=teacher.x||learner.y!=teacher.y||
           !founder_policy::may_work(learner,w.tick)||!available(learner)||is_researcher(s,learner.id)||
           !civilian_work_available(learner,w.tick+1)||inside_sanctuary(learner,sanctuary))continue;
        const auto* held=holder_at(s,learner.id);
        const Mask known=held?held->known:0;
        for(unsigned k=0;k<tech_count;++k)
            if((source->known&tech_bit(static_cast<Tech>(k)))&&eligible(known,static_cast<Tech>(k)))
                return career::scale;
    }
    return 0;
}
#endif
inline Event teach(World& w,State& s,
                   const founder_policy::Sanctuary* sanctuary=nullptr) noexcept {
    // One local Founder-archive teaching opportunity precedes mortal-to-mortal
    // teaching. The archive is not a holder and grants no global unlock.
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    if(s.teachings==UINT64_MAX||!teaching_due(s,w.tick))return {};
    const auto wait=[&]() noexcept {mark_teaching_opportunity(s,w.tick);};
#else
    if(w.tick-s.last_teaching<60) return {};
    const auto wait=[&]() noexcept {s.last_teaching=w.tick;};
#endif
#ifdef PG_GARDEN_SANCTUARY_PROBE
    for(std::size_t i=0;i<w.descendant_count;++i) {
        const auto& learner_c=w.descendants[i];
        if(!founder_policy::may_work(learner_c,w.tick)||!available(learner_c)||
           inside_sanctuary(learner_c,sanctuary)||is_researcher(s,learner_c.id)
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
           ||project_labor::blocked(w,learner_c.id)||project_labor::prefers(w,learner_c.id,false)
#endif
           )continue;
        // Select an actual nearby archive custodian, not a fixed Founder ID.
        // Stable lowest ID breaks ties; the original contact admission is unchanged.
        std::uint64_t teacher_id=0;
        for(const auto& founder:w.founders) {
            const int distance=std::abs(int(learner_c.x)-int(founder.x))+
                               std::abs(int(learner_c.y)-int(founder.y));
            if(founder_policy::is_founder(founder.id)&&distance<=1&&
               (!teacher_id||founder.id<teacher_id))teacher_id=founder.id;
        }
        if(!teacher_id)continue;
        const auto* prior=holder_at(s,learner_c.id);
        const Mask known=prior?prior->known:0;
        for(unsigned k=0;k<tech_count;++k) {
            const auto tech=static_cast<Tech>(k);
            const auto bit=tech_bit(tech);
            if(!(s.founder_archive&bit)||!eligible(known,tech)||
               actor_knows(s,learner_c,tech))continue;
            auto* learner=insert_holder(s,learner_c.id);
            if(!learner||!ensure_community(w,s,*learner,learner_c))continue;
            learner=&s.holders[holder_index(s,learner_c.id)];
            if(learner->community==no_community||learner->community>=s.community_count)continue;
            auto* reserved=reserve_annual(s,learner->community,k);
            if(!reserved)return {};
            auto& annual=*reserved;
            if(annual.level>=1)continue;
            annual.level=1;
            if(annual.historical_max<1)annual.historical_max=1;
            learner->known=static_cast<Mask>(learner->known|bit);
            wait();++s.teachings;
#ifdef PG_LAB_TECHNOLOGY_EVIDENCE
            ResearchReceipt receipt{};
            receipt.tick=w.tick;receipt.actor=learner_c.id;
            receipt.community=evidence_community(s,learner->community);
            receipt.kind=EventKind::taught;receipt.tech=static_cast<TechId>(k);
            receipt.teacher_id=teacher_id;
            observe_research(receipt);
#endif
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
            project_labor::used(w,learner_c.id);
#endif
            return {EventKind::taught,static_cast<TechId>(k),learner_c.id};
        }
    }
#endif
    if(w.descendant_count<2) {wait();return {};}
    // A scan that finds nobody waits the same gap; it draws no random number.
    struct Node {std::uint16_t citizen,tile;};
    std::array<Node,descendant_capacity> nodes;
    std::uint32_t count=0;
    for(std::size_t i=0;i<w.descendant_count&&count<nodes.size();++i) {
        const auto& c=w.descendants[i];
        if(!founder_policy::may_work(c,w.tick)||!available(c)||
           inside_sanctuary(c,sanctuary)||is_researcher(s,c.id)
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
           ||project_labor::blocked(w,c.id)||project_labor::prefers(w,c.id,false)
#endif
           ) continue;
        const auto tile=std::size_t(c.y)*width+c.x;
        if(tile>=std::size_t(width)*height) continue;
        nodes[count++]={static_cast<std::uint16_t>(i),static_cast<std::uint16_t>(tile)};
    }
    if(count<2) { wait();return {}; }
    std::sort(nodes.begin(),nodes.begin()+count,[](const Node& a,const Node& b){return a.tile<b.tile;});
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    for(unsigned pass=0;pass<2;++pass)
#endif
    for(std::uint32_t start=0;start<count;) {
        std::uint32_t end=start+1;
        while(end<count&&nodes[end].tile==nodes[start].tile) ++end;
        for(std::uint32_t a=start;a+1<end;++a) for(std::uint32_t b=a+1;b<end;++b) {
                const std::uint32_t pair[2]={a,b};
                for(unsigned dir=0;dir<2;++dir) {
                    auto& teacher_c=w.descendants[nodes[pair[dir]].citizen];
                    auto& learner_c=w.descendants[nodes[pair[1-dir]].citizen];
                    const auto teacher_at=holder_index(s,teacher_c.id);
                    if(teacher_at>=s.holder_count||s.holders[teacher_at].id!=teacher_c.id||
                       !s.holders[teacher_at].known||s.holders[teacher_at].community==no_community) continue;
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
                    const auto paid_level=teaching_level(s,teacher_c,w.tick);
                    if(bool(paid_level)!=(pass==0)||!land_walkable(w,teacher_c.x,teacher_c.y))continue;
#endif
                    const auto teacher_known=s.holders[teacher_at].known;
                    const auto teacher_community=s.holders[teacher_at].community;
                    for(unsigned k=0;k<tech_count;++k) {
                        const auto tech=static_cast<Tech>(k);
                        if(!(teacher_known&tech_bit(tech))) continue;
                        const auto learner_before=holder_at(s,learner_c.id);
                        const Mask learner_known=learner_before?learner_before->known:0;
                        if(!eligible(learner_known,tech)) continue;
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
                        const auto credit_before=s.teaching_credit;
#endif
                        std::uint16_t taught_community=no_community;
                        const auto transfer=[&]() noexcept {
                            if(!insert_holder(s,learner_c.id))return false;
                            const auto learner_at=holder_index(s,learner_c.id);
                            if(learner_at>=s.holder_count||s.holders[learner_at].id!=learner_c.id)return false;
                            auto& learner=s.holders[learner_at];
                            if(learner.community==no_community)learner.community=teacher_community;
                            if(learner.community>=s.community_count)return false;
                            auto* reserved=reserve_annual(s,learner.community,k);
                            if(!reserved)return false;
                            auto& annual=*reserved;
                            if(annual.level<1)annual.level=1;
                            if(annual.historical_max<annual.level)annual.historical_max=annual.level;
                            learner.known=static_cast<Mask>(learner.known|tech_bit(tech));
                            taught_community=learner.community;
                            wait();++s.teachings;
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
                            if(paid_level){
                                const auto saved=probability::fractional_benefit(base_teaching_interval,paid_level,s.teaching_credit);
                                s.teaching_credit=static_cast<std::uint16_t>(saved.remainder);
                                s.teaching_interval=static_cast<std::uint8_t>(base_teaching_interval-saved.extra);
                            }
#endif
                            return true;
                        };
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
                        const bool complete=paid_level?
                            career::registry::admit_paid_task(career::registry::Role::teacher,teacher_c,w.tick,transfer):transfer();
#else
                        const bool complete=transfer();
#endif
                        if(!complete){
#ifdef PG_LAB_SPARSE_RESEARCH_EXPERIMENT
                            if(s.research_storage_fault)return {};
#endif
                            continue;
                        }
#ifdef PG_LAB_TECHNOLOGY_EVIDENCE
                        ResearchReceipt receipt{};
                        receipt.tick=w.tick;receipt.actor=learner_c.id;
                        receipt.community=evidence_community(s,taught_community);
                        receipt.kind=EventKind::taught;receipt.tech=static_cast<TechId>(k);
                        receipt.teacher_id=teacher_c.id;
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
                        if(paid_level){
                            receipt.teacher_level=paid_level;receipt.teaching_credit_before=credit_before;
                            receipt.teaching_credit_after=s.teaching_credit;receipt.teaching_interval=s.teaching_interval;
                        }
#endif
                        observe_research(receipt);
#else
                        (void)taught_community;
#endif
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
                        project_labor::used(w,teacher_c.id);project_labor::used(w,learner_c.id);
#endif
                        return {EventKind::taught,static_cast<TechId>(k),learner_c.id};
                    }
                }
            }
        start=end;
    }
    wait();
    return {};
}
constexpr probability::BasisPoints retained_research_complexity(Tech tech,unsigned level) noexcept {
#if defined(PG_LAB_MVP_WIRING_EXPERIMENT)
    (void)tech;return -probability::operating_level(level).counterweight;
#elif defined(PG_LAB_STORAGE_PRESERVATION_EXPERIMENT)
    if(tech==food_storage)return -probability::ordinary_level_v2(level).counterweight;
#else
    (void)tech;
#endif
    return annual_research::research_complexity_modifier(level,5);
}
inline Event advance(World& w,State& s,std::uint64_t cadence=normal_cadence,
                      const founder_policy::Sanctuary* sanctuary=nullptr) noexcept {
    if(!cadence||!w.tick) return {};
    adopt_experiment(s);
    Event dead{};
    for(std::uint32_t i=0;i<s.experiment_count&&dead.kind==EventKind::none;++i)
        if(!find_mortal(w,s.experiments[i].researcher))
            dead={EventKind::abandoned,s.experiments[i].tech,s.experiments[i].researcher};
    if(s.experiment_count==0&&s.job.active&&!find_mortal(w,s.job.researcher))
        dead={EventKind::abandoned,s.job.tech,s.job.researcher};
    const bool dropped=reconcile_holders(w,s);
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    if(s.research_storage_fault){mirror_experiment(s);return {};}
#endif
    if(dropped&&s.experiment_count==0) { mirror_experiment(s);return dead; }
    Event notable=dropped?dead:Event{};
    std::uint32_t population=0;
    bool population_counted=false;
    // Update the unique contributor set for every experiment before resolving
    // any completion. This makes same-tick completions share one stable count.
    for(std::uint32_t i=0;i<s.experiment_count;++i) {
        auto& job=s.experiments[i];
        if(job.community==no_community||job.community>=s.community_count||
           job.researcher==s.excluded_worker||w.tick<=job.last_work_tick) continue;
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
        auto* citizen=find_mortal(w,job.researcher);
#else
        const auto* citizen=find_mortal(w,job.researcher);
#endif
        if(!citizen||inside_sanctuary(*citizen,sanctuary)||!available(*citizen)||
           !founder_policy::may_work(*citizen,w.tick)
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
           ||project_labor::blocked(w,citizen->id)
#endif
           ) continue;
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
        // Commit actual research labor before any same-tick completion roll.
        // A rejected paid action must not advance work or contributor counts.
        if(job.work>=work_required||!career::registry::admit_paid_task(
               career::registry::Role::researcher,*citizen,w.tick,[&]() noexcept {
                   job.last_work_tick=w.tick;++job.work;
                   project_labor::used(w,citizen->id);
                   return true;
               }))continue;
#ifdef PG_LAB_TECHNOLOGY_EVIDENCE
        // Kind none is a progress-only receipt, not a world event or roll.
        // The terminal receipt records the last paid tick instead.
        if(job.work<work_required)
            observe_research({w.tick,job.researcher,evidence_community(s,job.community),
                              EventKind::none,job.tech,job.work});
#endif
#endif
        const auto slot=holder_index(s,job.researcher);
        if(slot<s.holder_count&&s.holders[slot].id==job.researcher&&
           s.holders[slot].community==job.community)
            mark_contributor(s,s.holders[slot],w.tick);
    }
    for(std::uint32_t i=0;i<s.experiment_count;) {
        auto& job=s.experiments[i];
        auto* c=find_mortal(w,job.researcher);
        if(!c||!founder_policy::is_mortal(c->id)) {
            if(notable.kind==EventKind::none)
                notable={EventKind::abandoned,job.tech,job.researcher};
#ifdef PG_LAB_TECHNOLOGY_EVIDENCE
            observe_research({w.tick,job.researcher,evidence_community(s,job.community),
                              EventKind::abandoned,job.tech,job.work});
#endif
            add_sat(s.abandoned_labor,job.work);
            erase_experiment(s,i);++s.abandoned;continue;
        }
        // Pause rather than abandon an existing experiment while its
        // researcher is inside Eden. The inactivity clock pauses with it.
        if(inside_sanctuary(*c,sanctuary)) {
            job.last_work_tick=w.tick;
            ++i;
            continue;
        }
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
        // Progress was committed in the first pass, before contributor totals
        // are consumed. Only newly completed work may resolve an experiment.
        if(job.last_work_tick>w.tick||(job.last_work_tick==w.tick&&job.work!=work_required)){
            ++i;continue;
        }
        if(job.last_work_tick<w.tick&&w.tick-job.last_work_tick>=stall_limit) {
#else
        if(w.tick<=job.last_work_tick) { ++i; continue; }
        const bool working=job.researcher!=s.excluded_worker&&available(*c)&&
            founder_policy::may_work(*c,w.tick);
        if(working) { job.last_work_tick=w.tick;++job.work; }
        else if(w.tick-job.last_work_tick>=stall_limit) {
#endif
            if(notable.kind==EventKind::none)
                notable={EventKind::abandoned,job.tech,job.researcher};
#ifdef PG_LAB_TECHNOLOGY_EVIDENCE
            observe_research({w.tick,job.researcher,evidence_community(s,job.community),
                              EventKind::abandoned,job.tech,job.work});
#endif
            add_sat(s.abandoned_labor,job.work);
            erase_experiment(s,i);++s.abandoned;continue;
        }
        if(job.work!=work_required
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
           ||job.last_work_tick!=w.tick
#endif
           ) { ++i; continue; }
        const auto tech=static_cast<Tech>(job.tech);
        const auto id=job.researcher;
        const auto tech_id=job.tech;
        std::uint32_t roll{};
        w.streams[research].bounded(probability::faces,roll);
#ifdef PG_LAB_TECHNOLOGY_EVIDENCE
        ResearchReceipt receipt{w.tick,id,evidence_community(s,job.community),
                                EventKind::failed,tech_id,job.work,true,false,roll};
#endif
        erase_experiment(s,i);
        auto* holder=insert_holder(s,id);
        Event done{EventKind::failed,tech_id,id};
        if(holder&&ensure_community(w,s,*holder,*c)) {
            holder=&s.holders[holder_index(s,id)];
            auto* reserved=reserve_annual(s,holder->community,tech);
            if(!reserved){mirror_experiment(s);return {};}
            auto& annual=*reserved;
            // One application. Counterweight is this community's retained level.
            // Workforce input is the number of distinct mortals who actually
            // completed paid research work in this community during this year.
            const auto complexity=retained_research_complexity(tech,annual.level);
            const bool held=world_holds(s,tech);
            const bool first=!s.first[tech].founder;
            const auto contributor_year=w.tick/normal_cadence+1;
            const auto contributors=holder->community<s.community_count&&
                s.communities[holder->community].contributors_year==contributor_year
                ? static_cast<std::uint32_t>(std::min<std::uint64_t>(
                    s.communities[holder->community].contributors,
                    std::numeric_limits<std::uint32_t>::max()))
                : 1u;
            const auto baseline=static_cast<probability::BasisPoints>(chance(*c,tech,w.tick)*100u);
#ifdef PG_LAB_TECHNOLOGY_EVIDENCE
            receipt.community=evidence_community(s,holder->community);
            receipt.level_before=annual.level;
#endif
            if(!population_counted){
                population=research_population(w,sanctuary);
                population_counted=true;
            }
            const auto result=genesis::annual_research::resolve(annual,w.tick/normal_cadence,5,
                {baseline,complexity,contributors,true,true,population},roll);
#ifdef PG_LAB_TECHNOLOGY_EVIDENCE
            receipt.admitted=result.outcome==genesis::annual_research::Outcome::advanced||
                             result.outcome==genesis::annual_research::Outcome::failed;
            receipt.winning_faces=result.winning_faces;
            receipt.baseline_bp=baseline;receipt.complexity_bp=complexity;
            receipt.contributors=contributors;receipt.level_after=annual.level;
            receipt.eligible_population=population;
#endif
            if(result.outcome==genesis::annual_research::Outcome::advanced) {
                ++s.successes;
                holder->known=static_cast<Mask>(holder->known|tech_bit(tech));
                if(first) {
                    s.first[tech]={w.tick,id};
                    s.founder_archive=static_cast<Mask>(s.founder_archive|tech_bit(tech));
                }
                done.kind=(!first&&!held)?EventKind::rediscovered:
                    (first?EventKind::discovered:EventKind::learned);
                if(!first&&!held) ++s.rediscoveries;
            } else ++s.failures;
        } else ++s.failures;
#ifdef PG_LAB_TECHNOLOGY_EVIDENCE
        receipt.kind=done.kind;observe_research(receipt);
#endif
        if(notable.kind==EventKind::none) notable=done;
    }
    if(notable.kind==EventKind::none) {
        const auto shared=teach(w,s,sanctuary);
#ifdef PG_LAB_SPARSE_RESEARCH_EXPERIMENT
        if(s.research_storage_fault){mirror_experiment(s);return {};}
#endif
        if(shared.kind!=EventKind::none) { mirror_experiment(s);return shared; }
    } else { mirror_experiment(s);return notable; }
    if(w.tick-s.last_opportunity<cadence) { mirror_experiment(s);return {}; }
    bool started=false;
    for(std::size_t i=0;i<w.descendant_count;++i) {
        auto& c=w.descendants[i];
        if(!founder_policy::may_work(c,w.tick)||!available(c)||
           inside_sanctuary(c,sanctuary)||is_researcher(s,c.id)||
           c.id==s.excluded_worker
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
           ||project_labor::blocked(w,c.id)||project_labor::prefers(w,c.id,true)
#endif
           ) continue;
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
        const auto options=research_options(w,s,c,w.tick);
        const auto selected=select_topic(options,w,c,w.tick);
        if(selected>=tech_count)continue;
        const auto k=static_cast<TechId>(selected);
#else
        const auto* holder=holder_at(s,c.id);
        const auto predicted=holder&&holder->community!=no_community?holder->community:community_on_tile(w,s,c);
        TechId options[tech_count];
        std::uint32_t n=0;
        for(unsigned k=0;k<tech_count;++k) {
            const auto tech=static_cast<Tech>(k);
            if(!mortal_eligible(s,holder,tech,w.tick)||!affordable(local(w,c),rules[k])) continue;
            if(!community_tech_open(s,predicted,tech)) continue;
            options[n++]=static_cast<TechId>(k);
        }
        if(!n||s.experiment_count>=descendant_capacity) continue;
        std::uint32_t pick{};
        w.streams[research].bounded(n,pick);
        const auto k=options[pick];
#endif
        const auto tech=static_cast<Tech>(k);
        auto* row=insert_holder(s,c.id);
        if(!row||!ensure_community(w,s,*row,c)) continue;
        row=&s.holders[holder_index(s,c.id)];
        // Recheck after community assignment: a newcomer may have passed the
        // prefilter with no holder, but inherit an already-used annual slot.
        if(!mortal_eligible(s,row,tech,w.tick)||
           !community_tech_open(s,row->community,tech)||!affordable(local(w,c),rules[k])) continue;
        auto& tile=local(w,c);const auto& rule=rules[k];
        // The actual experiment and paid inputs are the authoritative
        // reservation. A rejected admission must not consume project stock.
        const auto assign=[&]() noexcept {
#ifdef PG_LAB_SPARSE_RESEARCH_EXPERIMENT
            if(!reserve_annual(s,row->community,k))return false;
#endif
            tile.wood=static_cast<std::uint16_t>(tile.wood-rule.wood);
            tile.stone=static_cast<std::uint16_t>(tile.stone-rule.stone);
            tile.food=static_cast<std::uint16_t>(tile.food-rule.food);
            add_sat(s.material_wood,rule.wood);
            add_sat(s.material_stone,rule.stone);
            add_sat(s.material_food,rule.food);
            auto& job=s.experiments[s.experiment_count++];
            job={};job.tech=k;job.active=true;job.last_work_tick=w.tick;job.researcher=c.id;
            job.community=row->community;
            ++s.attempts;started=true;
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
            project_labor::used(w,c.id);
#endif
            return true;
        };
        if(!career::registry::admit_project(career::registry::Role::researcher,c,w.tick,assign)){
#ifdef PG_LAB_SPARSE_RESEARCH_EXPERIMENT
            if(s.research_storage_fault){mirror_experiment(s);return {};}
#endif
            continue;
        }
#ifdef PG_LAB_TECHNOLOGY_EVIDENCE
        observe_research({w.tick,c.id,evidence_community(s,row->community),EventKind::started,k});
#endif
        if(notable.kind==EventKind::none)
            notable={EventKind::started,k,c.id};
    }
    if(started) s.last_opportunity=w.tick;
    mirror_experiment(s);
    return notable;
}
#else
inline Event teach(const World& w,State& s,
                   const founder_policy::Sanctuary* sanctuary=nullptr) noexcept {
    // A teaching opportunity waits for free time instead of sampling one fixed phase.
    if(inside_sanctuary(w.founders[0],sanctuary)||
       inside_sanctuary(w.founders[1],sanctuary)||
       s.job.active||w.tick-s.last_teaching<60||
       !available(w.founders[0])||!available(w.founders[1])) return {};
    const auto& a=w.founders[0];const auto& b=w.founders[1];
    if(std::abs(int(a.x)-int(b.x))+std::abs(int(a.y)-int(b.y))>2) return {};
    for(unsigned i=0;i<2;++i) for(unsigned k=0;k<tech_count;++k) {
        const auto tech=static_cast<Tech>(k);
        if(s.job.active&&s.job.owner==i&&s.job.tech==k) continue;
        if((s.known[1-i]&tech_bit(tech))&&eligible(s.known[i],tech)) {
            s.known[i]|=tech_bit(tech);s.last_teaching=w.tick;
            return {EventKind::taught,static_cast<TechId>(k),w.founders[i].id};
        }
    }
    return {};
}
// Called once after a successful authoritative tick. The disposable policy may
// reserve discretionary time; urgent survival actions are never replaced.
inline Event advance(World& w,State& s,std::uint64_t cadence=normal_cadence,
                      const founder_policy::Sanctuary* sanctuary=nullptr) noexcept {
    if(!cadence||!w.tick) return {};
    if(s.job.active) {
        auto& job=s.job;auto& c=w.founders[job.owner];
        if(inside_sanctuary(c,sanctuary)) {
            job.last_work_tick=w.tick;
            return {};
        }
        if(available(c)) {
            job.last_work_tick=w.tick;
            ++job.work;
        } else if(w.tick-job.last_work_tick>=stall_limit) {
            job.active=false;++s.abandoned;
            return {EventKind::abandoned,job.tech,c.id};
        }
        if(job.work==work_required) {
            const auto tech=static_cast<Tech>(job.tech);
            // Preserve the existing seeded draw and legacy replay until the new
            // rules identity is qualified. Each old face maps to ten d1000 faces.
            std::uint32_t roll{};
            w.streams[research].bounded(100,roll);
            roll*=10u;
            job.active=false;
            if(!probability::succeeds(roll, probability::research_threshold(
                    static_cast<probability::BasisPoints>(chance(c,tech,w.tick)*100u)))) {
                ++s.failures;return {EventKind::failed,job.tech,c.id};
            }
            ++s.successes;s.known[job.owner]|=tech_bit(tech);
            const bool first=!s.first[tech].founder;
            if(first) s.first[tech]={w.tick,c.id};
            return {first?EventKind::discovered:EventKind::learned,job.tech,c.id};
        }
        return {}; // Do not teach during an active experiment.
    }
    // Prefer sharing an existing solution when both founders have free time.
    const auto shared=teach(w,s,sanctuary);
    if(shared.kind!=EventKind::none) return shared;
    // Cooldown measured from admission, not a one-tick sampling window.
    if(w.tick-s.last_opportunity>=cadence) {
        std::array<std::uint8_t,2*tech_count> candidates{};
        unsigned count=0;
        for(unsigned i=0;i<2;++i) {
            auto& c=w.founders[i];
            if(!available(c)||inside_sanctuary(c,sanctuary)) continue;
            for(unsigned k=0;k<tech_count;++k)
                if(research_eligible(s,i,static_cast<Tech>(k),w.tick)&&affordable(local(w,c),rules[k]))
                    candidates[count++]=static_cast<std::uint8_t>(i*tech_count+k);
        }
        if(count) {
            std::uint32_t pick{};w.streams[research].bounded(count,pick);
            const auto selected=candidates[pick];
            const auto owner=static_cast<std::uint8_t>(selected/tech_count);
            const auto tech=static_cast<TechId>(selected%tech_count);
            auto& c=w.founders[owner];auto& tile=local(w,c);const auto& rule=rules[tech];
            tile.wood-=rule.wood;tile.stone-=rule.stone;tile.food-=rule.food;
            s.job={owner,tech,0,true,w.tick};++s.attempts;s.last_opportunity=w.tick;
            return {EventKind::started,tech,c.id};
        }
    }
    return {};
}
#endif
inline unsigned discovered(const State& s) noexcept {
    unsigned n=0;for(const auto& record:s.first) if(record.founder) ++n;return n;
}
// Levels above 1 are research upgrades. Teaching can raise an empty community
// record to 1. Loss of the last holder zeros the level and keeps historical_max.
inline unsigned retained_upgrades(const State& s) noexcept {
    unsigned n=0;
#ifdef PG_D1000_RESEARCH_PROBE
    for(std::uint32_t c=0;c<s.community_count;++c)
        for(const auto& tech:s.communities[c].annual)
            if(tech.level>1) n+=static_cast<unsigned>(tech.level-1);
#else
    (void)s;
#endif
    return n;
}
// Completed experiments each spend work_required available actions. Abandoned
// partial progress is not retained, so it is not included.
inline std::uint64_t completed_research_labor(const State& s) noexcept {
    return (s.successes+s.failures)*work_required;
}
} // namespace genesis::discovery
