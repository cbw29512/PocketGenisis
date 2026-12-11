#pragma once
#include "discovery.hpp"
#include "food_storage_rules.hpp"
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
#include "construction_local_demand.hpp"
#include "career_policy.hpp"
#endif
#ifdef PG_STONE_TOOL_BENEFIT_PROBE
#include "construction_tools.hpp"
#ifdef PG_LAB_TECHNOLOGY_EVIDENCE
#include "technology_tool_evidence.hpp"
#endif
#endif

namespace genesis::construction {
enum Kind : std::uint8_t { campfire,hut,store,
#ifdef PG_AGRICULTURE_PROBE
    field,
#endif
#ifdef PG_IRRIGATION_PROBE
    channel,
#endif
#ifdef PG_LIVESTOCK_PROBE
    enclosure,
#endif
    kind_count };
enum class Stage : std::uint8_t { empty,building,complete,abandoned };
struct Blueprint {const char* name;discovery::Tech knowledge;unsigned wood,stone,work;};
inline constexpr std::array<Blueprint,kind_count> blueprints{{
    {"Campfire",discovery::fire,4,2,20},
    {"Shelter",discovery::shelter,8,4,40},
    {"Food store",discovery::food_storage,6,3,30}
#ifdef PG_AGRICULTURE_PROBE
    ,{"Prepared field",discovery::farming,2,1,20}
#endif
#ifdef PG_IRRIGATION_PROBE
    ,{"Irrigation channel",discovery::irrigation,4,3,30}
#endif
#ifdef PG_LIVESTOCK_PROBE
    ,{"Livestock enclosure",discovery::husbandry,6,2,30}
#endif
}};
struct Site {
    Stage stage{};
    std::uint16_t tile{};
    std::uint8_t owner{},work{};
    std::uint64_t started{},finished{},last_work{};
#ifdef PG_D1000_RESEARCH_PROBE
    // The founder owner slot cannot store a mortal id. Empty means a founder job.
    std::uint64_t builder{};
#ifdef PG_STONE_TOOL_BENEFIT_PROBE
    tools::Tool implement{};
#endif
#endif
};
// Isolated capacity extension: existing profiles retain their original layout.
#ifdef PG_HOUSING_PROBE
inline constexpr unsigned extra_huts=8;
#else
inline constexpr unsigned extra_huts=0;
#endif
#ifdef PG_MULTI_FIELD_PROBE
inline constexpr unsigned extra_fields=3;
#else
inline constexpr unsigned extra_fields=0;
#endif
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
// Reuse the existing bounded field expansion catalog for this phase.
// Each slot is independently admitted by actual demand; no free buildings.
inline constexpr unsigned extra_stores=extra_fields;
#else
inline constexpr unsigned extra_stores=0;
#endif
inline constexpr unsigned store_count=1+extra_stores;
inline constexpr unsigned store_slot(unsigned i) noexcept {
    return i==0?unsigned(store):kind_count+extra_huts+extra_fields+i-1;
}
inline constexpr unsigned store_index(unsigned slot) noexcept {
    return slot==unsigned(store)?0:slot-(kind_count+extra_huts+extra_fields)+1;
}
#if defined(PG_LAB_MVP_WIRING_EXPERIMENT) && defined(PG_LIVESTOCK_PROBE)
inline constexpr unsigned extra_enclosures=extra_fields;
#else
inline constexpr unsigned extra_enclosures=0;
#endif
inline constexpr unsigned enclosure_count=1+extra_enclosures;
#ifdef PG_LIVESTOCK_PROBE
inline constexpr unsigned enclosure_slot(unsigned i) noexcept {
    return i?kind_count+extra_huts+extra_fields+extra_stores+i-1:unsigned(enclosure);
}
inline constexpr unsigned enclosure_index(unsigned slot) noexcept {
    return slot==unsigned(enclosure)?0:slot-(kind_count+extra_huts+extra_fields+extra_stores)+1;
}
#endif
inline constexpr unsigned site_count=kind_count+extra_huts+extra_fields+extra_stores+extra_enclosures,housing_capacity=2;
inline constexpr Kind kind_at(unsigned slot) noexcept {
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
#ifdef PG_LIVESTOCK_PROBE
    if(slot>=kind_count+extra_huts+extra_fields+extra_stores)return enclosure;
#endif
    if(slot>=kind_count+extra_huts+extra_fields)return store;
#endif
#ifdef PG_MULTI_FIELD_PROBE
    if(slot>=kind_count+extra_huts) return field;
#endif
    return slot<kind_count?static_cast<Kind>(slot):hut;
}
#ifdef PG_AGRICULTURE_PROBE
inline constexpr unsigned field_count=1+extra_fields;
inline constexpr unsigned field_slot(unsigned i) noexcept {
    return i==0?unsigned(field):kind_count+extra_huts+i-1;
}
#endif
enum class EventKind : std::uint8_t { none,started,completed,abandoned,resumed };
struct Event {EventKind kind{};std::uint8_t type{};std::uint16_t tile{};std::uint64_t builder{};};
struct State {
    std::array<Site,site_count> sites{};
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    // Transient last-tick event batch. A newly admitted project may also
    // lose its builder later that tick. Preserve both real transitions.
    // One new admission per tick preserves started_tick as building ID.
    std::array<Event,site_count+1> events{};
    unsigned event_count{};
#endif
#ifdef PG_STONE_TOOL_BENEFIT_PROBE
    std::array<tools::Tool,2> implements{};
#endif
#ifdef PG_D1000_RESEARCH_PROBE
    // Set by the occupation pass and consumed by advance on the same tick.
    mutable std::uint64_t pending_builder{};
    mutable std::uint16_t pending_slot{0xFFFF};
#endif
};
inline unsigned completed_huts(const State& s) noexcept {
    unsigned n=0;for(unsigned k=0;k<site_count;++k)
        n+=kind_at(k)==hut&&s.sites[k].stage==Stage::complete;
    return n;
}
inline unsigned housing_demand(const World& w,const State& s) noexcept {
    const auto living=static_cast<unsigned>(w.descendant_count+2);
    auto capacity=completed_huts(s)*housing_capacity;
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    // An already funded project also satisfies planning demand.
    for(unsigned i=0;i<site_count;++i)
        if(kind_at(i)==hut&&s.sites[i].stage==Stage::building)capacity+=housing_capacity;
#endif
    return living>capacity?living-capacity:0;
}

inline std::uint16_t location(const Citizen& c) noexcept {
    return static_cast<std::uint16_t>(std::size_t(c.y)*width+c.x);
}
inline int active(const State& s) noexcept {
    for(unsigned k=0;k<site_count;++k) if(s.sites[k].stage==Stage::building) return int(k);
    return -1;
}
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
inline int project_for(const State& s,std::uint64_t actor) noexcept {
    if(actor<3)return -1;
    for(unsigned i=0;i<site_count;++i)
        if(s.sites[i].stage==Stage::building&&s.sites[i].builder==actor)return int(i);
    return -1;
}
inline bool distinct_projects(const State& s) noexcept {
    for(unsigned i=0;i<site_count;++i){
        const auto& a=s.sites[i];
        if(a.stage==Stage::empty)continue;
        if(!a.started||(a.stage==Stage::building&&a.builder<3))return false;
        for(unsigned j=0;j<i;++j){
            const auto& b=s.sites[j];
            if(b.stage==Stage::empty)continue;
            if(a.tile==b.tile||a.started==b.started||
               (a.builder&&a.builder==b.builder))return false;
        }
    }
    return true;
}
#endif
inline bool occupied(const State& s,std::uint16_t tile) noexcept {
    for(const auto& b:s.sites) if(b.stage!=Stage::empty&&b.tile==tile) return true;
    return false;
}
inline bool near_completed_hut(const State& s,const Citizen& c) noexcept {
    for(unsigned j=0;j<site_count;++j) {
        const auto& home=s.sites[j];
        if(kind_at(j)==hut&&home.stage==Stage::complete&&
           std::abs(int(c.x)-int(home.tile%width))+std::abs(int(c.y)-int(home.tile/width))<=8) return true;
    }
    return false;
}
#ifdef PG_IRRIGATION_PROBE
inline constexpr unsigned irrigation_target=24,irrigation_source_reserve=24;
inline bool channel_adjacent(std::uint16_t a,std::uint16_t b) noexcept {
    return std::abs(int(a%width)-int(b%width))+std::abs(int(a/width)-int(b/width))==1;
}
// Stable lowest-water adjacent completed field; never select unrelated tiles.
inline int thirsty_field(const World& w,const State& s,std::uint16_t source) noexcept {
    int best=-1;unsigned lowest=irrigation_target;
    for(unsigned i=0;i<field_count;++i) {
        const auto k=field_slot(i);const auto& plot=s.sites[k];
        if(plot.stage!=Stage::complete||plot.tile>=w.tiles.size()||
           !channel_adjacent(source,plot.tile)) continue;
        if(w.tiles[plot.tile].water<lowest) {lowest=w.tiles[plot.tile].water;best=int(k);}
    }
    return best;
}
#endif
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
inline bool buildable_surface(const World& w,std::size_t tile) noexcept;
inline bool store_endpoint(const World& w,unsigned tile) noexcept {
    return buildable_surface(w,tile)&&(!w.movement_sanctuary||
        !founder_policy::contains(*w.movement_sanctuary,tile%width,tile/width));
}
// Reuse the current housing/workplace catchment and existing planning
// capacity. No extra buildings or changed yields are introduced.
inline constexpr unsigned construction_local_radius=8,field_planning_capacity=4;
template<Kind K,unsigned Count,unsigned PerSite>
inline bool additional_local_site_needed(const World& w,const State& s,unsigned slot,unsigned tile) noexcept {
    if(slot>=site_count||kind_at(slot)!=K||!store_endpoint(w,tile))return false;
    std::array<unsigned,Count> positions{};
    std::array<bool,Count> enabled{};
    unsigned selected=Count,n=0;
    for(unsigned i=0;i<site_count;++i){
        if(kind_at(i)!=K)continue;
        if(n>=Count)return false;
        const auto& site=s.sites[i];
        if(i==slot)selected=n;
        positions[n]=site.tile;
        enabled[n]=(site.stage==Stage::complete||site.stage==Stage::building)&&store_endpoint(w,site.tile);
        ++n;
    }
    if(n!=Count||selected==Count||enabled[selected])return false;
    const auto before=local_demand::coverage<Count,PerSite>(w,positions,enabled,construction_local_radius);
    positions[selected]=tile;enabled[selected]=true;
    return local_demand::coverage<Count,PerSite>(w,positions,enabled,construction_local_radius)>before;
}
// Same physical place matcher, restricted to the candidate's resident
// catchment. Funded homes count as future capacity, never as paid output.
inline unsigned housing_pressure_at(const World& w,const State& s,unsigned tile) noexcept {
    if(!store_endpoint(w,tile))return 0;
    std::array<unsigned,1+extra_huts> positions{};
    std::array<bool,1+extra_huts> enabled{};
    unsigned n=0;
    for(unsigned i=0;i<site_count;++i){
        if(kind_at(i)!=hut)continue;
        const auto& site=s.sites[i];
        positions[n]=site.tile;
        enabled[n]=(site.stage==Stage::complete||site.stage==Stage::building)&&store_endpoint(w,site.tile);
        ++n;
    }
    unsigned required=0;
    const auto supplied=local_demand::coverage<1+extra_huts,housing_capacity>(
        w,positions,enabled,construction_local_radius,tile,&required);
    return career::shortage_bps(required,supplied);
}
inline bool store_near(const Citizen& c,unsigned tile) noexcept {
    return std::abs(int(c.x)-int(tile%width))+std::abs(int(c.y)-int(tile/width))<=1;
}
// A bounded bipartite flow: aggregate residents by reachable store mask,
// then allocate coverage against independent capacities. Residual edges
// permit reassignment when a later group has fewer accessible choices.
// No resident is counted twice; no heap scratch or RNG is used.
inline std::array<unsigned,store_count> store_targets(const World& w,const State& s,
        bool planning=false,unsigned prospective=store_count,unsigned tile=0) noexcept {
    static_assert(store_count<=8,"bounded demand mask");
    constexpr unsigned masks=1u<<store_count;
    constexpr unsigned source=0,first_store=masks,sink=masks+store_count,nodes=sink+1;
    std::array<unsigned,store_count> positions{};
    std::array<bool,store_count> enabled{};
    for(unsigned i=0;i<store_count;++i){
        const auto& site=s.sites[store_slot(i)];
        positions[i]=i==prospective?tile:site.tile;
        enabled[i]=(i==prospective||site.stage==Stage::complete||
                    (planning&&site.stage==Stage::building))&&store_endpoint(w,positions[i]);
    }
    std::array<unsigned,masks> demand{};
    const auto count=[&](const Citizen& c) noexcept {
        if(!c.health||c.x>=width||c.y>=height||!store_endpoint(w,location(c)))return;
        unsigned mask=0;
        for(unsigned i=0;i<store_count;++i)
            if(enabled[i]&&store_near(c,positions[i]))mask|=1u<<i;
        // Demand beyond the sum of every capacity cannot improve flow.
        constexpr auto cap=store_count*storage::rules::capacity;
        if(mask)demand[mask]=std::min(cap,demand[mask]+storage::rules::coverage);
    };
    for(const auto& c:w.founders)count(c);
    for(std::size_t i=0;i<w.descendant_count;++i)count(w.descendants[i]);
    std::array<std::array<unsigned,nodes>,nodes> remaining{};
    for(unsigned m=1;m<masks;++m){
        remaining[source][m]=demand[m];
        for(unsigned i=0;i<store_count;++i)
            if(m&(1u<<i))remaining[m][first_store+i]=storage::rules::capacity;
    }
    for(unsigned i=0;i<store_count;++i)
        if(enabled[i])remaining[first_store+i][sink]=storage::rules::capacity;
    for(;;){
        std::array<unsigned,nodes> parent{},queue{};
        parent.fill(nodes);parent[source]=source;queue[0]=source;
        unsigned read=0,write=1;
        while(read<write&&parent[sink]==nodes){
            const auto from=queue[read++];
            for(unsigned to=0;to<nodes;++to)
                if(remaining[from][to]&&parent[to]==nodes){
                    parent[to]=from;queue[write++]=to;
                    if(to==sink)break;
                }
        }
        if(parent[sink]==nodes)break;
        unsigned units=storage::rules::capacity;
        for(unsigned v=sink;v!=source;v=parent[v])units=std::min(units,remaining[parent[v]][v]);
        for(unsigned v=sink;v!=source;v=parent[v]){
            remaining[parent[v]][v]-=units;remaining[v][parent[v]]+=units;
        }
    }
    std::array<unsigned,store_count> targets{};
    for(unsigned i=0;i<store_count;++i)targets[i]=remaining[sink][first_store+i];
    return targets;
}
inline bool additional_store_needed(const World& w,const State& s,unsigned tile,
                                   unsigned index=1) noexcept {
    const auto& first=s.sites[store];
    if(index==0||index>=store_count||first.stage!=Stage::complete||
       !store_endpoint(w,first.tile)||!store_endpoint(w,tile))return false;
    const auto before=store_targets(w,s,true);
    const auto after=store_targets(w,s,true,index,tile);
    unsigned a=0,b=0;
    for(unsigned i=0;i<store_count;++i){a+=before[i];b+=after[i];}
    return b>a;
}
#endif
// Shared physical demand conditions: both new construction and resumption
// evaluate the current need at the prospective site.
inline bool site_needed_at(const World& w,const State& s,unsigned k,const Citizen& c) noexcept {
    if(k>=site_count||c.x>=width||c.y>=height) return false;
    const auto tile=location(c);const auto& stock=w.tiles[tile];
    // Some legacy profiles have no resource-dependent site demand.
    (void)stock;
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    if(k!=store&&kind_at(k)==store){
        const auto stage=s.sites[k].stage;
        if(stage!=Stage::empty&&stage!=Stage::abandoned)return false;
        const auto& bp=blueprints[store];
        if(stage==Stage::empty&&(occupied(s,tile)||stock.wood<bp.wood||stock.stone<bp.stone))return false;
        // Do not resurvey identical vacant slots for the same worker.
        if(stage==Stage::empty)
            for(unsigned i=1;i<store_index(k);++i)
                if(s.sites[store_slot(i)].stage==Stage::empty)return false;
        if(!additional_store_needed(w,s,tile,store_index(k)))return false;
    }
#endif
    if(k>=kind_count&&kind_at(k)==hut){
        if(stock.food<12||stock.water<12||!near_completed_hut(s,c))return false;
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
        if(!additional_local_site_needed<hut,1+extra_huts,housing_capacity>(w,s,k,tile))return false;
#else
        if(!housing_demand(w,s))return false;
#endif
    }
#ifdef PG_AGRICULTURE_PROBE
    if(kind_at(k)==field&&(stock.food<14||stock.water<12||(!w.descendant_count&&stock.food>48)||
                 !near_completed_hut(s,c))) return false;
#ifdef PG_MULTI_FIELD_PROBE
    if(kind_at(k)==field&&k!=field) {
        unsigned established=0;
        for(unsigned i=0;i<field_count;++i)
            established+=s.sites[field_slot(i)].stage==Stage::complete;
        // Provisional planning demand, not a population cap or guaranteed yield.
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
        if(!established||stock.food>48||
           !additional_local_site_needed<field,field_count,field_planning_capacity>(w,s,k,tile))return false;
#else
        if(!established||w.descendant_count+2<=4*established||stock.food>48) return false;
#endif
    }
#endif
#endif
#ifdef PG_IRRIGATION_PROBE
    if(k==channel) {
        if(stock.water<=irrigation_source_reserve||thirsty_field(w,s,tile)<0) return false;
    }
#endif
#ifdef PG_LIVESTOCK_PROBE
    if(kind_at(k)==enclosure) {
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
        // Additional pens require a local established farm and unmet
        // geographic coverage. Already funded sites count for planning.
        if(k!=enclosure){
            const auto index=enclosure_index(k);
            if(s.sites[enclosure].stage!=Stage::complete)return false;
            if(s.sites[k].stage==Stage::empty)
                for(unsigned i=1;i<index;++i)
                    if(s.sites[enclosure_slot(i)].stage==Stage::empty)return false;
            bool local_farm=false;
            for(unsigned i=0;i<field_count;++i){
                const auto& plot=s.sites[field_slot(i)];
                if(plot.stage==Stage::complete&&
                   std::abs(int(c.x)-int(plot.tile%width))+std::abs(int(c.y)-int(plot.tile/width))<=8)
                    local_farm=true;
            }
            if(!local_farm)return false;
            for(unsigned i=0;i<enclosure_count;++i){
                if(i==index)continue;
                const auto& pen=s.sites[enclosure_slot(i)];
                if((pen.stage==Stage::complete||pen.stage==Stage::building)&&
                   std::abs(int(c.x)-int(pen.tile%width))+std::abs(int(c.y)-int(pen.tile/width))<=8)
                    return false;
            }
        }
#endif
        bool farm=false;
        for(unsigned i=0;i<field_count;++i) farm|=s.sites[field_slot(i)].stage==Stage::complete;
        if(!farm||!w.descendant_count||stock.food<24||stock.water<24||!near_completed_hut(s,c)) return false;
    }
#endif
    return true;
}
// Evaluate the exact admission rule at a prospective location without moving a citizen.
inline bool buildable_surface(const World& w,std::size_t tile) noexcept {
    if(tile>=w.tiles.size())return false;
#ifdef PG_PHYSICAL_SURFACE_PROBE
    if(w.surface_rules)
        return w.surface_rules==physical_surface_rules_id&&
               w.tiles[tile].surface==Surface::land&&w.tiles[tile].water_body_id==0;
#endif
    return true;
}
inline bool can_start_at(const World& w,const discovery::State& research,const State& s,
                         unsigned owner,unsigned k,const Citizen& c) noexcept {
#ifdef PG_D1000_RESEARCH_PROBE
    if(!founder_policy::may_work(c,w.tick)||!site_needed_at(w,s,k,c)) return false;
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    if(project_for(s,c.id)>=0||discovery::is_researcher(research,c.id)||
       discovery::inside_sanctuary(c,w.movement_sanctuary))return false;
#endif
    (void)owner;
#else
    if(owner>=w.founders.size()||!site_needed_at(w,s,k,c)) return false;
#endif
    const auto& bp=blueprints[kind_at(k)];
    const auto tile=location(c);
    if(!buildable_surface(w,tile))return false;
    const auto& stock=w.tiles[tile];
    return s.sites[k].stage==Stage::empty&&!occupied(s,tile)&&
        discovery::available(c)&&
#ifdef PG_D1000_RESEARCH_PROBE
        discovery::actor_knows(research,c,bp.knowledge)&&
#else
        (research.known[owner]&discovery::tech_bit(bp.knowledge))&&
#endif
        stock.wood>=bp.wood&&stock.stone>=bp.stone;
}
#ifdef PG_LIVESTOCK_PROBE
inline constexpr std::uint64_t resume_cooldown=600;
inline bool can_resume_at(const World& w,const discovery::State& research,const State& s,
                          unsigned owner,unsigned k,const Citizen& c) noexcept {
#ifdef PG_D1000_RESEARCH_PROBE
    if(!founder_policy::may_work(c,w.tick)||k>=site_count||discovery::economy_paused(research)) return false;
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    if(project_for(s,c.id)>=0||discovery::is_researcher(research,c.id)||
       discovery::inside_sanctuary(c,w.movement_sanctuary))return false;
#else
    if(active(s)>=0)return false;
#endif
    (void)owner;
#else
    if(owner>=w.founders.size()||k>=site_count||active(s)>=0||discovery::economy_paused(research)) return false;
#endif
    const auto& site=s.sites[k];const auto& bp=blueprints[kind_at(k)];
    // Only genuine, unfinished paid projects may resume. Empty records,
    // completed structures and abandoned test placeholders cannot qualify.
    if(site.stage!=Stage::abandoned||!site.started||site.last_work<site.started||
       site.finished<site.last_work||site.finished>w.tick||w.tick-site.finished<resume_cooldown||
       site.tile>=w.tiles.size()||!buildable_surface(w,site.tile)||
       site.work>=bp.work||c.x>=width||c.y>=height||
       location(c)!=site.tile||!discovery::available(c)||
#ifdef PG_D1000_RESEARCH_PROBE
       !discovery::actor_knows(research,c,bp.knowledge)) return false;
#else
       !(research.known[owner]&discovery::tech_bit(bp.knowledge))) return false;
#endif
    const auto& stock=w.tiles[site.tile];
    return stock.food>=12&&stock.water>=12&&site_needed_at(w,s,k,c);
}
#endif
inline bool can_start(const World& w,const discovery::State& research,const State& s,
                      unsigned owner,unsigned k) noexcept {
    return owner<w.founders.size()&&can_start_at(w,research,s,owner,k,w.founders[owner]);
}
inline unsigned completed(const State& s) noexcept {
    unsigned total=0;for(const auto& site:s.sites) total+=site.stage==Stage::complete;return total;
}
inline Event progress(World& w,[[maybe_unused]] const discovery::State& research,State& s,unsigned k) noexcept {
    if(!w.tick||k>=site_count||s.sites[k].stage!=Stage::building)return {};
        auto& site=s.sites[k];
#ifdef PG_D1000_RESEARCH_PROBE
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
        Citizen* actor=site.builder?discovery::find_mortal(w,site.builder):&w.founders[site.owner];
#else
        const Citizen* actor=site.builder?discovery::find_mortal(w,site.builder):&w.founders[site.owner];
#endif
        if(!actor) {
            site.stage=Stage::abandoned;site.finished=w.tick;site.builder=0;
            return {EventKind::abandoned,static_cast<std::uint8_t>(kind_at(unsigned(k))),site.tile,0};
        }
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
        auto& c=*actor;
#else
        const auto& c=*actor;
#endif
#else
        const auto& c=w.founders[site.owner];
#endif
        if(discovery::available(c)&&location(c)==site.tile
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
           &&founder_policy::may_work(c,w.tick)&&!discovery::is_researcher(research,c.id)&&
           !discovery::inside_sanctuary(c,w.movement_sanctuary)&&
           career::work_time::can_credit(c.career_time,unsigned(career::registry::Role::builder),w.tick)
#endif
           ) {
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
            // Credit only an actual admitted construction action, including
            // tool crafting that consumes stone instead of adding progress.
            const auto apply=[&]() noexcept {
#endif
            site.last_work=w.tick;
#ifdef PG_STONE_TOOL_BENEFIT_PROBE
            const auto required=blueprints[kind_at(unsigned(k))].work;
#ifdef PG_D1000_RESEARCH_PROBE
            auto& tool=site.builder?site.implement:s.implements[site.owner];
            const bool stone=site.builder?discovery::actor_knows(research,c,discovery::stone_tools)
                :(research.known[site.owner]&discovery::tech_bit(discovery::stone_tools))!=0;
#else
            auto& tool=s.implements[site.owner];
            const bool stone=(research.known[site.owner]&discovery::tech_bit(discovery::stone_tools))!=0;
#endif
#ifdef PG_LAB_TECHNOLOGY_EVIDENCE
            const auto work_before=site.work;
            const auto stone_before=w.tiles[site.tile].stone;
            const auto durability_before=tool.remaining;
#endif
            const auto units=tools::work(tool,w.tiles[site.tile].stone,site.work,required,stone);
            site.work=static_cast<std::uint8_t>(site.work+units);
#ifdef PG_LAB_TECHNOLOGY_EVIDENCE
            if(technology_effects::tool_sink) {
                const auto retained=technology_effects::retained(research,c,discovery::stone_tools);
                technology_effects::tool_sink(technology_effects::tool_context,{
                    w.tick,c.id,retained.community,site.tile,retained.level,work_before,
                    site.work,stone_before,w.tiles[site.tile].stone,durability_before,
                    tool.remaining,stone});
            }
#endif
#else
            ++site.work;
#endif
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
                return true;
            };
            if(!career::registry::admit_paid_task(career::registry::Role::builder,c,w.tick,apply))return {};
#endif
            if(site.work==blueprints[kind_at(unsigned(k))].work) {
                site.stage=Stage::complete;site.finished=w.tick;
#ifdef PG_D1000_RESEARCH_PROBE
                site.builder=0;
#endif
                return {EventKind::completed,static_cast<std::uint8_t>(kind_at(unsigned(k))),site.tile,c.id};
            }
        } else if(w.tick-site.last_work>=600) {
            site.stage=Stage::abandoned;site.finished=w.tick;
#ifdef PG_D1000_RESEARCH_PROBE
            site.builder=0;
#endif
            return {EventKind::abandoned,static_cast<std::uint8_t>(kind_at(unsigned(k))),site.tile,c.id};
        }
        return {};
}
inline Event admit_next(World& w,const discovery::State& research,State& s) noexcept {
#ifdef PG_D1000_RESEARCH_PROBE
    const auto pending_id=s.pending_builder;
    const auto pending_slot=s.pending_slot;
    s.pending_builder=0;s.pending_slot=0xFFFF;
#endif
#ifdef PG_LIVESTOCK_PROBE
    // Prefer finishing paid work over starting a new project. A different
    // qualified local founder can take responsibility without buying it twice.
    for(unsigned i=0;i<2;++i) for(unsigned j=0;j<site_count;++j) {
        const auto& c=w.founders[i];
        if(!can_resume_at(w,research,s,i,j,c)) continue;
        auto& site=s.sites[j];
        site.owner=static_cast<std::uint8_t>(i);
        site.stage=Stage::building;site.finished=0;site.last_work=w.tick;
        return {EventKind::resumed,static_cast<std::uint8_t>(kind_at(j)),site.tile,c.id};
    }
#endif
    // Stable small catalog and founder order; no population-wide scan.
    for(unsigned i=0;i<2;++i) for(unsigned j=0;j<site_count;++j) {
        if(!can_start(w,research,s,i,j)) continue;
        const auto tile=location(w.founders[i]);auto& stock=w.tiles[tile];const auto& bp=blueprints[kind_at(j)];
        stock.wood-=bp.wood;stock.stone-=bp.stone;
        s.sites[j]={Stage::building,tile,static_cast<std::uint8_t>(i),0,w.tick,0,w.tick};
        return {EventKind::started,static_cast<std::uint8_t>(kind_at(j)),tile,w.founders[i].id};
    }
#ifdef PG_D1000_RESEARCH_PROBE
    if(pending_id&&pending_slot<site_count) {
        auto* mortal=discovery::find_mortal(w,pending_id);
#ifdef PG_LIVESTOCK_PROBE
        if(mortal&&can_resume_at(w,research,s,0,pending_slot,*mortal)) {
            auto& site=s.sites[pending_slot];
            const auto assign=[&]() noexcept {
                site.owner=0;site.stage=Stage::building;site.finished=0;site.last_work=w.tick;
                site.builder=pending_id;return true;
            };
            if(career::registry::admit_project(career::registry::Role::builder,*mortal,w.tick,assign))
                return {EventKind::resumed,static_cast<std::uint8_t>(kind_at(pending_slot)),site.tile,pending_id};
        }
#endif
        if(mortal&&can_start_at(w,research,s,0,pending_slot,*mortal)) {
            const auto tile=location(*mortal);auto& stock=w.tiles[tile];
            const auto& bp=blueprints[kind_at(pending_slot)];
            const auto assign=[&]() noexcept {
                stock.wood=static_cast<std::uint16_t>(stock.wood-bp.wood);
                stock.stone=static_cast<std::uint16_t>(stock.stone-bp.stone);
                s.sites[pending_slot]={Stage::building,tile,0,0,w.tick,0,w.tick};
                s.sites[pending_slot].builder=pending_id;return true;
            };
            if(career::registry::admit_project(career::registry::Role::builder,*mortal,w.tick,assign))
                return {EventKind::started,static_cast<std::uint8_t>(kind_at(pending_slot)),tile,pending_id};
        }
    }
#endif
    return {};
}
inline Event advance(World& w,const discovery::State& research,State& s) noexcept {
    if(!w.tick)return {};
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    s.event_count=0;
    Event representative{};
    const auto record=[&](Event event) noexcept {
        if(event.kind==EventKind::none)return;
        s.events[s.event_count++]=event;
        if(representative.kind==EventKind::none)representative=event;
    };
    // Each pre-existing project advances once, in stable site order.
    // Admission runs last; a new project never gets free same-tick progress.
    for(unsigned i=0;i<site_count;++i)
        if(s.sites[i].stage==Stage::building)record(progress(w,research,s,i));
    record(admit_next(w,research,s));
    return representative;
#else
    const auto k=active(s);
    if(k>=0){
#ifdef PG_D1000_RESEARCH_PROBE
        s.pending_builder=0;s.pending_slot=0xFFFF;
#endif
        return progress(w,research,s,unsigned(k));
    }
    return admit_next(w,research,s);
#endif
}
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
// Called after all mortality and before checkpoint/observer capture.
// Paid materials and accumulated work stay with the abandoned building.
// A future qualified builder can resume using the existing cooldown.
inline bool reconcile_builders(const World& w,State& s) noexcept {
    if(s.event_count>s.events.size())return false;
    for(unsigned i=0;i<site_count;++i){
        auto& site=s.sites[i];
        if(site.stage!=Stage::building)continue;
        if(site.builder<3)return false;
        if(const auto* worker=live_citizen(w,site.builder);worker&&worker->health)continue;
        if(!w.tick||site.last_work>w.tick||s.event_count>=s.events.size())return false;
        site.stage=Stage::abandoned;site.finished=w.tick;site.builder=0;
        s.events[s.event_count++]={EventKind::abandoned,static_cast<std::uint8_t>(kind_at(i)),site.tile,0};
    }
    return true;
}
#endif
inline void discard_pending(State& s) noexcept {
#ifdef PG_D1000_RESEARCH_PROBE
    s.pending_builder=0;s.pending_slot=0xFFFF;
#else
    (void)s;
#endif
}
}
