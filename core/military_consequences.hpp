#pragma once
#ifndef PG_LAB_MVP_WIRING_EXPERIMENT
#error "Strategic consequences require the unified laboratory profile"
#endif
#include "military_deployment.hpp"
#include "injury_runtime.hpp"
#include "late_hazard_mortality.hpp"
#include <memory>

namespace genesis::military::consequences {
// Fictional simulation effects only. No historical casualty rates,
// physical weapon effects or defaults are inferred by the runtime.
inline constexpr unsigned version=4;
inline constexpr std::uint64_t domain=UINT64_C(0x5741524546464543);
inline constexpr std::uint64_t event_tag=UINT64_C(1)<<61;
struct Policy {
    std::uint16_t winning_harm{},losing_harm{},departure{};
    std::array<std::uint8_t,10> damage{},impairment{};
    std::uint32_t protection_bp{}; // explicit abstract game modifier
};
inline bool valid(const Policy& p) noexcept {
    if(!p.winning_harm||!p.losing_harm||
       unsigned(p.winning_harm)+p.departure>=1000||
       unsigned(p.losing_harm)+p.departure>=1000||!p.damage.front())return false;
    for(unsigned i=0;i<p.damage.size();++i)
        if(p.damage[i]>100||p.impairment[i]>injury::maximum_impairment||
           (i&&(p.damage[i]<p.damage[i-1]||p.impairment[i]<p.impairment[i-1])))return false;
    return true;
}
enum class Effect : std::uint8_t { fit,wounded,deceased,departed,impaired };
struct Row {
    std::uint64_t actor{};
    std::uint16_t roll{},raw{};
    std::uint8_t before{},after{};
    Effect effect{};
    std::uint8_t impairment_before{},impairment_after{};
    std::uint16_t harm_faces{};
};
struct Record {std::uint64_t decision{};Policy policy{};};
struct Book {
    std::vector<Record> records;std::vector<Row> rows;
    history_cursor::Cursor retired_records{},retired_rows{};
    // Fit, wounded, deceased, departed, impaired. Only retired outcomes;
    // resident rows remain the authoritative source for the live suffix.
    std::array<std::uint64_t,5> retired_outcomes{};
};
inline constexpr std::size_t wire_limit=76+deployment::limit*(8+6+20+4+8+4+5+2);
inline std::pair<unsigned,unsigned> draw(std::uint64_t seed,std::uint64_t decision,
        std::uint64_t actor) noexcept {
    Rng root{seed^domain};Rng event{root.next()^decision};Rng rng{event.next()^actor};
    std::uint32_t roll{},raw{};rng.bounded(1000,roll);rng.bounded(1000,raw);
    return {roll,raw};
}
inline Row outcome(std::uint64_t seed,const deployment::Record& d,
        const deployment::Member& m,unsigned health,const Policy& p,unsigned prior_impairment=0) noexcept {
    const auto dice=draw(seed,d.decision,m.actor);
    Row row{m.actor,static_cast<std::uint16_t>(dice.first),0,
        static_cast<std::uint8_t>(health),static_cast<std::uint8_t>(health),Effect::fit};
    row.impairment_before=row.impairment_after=static_cast<std::uint8_t>(prior_impairment);
    const auto base=m.organization==d.winner?p.winning_harm:p.losing_harm;
    // Existing uncertain-probability law retains at least one possible
    // harm face; protection never grants categorical immunity.
    const auto reduction=std::int64_t(p.protection_bp)*m.protection_before;
    const auto exposure=technology_effects::signed_exposure(true,technology_effects::Die::d1000,
        static_cast<probability::BasisPoints>(base*10),-reduction);
    const auto harm=exposure.effective_faces;
    row.harm_faces=static_cast<std::uint16_t>(harm);
    if(dice.first<harm){
        row.raw=static_cast<std::uint16_t>(dice.second);
        const auto hit=injury::resolve({injury::Source::warfare,health,
            p.damage[dice.second/100],false,false});
        row.after=static_cast<std::uint8_t>(hit.health_after);
        row.effect=row.after?Effect::wounded:Effect::deceased;
        if(row.after&&p.impairment[dice.second/100]){
            row.effect=Effect::impaired;
            row.impairment_after=static_cast<std::uint8_t>(
                injury::accumulate_impairment(prior_impairment,p.impairment[dice.second/100]));
        }
    }else if(dice.first<unsigned(harm)+p.departure)row.effect=Effect::departed;
    return row;
}
inline bool valid(const Book& b,const deployment::Book& deployed,std::uint64_t seed) noexcept {
    if(b.records.size()>deployed.records.size()||b.rows.size()>deployment::limit||
       !history_cursor::valid(b.retired_records)||!history_cursor::valid(b.retired_rows)||
       b.retired_records.count!=deployed.retired_records.count||
       b.retired_rows.count!=deployed.retired_members.count)return false;
    std::uint64_t outcomes=0;
    for(const auto n:b.retired_outcomes){
        if(n>b.retired_rows.count-outcomes)return false;
        outcomes+=n;
    }
    if(outcomes!=b.retired_rows.count)return false;
    std::size_t offset=0;
    for(std::size_t i=0;i<b.records.size();++i){
        const auto& r=b.records[i];const auto& d=deployed.records[i];
        if(r.decision!=d.decision||!valid(r.policy)||d.offset!=deployed.retired_members.count+offset||
           offset>b.rows.size()||d.count>b.rows.size()-offset||
           offset>deployed.members.size()||d.count>deployed.members.size()-offset)return false;
        for(unsigned j=0;j<d.count;++j){
            const auto& row=b.rows[offset+j];const auto& m=deployed.members[offset+j];
            if(!row.before||row.before>100||row.impairment_before>injury::maximum_impairment)return false;
            const auto e=outcome(seed,d,m,row.before,r.policy,row.impairment_before);
            if(row.actor!=e.actor||row.roll!=e.roll||row.raw!=e.raw||
               row.after!=e.after||row.effect!=e.effect||
               row.impairment_after!=e.impairment_after||row.harm_faces!=e.harm_faces)return false;
        }
        offset+=d.count;
    }
    return offset==b.rows.size();
}
// Buffer the existing injury evidence while staging. A failed downstream
// sink poisons the enclosing runtime rather than silently repeating it.
struct Buffer {
    std::vector<injury::runtime::Evidence> rows;
    injury::runtime::Sink previous{injury::runtime::sink};
    void* previous_context{injury::runtime::context};
    static bool capture(void* self,const injury::runtime::Evidence& e) noexcept {
        try{static_cast<Buffer*>(self)->rows.push_back(e);return true;}
        catch(...){return false;}
    }
    Buffer() noexcept {injury::runtime::sink=capture;injury::runtime::context=this;}
    ~Buffer(){injury::runtime::sink=previous;injury::runtime::context=previous_context;}
    bool flush() const noexcept {
        for(const auto& e:rows)if(!previous||!previous(previous_context,e))return false;
        return true;
    }
};
// Run only after project claims have expired: the common archive owner
// can compact living slots. Stage on heap only for an actual event.
inline bool apply(Book& b,const deployment::Book& deployed,const strategic::Book& decisions,
        World& w,equipment::Stock& stock,injury::runtime::Registry& wounds,
        const Policy& p,const founder_policy::Sanctuary* eden) noexcept {
    if(project_labor::active||!eden||!founder_policy::valid(*eden)||!valid(p)||
       !deployment::valid(deployed,decisions,w.seed,w.tick,w.next_citizen_id)||
       !valid(b,deployed,w.seed)||b.records.size()>=deployed.records.size()||
       !equipment::valid_custody(stock,w)||!injury::runtime::valid(wounds,w)||
       !portable::valid_ledger(w)||w.archive_count>history_capacity||
       w.descendant_count>history_capacity-w.archive_count)return false;
    const auto& d=deployed.records[b.records.size()];
    if(d.tick!=w.tick||d.decision>=event_tag||d.count>deployment::limit-b.rows.size())return false;
    try{
        auto next=std::make_unique<World>(w);
        auto inventory=std::make_unique<equipment::Stock>(stock);
        auto recovery=wounds;
        std::vector<Row> rows;rows.reserve(d.count);
        auto proof=std::make_unique<hazard_death::HazardFatalities>();
        Buffer evidence;
        bool fatal=false;
        for(unsigned i=0;i<d.count;++i){
            const auto& m=deployed.members[d.offset-deployed.retired_members.count+i];
            const auto slot=live_slot(*next,m.actor);
            if(slot<2||slot>=live_capacity)return false;
            auto& c=next->descendants[slot-2];
            if(c.military_service.organization!=m.organization||
               c.military_service.last_action!=w.tick||!command::ready(*next,c,*eden)||
               c.military_service.training!=m.training||
               effective_score(c,c.strength,w.tick,Capability::strength)!=m.strength||
               effective_score(c,c.endurance,w.tick,Capability::endurance)!=m.endurance)return false;
            if(m.protection_asset){
                const auto* armor=equipment::find(*inventory,m.protection_asset);
                if(m.protection_after?(!armor||armor->holder!=c.id||
                    armor->kind!=equipment::Kind::protective||armor->condition!=m.protection_after):
                    bool(armor))return false;
            }
            if(!injury::valid_impairment(c.impairment,c.id,c.birth_tick,w.tick))return false;
            const auto row=outcome(w.seed,d,m,c.health,p,c.impairment.percent);
            if(row.effect==Effect::departed){
                auto service=c.military_service;
                if(!military::service::end(service,w.tick,military::service::Status::deserted)||
                   !equipment::finish_service(*inventory,*next,c,service,eden))return false;
            }
            rows.push_back(row);
        }
        // Finish living departures before any lethal health mutation.
        for(const auto& row:rows){
            if(row.effect!=Effect::wounded&&row.effect!=Effect::deceased&&
               row.effect!=Effect::impaired)continue;
            const auto slot=live_slot(*next,row.actor);
            const auto admit=[&](const World& world,const Citizen& c,std::uint64_t event,
                    const injury::Receipt& hit) noexcept {
                return injury::runtime::Admit{recovery}(world,c,event,hit,row.raw);
            };
            if(!proof->apply(*next,slot-2,event_tag|d.decision,injury::Source::warfare,
                    unsigned(row.before-row.after),true,eden,admit))return false;
            if(row.effect==Effect::impaired){
                auto& c=next->descendants[slot-2];
                if(!injury::commit_impairment(c.impairment,c.id,c.birth_tick,w.tick,
                        event_tag|d.decision,p.impairment[row.raw/100])||
                   c.impairment.percent!=row.impairment_after)return false;
            }
            fatal|=row.effect==Effect::deceased;
        }
        if(fatal&&!hazard_death::finalize_late(*next,*proof))return false;
        if(!equipment::reconcile_deaths(*inventory,*next,eden)||
           !injury::runtime::finish(recovery,*next)||
           !injury::runtime::valid(recovery,*next)||!portable::valid_ledger(*next))return false;
        b.records.reserve(b.records.size()+1);b.rows.reserve(b.rows.size()+rows.size());
        if(!evidence.flush()){wounds.service_fault=true;return false;}
        w=std::move(*next);stock=std::move(*inventory);wounds=std::move(recovery);
        for(const auto& row:rows)b.rows.push_back(row);
        b.records.push_back({d.decision,p});return true;
    }catch(...){return false;}
}
}
