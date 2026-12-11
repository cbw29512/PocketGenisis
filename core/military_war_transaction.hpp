#pragma once
#include "military_war_cost.hpp"
#include "military_guard.hpp"
#include "late_hazard_mortality.hpp"
#include "injury_runtime.hpp"

namespace genesis::military::war {
enum class Status : std::uint8_t { no_war,applied,failed };
struct Batch {
    escalation::Assessment assessment{};
    std::uint64_t event{};
    std::size_t size{};
    std::array<Row,descendant_capacity> rows{};
};
struct Scratch {
    Batch batch{};
    readiness::Roster roster{};
    std::bitset<descendant_capacity> participants{};
};
// The host caller must reserve all canonical war/participant/personality
// receipts and discard a failed tick, as with other late hazards.
// No runtime caller is enabled until this durable sink is integrated.
template<class Reserve>
inline Status execute(World& w,const discovery::State& knowledge,
        const construction::State& sites,multi_field::State& farms,
        const housing::State& homes,equipment::Book& stock,hides::Store& materials,
        injury::runtime::Registry& wounds,unsigned first,unsigned second,
        const founder_policy::Sanctuary* sanctuary,Scratch& scratch,
        const Reserve& reserve) noexcept {
    static_assert(noexcept(reserve(std::declval<const Batch&>())),
        "war history reservation must be noexcept");
    auto& batch=scratch.batch;batch.size=0;batch.event=0;
    batch.assessment=escalation::assess(w,knowledge,sites,farms,homes,stock,first,second,sanctuary);
    const auto& a=batch.assessment;
    if(!a.accepted)return Status::no_war;
    batch.event=event_id(a.incident);
    if(!batch.event||w.archive_count>w.archive.size()||
       w.descendant_count>w.archive.size()-w.archive_count||
       w.pregnancy_count>w.pregnancies.size()||
       wounds.service_fault)return Status::failed;
    // Earlier hazard phases can have killed other ledger owners this
    // tick. Their death-close receipts belong to the common finish()
    // phase; validate each living participant's wound ledger below,
    // without requiring that earlier deaths have already been closed.
    scratch.participants.reset();
    for(const auto side:{a.proposed.a,a.proposed.b}){
        const auto current=readiness::capture(w,knowledge,sites,farms,homes,stock,
            side.polity,sanctuary,0,&scratch.roster,true);
        if(!current.valid||current.strength!=side.strength||
           current.ready!=scratch.roster.size)return Status::failed;
        for(std::size_t i=0;i<scratch.roster.size;++i){
            const auto& member=scratch.roster.members[i];
            const auto slot=live_slot(w,member.pixel);
            if(slot<2||slot>=live_capacity||slot-2>=w.descendant_count||
               scratch.participants[slot-2]||batch.size>=batch.rows.size())return Status::failed;
            auto& row=batch.rows[batch.size];
            if(!plan_member(w,member,a,batch.event,row))return Status::failed;
            scratch.participants.set(slot-2);++batch.size;
            if(row.hit.outcome!=injury::Outcome::injured)continue;
            const auto at=injury::runtime::find(wounds,member.pixel);
            injury::runtime::TransactionLedger staged{};
            if(at!=wounds.patients.end()&&at->pixel==member.pixel)
                staged=injury::runtime::stage(*at);
            unsigned hp=member.health;
            if(!injury::admit_wound(staged,hp,member.pixel,batch.event,w.tick,
                row.hit,raw_damage(row.severity),injury::runtime::natural_row,0,
                injury::runtime::rule)||hp!=row.hit.health_after)return Status::failed;
        }
    }
    if(!batch.size||!reserve(batch))return Status::failed;
    const auto fail=[&]() noexcept {wounds.service_fault=true;return Status::failed;};
    // Pay actual duty and wear before casualties can invalidate custody.
    for(std::size_t i=0;i<batch.size;++i){
        const auto& row=batch.rows[i];const auto slot=live_slot(w,row.member.pixel);
        if(slot<2||slot>=live_capacity||!charge(w,w.descendants[slot-2],stock,row,sanctuary))return fail();
    }
    hazard_death::HazardFatalities proof{};
    bool fatal=false;
    for(std::size_t i=0;i<batch.size;++i){
        const auto& row=batch.rows[i];const auto slot=live_slot(w,row.member.pixel);
        if(slot<2||slot>=live_capacity||
           w.descendants[slot-2].health!=row.hit.health_before)return fail();
        if(!row.hit.damage)continue;
        if(!proof.apply(w,slot-2,batch.event,injury::Source::warfare,row.hit.damage,
            true,sanctuary,[&](const World& world,const Citizen& patient,std::uint64_t id,
                 const injury::Receipt& hit) noexcept {
                return injury::runtime::Admit{wounds}(world,patient,id,hit,raw_damage(row.severity));
            },DeathEventKind::strategic_warfare))return fail();
        fatal|=!row.hit.health_after;
    }
    if(fatal&&!hazard_death::finalize_late(w,proof))return fail();
    for(std::size_t i=0;i<batch.size;++i){
        const auto& r=batch.rows[i].experience;
        if(!r.valid)continue;
        const auto slot=live_slot(w,r.source.pixel_id);
        if(slot<2||slot>=live_capacity)return fail();
        auto& c=w.descendants[slot-2];
        if(c.personality!=r.before||c.personality_sequence+1!=r.source.sequence)return fail();
        c.personality=r.after;c.personality_sequence=r.source.sequence;
        c.personality_tick=w.tick;
    }
    if(fatal&&!equipment::reconcile_deaths(stock,w))return fail();
    // Settle earlier dead workshop holders before validating live exits.
    if(!material_tools::reconcile_custodians(materials.tools,w))return fail();
    for(std::size_t i=0;i<batch.size;++i){
        const auto& row=batch.rows[i];if(!row.deserted)continue;
        const auto slot=live_slot(w,row.member.pixel);
        if(slot<2||slot>=live_capacity||row.hit.damage||!row.desertion_roll||
           row.desertion_roll>row.desertion_faces||
           !admission::end_service(w,w.descendants[slot-2],stock,materials,
                service::Status::deserted,[]() noexcept{return true;},row.condition_after))return fail();
    }
    // Strategic duty earns the same grade review as ordinary guard duty.
    // Resolve all casualties and exits first: no posthumous promotion or
    // promotion of a deserter, and no new command appointment here.
    for(std::size_t i=0;i<batch.size;++i){
        const auto& row=batch.rows[i];
        if(!row.hit.health_after||row.deserted)continue;
        const auto slot=live_slot(w,row.member.pixel);
        if(slot<2||slot>=live_capacity||slot-2>=w.descendant_count)return fail();
        auto& c=w.descendants[slot-2];
        if(c.military_service.status!=service::Status::active||
           c.military_service.last_action!=w.tick||
           c.military_service.duty!=row.duty_after)return fail();
        (void)guard::review(c,w.tick);
    }
    // Rebuild hostility from new actual violent encounters, not a retry
    // of the consumed trigger. State is already in the checkpoint codec.
    farms.hostility[food_barter::pair_index(first,second)]={};
    return Status::applied;
}
}
