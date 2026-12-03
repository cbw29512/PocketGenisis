#pragma once
#include "world.hpp"
#include "founder_policy.hpp"
#include "probability.hpp"
#ifdef PG_D1000_RESEARCH_PROBE
#include "annual_research.hpp"
#include <limits>
#endif
#include <algorithm>
#include <cstdlib>

namespace genesis::discovery {
enum Tech : std::uint8_t { fire,stone_tools,shelter,cooking,food_storage,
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
    tech_count };
using Mask=std::uint16_t;
static_assert(tech_count<=16,"technology mask capacity");
inline constexpr Mask tech_bit(Tech t) noexcept {return static_cast<Mask>(1u<<t);}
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
}};
inline constexpr unsigned work_required=30;
inline constexpr std::uint64_t normal_cadence=43200,probe_cadence=60,stall_limit=600;
struct Record {std::uint64_t tick{},founder{};};
struct Experiment {
    std::uint8_t owner{},tech{},work{};
    bool active{};
    std::uint64_t last_work_tick{};
#ifdef PG_D1000_RESEARCH_PROBE
    // Stable mortal id. Founder slots are not research owners.
    std::uint64_t researcher{};
#endif
};
#ifdef PG_D1000_RESEARCH_PROBE
// One cooperating community, not one annual roll per citizen and not a
// world-wide unlock. Membership is the people who researched or were taught
// together. The table grows with admitted communities up to the active-world cap.
struct Community {
    std::uint64_t id{};
    std::array<genesis::annual_research::AnnualState,tech_count> annual{};
};
struct Holder {
    std::uint64_t id{};
    Mask known{};
    std::uint16_t community{0xFFFF};
};
inline constexpr std::uint16_t no_community=0xFFFF;
inline constexpr unsigned knowledge_mask=(1u<<tech_count)-1u;
#endif
struct State {
#ifdef PG_D1000_RESEARCH_PROBE
    std::array<Community,descendant_capacity> communities{};
    std::array<Holder,descendant_capacity> holders{};
    std::uint32_t community_count{},holder_count{};
    std::uint64_t next_community{1},seen_archive{};
    std::uint64_t rediscoveries{},losses{},teachings{};
    std::uint64_t material_wood{},material_stone{},material_food{},abandoned_labor{};
#endif
    // Founder masks stay addressable for construction and farming checks.
    // Mortal research does not write them: Watchers do not hold inventions.
    std::array<Mask,2> known{};
    std::array<Record,tech_count> first{};
    Experiment job{};
    std::uint64_t attempts{},successes{},failures{},abandoned{},last_opportunity{},last_teaching{};
};
enum class EventKind : std::uint8_t { none,started,failed,discovered,learned,taught,abandoned,rediscovered };
struct Event {EventKind kind{};std::uint8_t tech{};std::uint64_t founder{};};
inline bool available(const Citizen& c) noexcept {
    return c.health>=50&&c.hunger<12&&c.thirst<12&&c.action==Action::idle;
}
inline bool eligible(Mask known,Tech tech) noexcept {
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
// A mortal uses a technology they hold, or one their own community retains.
// Another community's knowledge does not travel with them. Watchers are not holders.
inline bool actor_knows(const State& s,const Citizen& c,Tech tech) noexcept {
    if(!founder_policy::is_mortal(c.id)) return false;
    const auto* holder=holder_at(s,c.id);
    if(!holder) return false;
    const auto bit=tech_bit(tech);
    if(holder->known&bit) return true;
    const auto community=holder->community;
    return community!=no_community&&community<s.community_count&&
        s.communities[community].annual[tech].level>=1;
}
inline bool mortal_eligible(const State& s,const Holder* holder,Tech tech,std::uint64_t tick) noexcept {
    const Mask known=holder?holder->known:0;
    if((known&rules[tech].prerequisites)!=rules[tech].prerequisites) return false;
    if(!holder||holder->community==no_community) return true;
    const auto& annual=s.communities[holder->community].annual[tech];
    return (!annual.checked||annual.last_year<tick/normal_cadence)&&annual.level<5;
}
inline bool world_holds(const State& s,Tech tech) noexcept {
    const auto bit=tech_bit(tech);
    for(std::uint32_t i=0;i<s.holder_count;++i) if(s.holders[i].known&bit) return true;
    return false;
}
// Drop holders who are no longer alive. Knowledge nobody still holds is lost.
// Called when the archive grows or the active researcher is already gone.
inline bool reconcile_holders(World& w,State& s) noexcept {
    const bool dirty=s.seen_archive!=w.archive_count||
        (s.job.active&&find_mortal(w,s.job.researcher)==nullptr);
    if(!dirty) return false;
    Mask lost{};Mask surviving{};
    std::uint32_t write=0;
    for(std::uint32_t i=0;i<s.holder_count;++i) {
        if(find_mortal(w,s.holders[i].id)) {
            if(write!=i) s.holders[write]=s.holders[i];
            surviving=static_cast<Mask>(surviving|s.holders[write].known);
            ++write;
        } else lost=static_cast<Mask>(lost|s.holders[i].known);
    }
    s.holder_count=write;
    for(unsigned k=0;k<tech_count;++k) {
        const auto bit=tech_bit(static_cast<Tech>(k));
        if(!(lost&bit)) continue;
        const bool held=surviving&bit;
        if(!held) ++s.losses;
        for(std::uint32_t c=0;c<s.community_count;++c) {
            if(held) {
                bool still=false;
                for(std::uint32_t i=0;i<s.holder_count;++i)
                    if(s.holders[i].community==c&&(s.holders[i].known&bit)) { still=true;break; }
                if(still) continue;
            }
            s.communities[c].annual[k].level=0;
        }
    }
    bool abandoned=false;
    if(s.job.active&&find_mortal(w,s.job.researcher)==nullptr) {
        add_sat(s.abandoned_labor,s.job.work);
        s.job.active=false;s.job.researcher=0;++s.abandoned;abandoned=true;
    }
    s.seen_archive=w.archive_count;
    return abandoned;
}
inline bool records_valid(const World& w,const State& s) noexcept {
    if(s.holder_count>descendant_capacity||s.community_count>descendant_capacity) return false;
    if(s.job.active) {
        if(!founder_policy::is_mortal(s.job.researcher)||!find_mortal(w,s.job.researcher)) return false;
    } else if(s.job.researcher) return false;
    std::uint64_t previous=0;
    for(std::uint32_t i=0;i<s.holder_count;++i) {
        const auto& holder=s.holders[i];
        if(!founder_policy::is_mortal(holder.id)||holder.id<=previous) return false;
        if(holder.known&~knowledge_mask) return false;
        if(holder.community==no_community) { if(holder.known) return false; }
        else if(holder.community>=s.community_count) return false;
        previous=holder.id;
    }
    for(std::uint32_t c=0;c<s.community_count;++c) {
        if(!s.communities[c].id||(c&&s.communities[c].id<=s.communities[c-1].id)) return false;
        for(unsigned k=0;k<tech_count;++k) {
            const auto& tech=s.communities[c].annual[k];
            if(tech.level>5||tech.historical_max>5||tech.level>tech.historical_max) return false;
            if(!genesis::annual_research::exposure_valid(tech.configured_ppm,tech.attempts)||
               !genesis::annual_research::exposure_valid(tech.effective_ppm,tech.attempts)||
               tech.failures>tech.attempts||tech.advances!=tech.attempts-tech.failures) return false;
        }
    }
    return true;
}
inline Event teach(const World& w,State& s) noexcept {
    // The existing 60-tick gap between teachings. A scan that finds nobody
    // waits the same gap; it draws no random number and adds no annual cap.
    if(s.job.active||w.tick-s.last_teaching<60||w.descendant_count<2) return {};
    struct Node {std::uint16_t citizen,tile;};
    std::array<Node,descendant_capacity> nodes;
    std::uint32_t count=0;
    for(std::size_t i=0;i<w.descendant_count&&count<nodes.size();++i) {
        const auto& c=w.descendants[i];
        if(!founder_policy::may_work(c,w.tick)||!available(c)) continue;
        const auto tile=std::size_t(c.y)*width+c.x;
        if(tile>=std::size_t(width)*height) continue;
        nodes[count++]={static_cast<std::uint16_t>(i),static_cast<std::uint16_t>(tile)};
    }
    if(count<2) { s.last_teaching=w.tick;return {}; }
    std::sort(nodes.begin(),nodes.begin()+count,[](const Node& a,const Node& b){return a.tile<b.tile;});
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
                    const auto teacher_known=s.holders[teacher_at].known;
                    const auto teacher_community=s.holders[teacher_at].community;
                    for(unsigned k=0;k<tech_count;++k) {
                        const auto tech=static_cast<Tech>(k);
                        if(!(teacher_known&tech_bit(tech))) continue;
                        const auto learner_before=holder_at(s,learner_c.id);
                        const Mask learner_known=learner_before?learner_before->known:0;
                        if(!eligible(learner_known,tech)) continue;
                        if(!insert_holder(s,learner_c.id)) continue;
                        const auto learner_at=holder_index(s,learner_c.id);
                        if(learner_at>=s.holder_count||s.holders[learner_at].id!=learner_c.id) continue;
                        auto& learner=s.holders[learner_at];
                        if(learner.community==no_community) learner.community=teacher_community;
                        if(learner.community>=s.community_count) continue;
                        auto& annual=s.communities[learner.community].annual[k];
                        // Basic retained knowledge only. Attempts and the teacher's
                        // higher level are not copied.
                        if(annual.level<1) annual.level=1;
                        if(annual.historical_max<annual.level) annual.historical_max=annual.level;
                        learner.known=static_cast<Mask>(learner.known|tech_bit(tech));
                        s.last_teaching=w.tick;++s.teachings;
                        return {EventKind::taught,static_cast<std::uint8_t>(k),learner_c.id};
                    }
                }
            }
        start=end;
    }
    s.last_teaching=w.tick;
    return {};
}
inline Event advance(World& w,State& s,std::uint64_t cadence=normal_cadence) noexcept {
    if(!cadence||!w.tick) return {};
    if(s.job.active) {
        const auto dead_id=s.job.researcher;
        const auto dead_tech=s.job.tech;
        if(reconcile_holders(w,s)&&!s.job.active)
            return {EventKind::abandoned,dead_tech,dead_id};
    } else reconcile_holders(w,s);
    if(s.job.active) {
        auto& job=s.job;
        auto* c=find_mortal(w,job.researcher);
        if(!c||!founder_policy::is_mortal(c->id)) {
            add_sat(s.abandoned_labor,job.work);
            const auto id=job.researcher;const auto tech=job.tech;
            job.active=false;job.researcher=0;++s.abandoned;
            return {EventKind::abandoned,tech,id};
        }
        if(w.tick<=job.last_work_tick) return {};
        if(available(*c)&&founder_policy::may_work(*c,w.tick)) {
            job.last_work_tick=w.tick;++job.work;
        } else if(w.tick-job.last_work_tick>=stall_limit) {
            add_sat(s.abandoned_labor,job.work);
            const auto id=job.researcher;const auto tech=job.tech;
            job.active=false;job.researcher=0;++s.abandoned;
            return {EventKind::abandoned,tech,id};
        }
        if(job.work==work_required) {
            const auto tech=static_cast<Tech>(job.tech);
            std::uint32_t roll{};
            w.streams[research].bounded(probability::faces,roll);
            const auto id=job.researcher;
            job.active=false;job.researcher=0;
            auto* holder=insert_holder(s,id);
            if(!holder||!ensure_community(w,s,*holder,*c)) {
                ++s.failures;return {EventKind::failed,job.tech,id};
            }
            // Re-find after insert_holder may have shifted the row.
            holder=&s.holders[holder_index(s,id)];
            auto& annual=s.communities[holder->community].annual[tech];
            // One application. Counterweight is this community's retained level.
            // The paid researcher is the contributor; the workforce curve still
            // runs inside the threshold. No second draw and no benefit term.
            const auto complexity=genesis::annual_research::research_complexity_modifier(annual.level,5);
            const bool held=world_holds(s,tech);
            const bool first=!s.first[tech].founder;
            const auto result=genesis::annual_research::resolve(annual,w.tick/normal_cadence,5,
                {static_cast<probability::BasisPoints>(chance(*c,tech,w.tick)*100u),complexity,1,true,true},roll);
            if(result.outcome!=genesis::annual_research::Outcome::advanced) {
                ++s.failures;return {EventKind::failed,job.tech,id};
            }
            ++s.successes;
            holder->known=static_cast<Mask>(holder->known|tech_bit(tech));
            if(first) s.first[tech]={w.tick,id};
            if(!first&&!held) { ++s.rediscoveries;return {EventKind::rediscovered,job.tech,id}; }
            return {first?EventKind::discovered:EventKind::learned,job.tech,id};
        }
        return {};
    }
    const auto shared=teach(w,s);
    if(shared.kind!=EventKind::none) return shared;
    if(w.tick-s.last_opportunity<cadence) return {};
    std::uint32_t count=0;
    for(std::size_t i=0;i<w.descendant_count;++i) {
        const auto& c=w.descendants[i];
        if(!founder_policy::may_work(c,w.tick)||!available(c)) continue;
        const auto* holder=holder_at(s,c.id);
        for(unsigned k=0;k<tech_count;++k)
            if(mortal_eligible(s,holder,static_cast<Tech>(k),w.tick)&&affordable(local(w,c),rules[k]))
                ++count;
    }
    if(!count) return {};
    std::uint32_t pick{};w.streams[research].bounded(count,pick);
    std::uint32_t seen=0;
    for(std::size_t i=0;i<w.descendant_count;++i) {
        auto& c=w.descendants[i];
        if(!founder_policy::may_work(c,w.tick)||!available(c)) continue;
        const auto* holder=holder_at(s,c.id);
        for(unsigned k=0;k<tech_count;++k) {
            if(!mortal_eligible(s,holder,static_cast<Tech>(k),w.tick)||!affordable(local(w,c),rules[k])) continue;
            if(seen++!=pick) continue;
            auto* row=insert_holder(s,c.id);
            if(!row||!ensure_community(w,s,*row,c)) return {};
            auto& tile=local(w,c);const auto& rule=rules[k];
            tile.wood=static_cast<std::uint16_t>(tile.wood-rule.wood);
            tile.stone=static_cast<std::uint16_t>(tile.stone-rule.stone);
            tile.food=static_cast<std::uint16_t>(tile.food-rule.food);
            add_sat(s.material_wood,rule.wood);
            add_sat(s.material_stone,rule.stone);
            add_sat(s.material_food,rule.food);
            s.job={};s.job.tech=static_cast<std::uint8_t>(k);s.job.active=true;
            s.job.last_work_tick=w.tick;s.job.researcher=c.id;
            ++s.attempts;s.last_opportunity=w.tick;
            return {EventKind::started,s.job.tech,c.id};
        }
    }
    return {};
}
#else
inline Event teach(const World& w,State& s) noexcept {
    // A teaching opportunity waits for free time instead of sampling one fixed phase.
    if(s.job.active||w.tick-s.last_teaching<60||!available(w.founders[0])||!available(w.founders[1])) return {};
    const auto& a=w.founders[0];const auto& b=w.founders[1];
    if(std::abs(int(a.x)-int(b.x))+std::abs(int(a.y)-int(b.y))>2) return {};
    for(unsigned i=0;i<2;++i) for(unsigned k=0;k<tech_count;++k) {
        const auto tech=static_cast<Tech>(k);
        if(s.job.active&&s.job.owner==i&&s.job.tech==k) continue;
        if((s.known[1-i]&tech_bit(tech))&&eligible(s.known[i],tech)) {
            s.known[i]|=tech_bit(tech);s.last_teaching=w.tick;
            return {EventKind::taught,static_cast<std::uint8_t>(k),w.founders[i].id};
        }
    }
    return {};
}
// Called once after a successful authoritative tick. The disposable policy may
// reserve discretionary time; urgent survival actions are never replaced.
inline Event advance(World& w,State& s,std::uint64_t cadence=normal_cadence) noexcept {
    if(!cadence||!w.tick) return {};
    if(s.job.active) {
        auto& job=s.job;auto& c=w.founders[job.owner];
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
    const auto shared=teach(w,s);
    if(shared.kind!=EventKind::none) return shared;
    // Cooldown measured from admission, not a one-tick sampling window.
    if(w.tick-s.last_opportunity>=cadence) {
        std::array<std::uint8_t,2*tech_count> candidates{};
        unsigned count=0;
        for(unsigned i=0;i<2;++i) {
            auto& c=w.founders[i];
            if(!available(c)) continue;
            for(unsigned k=0;k<tech_count;++k)
                if(research_eligible(s,i,static_cast<Tech>(k),w.tick)&&affordable(local(w,c),rules[k]))
                    candidates[count++]=static_cast<std::uint8_t>(i*tech_count+k);
        }
        if(count) {
            std::uint32_t pick{};w.streams[research].bounded(count,pick);
            const auto selected=candidates[pick];
            const auto owner=static_cast<std::uint8_t>(selected/tech_count);
            const auto tech=static_cast<std::uint8_t>(selected%tech_count);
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
