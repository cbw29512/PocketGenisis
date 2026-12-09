#pragma once
#ifndef PG_LAB_MVP_WIRING_EXPERIMENT
#error "Strategic deployment belongs to the unified lab profile"
#endif
#include "military_strategic.hpp"

namespace genesis::military::deployment {
// Paid strategic commitment, not an applied war. The result identifies
// the contest; injury, peace and other consequences are separate owners.
inline constexpr unsigned version=5;
inline constexpr std::size_t limit=history_capacity;
struct Member {
    std::uint64_t actor{},organization{},asset{};
    std::uint16_t before{},after{};
    std::uint8_t grade{},food{},water{};
    std::uint64_t duty_before{},duty_after{};
    // Actual source of the held water portion, not an infection or
    // a new exposure. Ordinary consumption remains the sole owner.
    std::uint64_t food_until{},water_burden{};
    std::uint16_t water_source_plus_one{},tile{};
    std::array<std::uint16_t,disease_count> immunity{};
    std::array<std::uint8_t,disease_count> resistance{};
    std::uint64_t training{},protection_asset{};
    std::uint16_t protection_before{},protection_after{};
    std::uint8_t strength{},endurance{};
};
struct Policy {
    std::uint32_t person{},condition{},wear{};
    std::uint32_t physical{},training{},training_cap{},protective_wear{};
};
inline bool valid(const Policy& p) noexcept {
    return p.person&&p.condition&&p.wear&&p.wear<=UINT16_MAX&&
        bool(p.training)==bool(p.training_cap)&&p.protective_wear<=UINT16_MAX;
}
struct Record {
    std::uint64_t decision{},tick{},winner{},strength_a{},strength_b{};
    std::uint32_t offset{},count{};
    std::uint16_t roll_a{},roll_b{},tie{};
    Policy policy{};
};
struct Book {
    std::vector<Record> records;std::vector<Member> members;
    history_cursor::Cursor retired_records{},retired_members{};
    std::uint64_t retired_decision{},retired_tick{};
};
inline constexpr std::size_t wire_limit=52+limit*(5*8+2*4+3*2+3*4+5*8+2*2+3+2*8+2*2+3*disease_count+4*4+2*8+2*2+2);
inline bool add_strength(std::uint64_t& total,const Member& m,const Policy& p) noexcept {
    const auto add=[&](std::uint64_t n) noexcept {
        if(total>contest::max_strength||n>contest::max_strength-total)return false;
        total+=n;return true;
    };
    return add(p.person)&&add(std::uint64_t(p.condition)*m.before)&&
        add(std::uint64_t(p.physical)*(unsigned(m.strength)+m.endurance))&&
        add(std::uint64_t(p.training)*std::min(m.training,std::uint64_t(p.training_cap)));
}
inline bool valid(const Book& book,const strategic::Book& decisions,
        std::uint64_t seed,std::uint64_t tick,std::uint64_t next_id) noexcept {
    if(book.records.size()>limit||book.members.size()>limit||
       !history_cursor::valid(book.retired_records)||!history_cursor::valid(book.retired_members)||
       book.retired_records.count>book.retired_members.count||
       book.retired_records.count>decisions.retired||
       bool(book.retired_records.count)!=bool(book.retired_decision)||
       bool(book.retired_records.count)!=bool(book.retired_tick)||
       bool(book.retired_members.count)!=bool(book.retired_records.count)||
       book.retired_decision>decisions.retired||book.retired_records.count>book.retired_decision||
       book.retired_tick>decisions.retired_tick||book.retired_tick>tick||
       book.retired_members.count>UINT32_MAX||
       book.members.size()>UINT32_MAX-book.retired_members.count)return false;
    std::size_t offset=0;
    std::uint64_t last_tick=book.retired_tick,last_decision=book.retired_decision;
    for(const auto& r:book.records){
        const auto* source=strategic::entry(decisions,r.decision);
        if(!source||r.decision<=last_decision||
           !r.tick||r.tick<last_tick||r.tick>tick||r.offset!=book.retired_members.count+offset||
           !r.count||r.count>book.members.size()-offset||!valid(r.policy))return false;
        const auto& d=source->decision;
        if(!strategic::approved(d)||r.tick!=d.tick)return false;
        std::uint64_t a=0,b=0,previous=0;
        for(unsigned i=0;i<r.count;++i){
            const auto& m=book.members[offset+i];
            if(m.actor<=previous||m.actor<3||m.actor>=next_id||!m.asset||!m.before||
               m.after!=(m.before>r.policy.wear?m.before-r.policy.wear:0)||
               m.grade>=service::grade_count||!m.training||m.strength>100||m.endurance>100||
               bool(m.protection_asset)!=bool(m.protection_before)||
               (m.protection_asset&&(!r.policy.protective_wear||m.protection_asset==m.asset))||
               m.protection_after!=(m.protection_before>r.policy.protective_wear?
                   m.protection_before-r.policy.protective_wear:0)||
               !m.food||m.food>3||
               m.water!=1||m.food_until<=r.tick||!m.water_source_plus_one||
               m.water_source_plus_one>std::size_t(width)*height||m.tile>=std::size_t(width)*height||
               m.duty_before==UINT64_MAX||m.duty_after!=m.duty_before+1||
               (m.organization!=d.initiator&&m.organization!=d.defender)||
               !add_strength(m.organization==d.initiator?a:b,m,r.policy))return false;
            for(unsigned k=0;k<disease_count;++k)
                if(m.immunity[k]>disease_rules[k].immunity||m.resistance[k]>100)return false;
            for(unsigned j=0;j<i;++j){
                const auto& other=book.members[offset+j];
                if(other.asset==m.asset||other.protection_asset==m.asset||
                   (m.protection_asset&&(other.asset==m.protection_asset||
                    other.protection_asset==m.protection_asset)))return false;
            }
            previous=m.actor;
        }
        if(!a||a!=r.strength_a||b!=r.strength_b)return false;
        const auto result=contest::resolve(seed,r.decision,{d.initiator,a},{d.defender,b});
        if(result.winner!=r.winner||result.roll_a!=r.roll_a||
           result.roll_b!=r.roll_b||result.tie_roll!=r.tie)return false;
        offset+=r.count;last_tick=r.tick;last_decision=r.decision;
    }
    return offset==book.members.size();
}
struct Staged {Member receipt{};service::Book service{};std::size_t slot{};};
// Recheck the fresh authority and every physical participant before
// touching any state. All memory is reserved before the shared action
// and condition debits; both sides pay, even if the contest is lost.
template<class Farms>
inline bool commit(Book& book,const strategic::Book& decisions,equipment::Stock& stock,
        World& w,const discovery::State& knowledge,const construction::State& sites,
        const Farms& farms,const housing::State& homes,unsigned source,unsigned target,
        const Policy& policy,const founder_policy::Sanctuary* eden) noexcept {
    if(!eden||!founder_policy::valid(*eden)||!valid(policy)||!project_labor::active||
       source>=strategic::offices||target>=strategic::offices||source==target||
       !strategic::valid(decisions,w.seed,w.tick,w.next_citizen_id)||
       !valid(book,decisions,w.seed,w.tick,w.next_citizen_id)||
       book.records.size()>=limit||!equipment::valid_custody(stock,w))return false;
    const auto& d=decisions.latest[source*strategic::offices+target];
    if(!strategic::approved(d)||d.tick!=w.tick||d.id<=book.retired_decision||
       (!book.records.empty()&&book.records.back().decision>=d.id))return false;
    const auto& a=food_council::at(farms,source);const auto& b=food_council::at(farms,target);
    const auto* chair=live_citizen(w,a.chair);const auto* defender=live_citizen(w,b.chair);
    if(!chair||!defender||a.store!=d.initiator||b.store!=d.defender||
       a.chair!=d.chair||a.since!=d.term||a.formed!=d.serial||
       !mandate::authorized(w,knowledge,sites,farms,homes,*chair,source,eden)||
       !polity::current_authority(w,knowledge,sites,farms,homes,*defender,b.store,eden)||
       strategic::ceasefire(decisions,a.store,b.store,w.tick)||
       food_council::active_compact(w,knowledge,sites,farms,source,target,eden))return false;
    std::vector<Staged> staged;
    Record result{};result.decision=d.id;result.tick=w.tick;result.policy=policy;
    try{
        staged.reserve(stock.count);
        for(unsigned i=0;i<stock.count;++i){
            const auto& asset=stock.assets[i];
            if(asset.kind!=equipment::Kind::primitive||!asset.holder||
               (asset.organization!=a.store&&asset.organization!=b.store))continue;
            const auto slot=live_slot(w,asset.holder);
            if(slot<2||slot>=live_capacity)return false;
            const auto& person=w.descendants[slot-2];
            if(!command::ready(w,person,*eden))continue;
            Staged row{};
            if(!labor::prepare(w,person,false,eden,row.service))continue;
            row.slot=slot;
            row.receipt={person.id,asset.organization,asset.id,asset.condition,
                static_cast<std::uint16_t>(asset.condition>policy.wear?asset.condition-policy.wear:0),
                static_cast<std::uint8_t>(person.military_service.grade),person.carried.food,person.carried.water,
                person.military_service.duty,row.service.duty,
                person.carried.food_until,person.carried.water_source_burden,
                person.carried.water_source_plus_one,static_cast<std::uint16_t>(unsigned(person.y)*width+person.x)};
            for(unsigned k=0;k<disease_count;++k){
                row.receipt.immunity[k]=person.diseases[k].immunity;
                row.receipt.resistance[k]=person.diseases[k].resistance;
            }
            row.receipt.training=person.military_service.training;
            row.receipt.strength=static_cast<std::uint8_t>(
                effective_score(person,person.strength,w.tick,Capability::strength));
            row.receipt.endurance=static_cast<std::uint8_t>(
                effective_score(person,person.endurance,w.tick,Capability::endurance));
            if(policy.protective_wear){
                for(unsigned k=0;k<stock.count;++k){
                    const auto& protection=stock.assets[k];
                    if(protection.holder!=person.id||protection.kind!=equipment::Kind::protective)continue;
                    row.receipt.protection_asset=protection.id;
                    row.receipt.protection_before=protection.condition;
                    row.receipt.protection_after=static_cast<std::uint16_t>(
                        protection.condition>policy.protective_wear?
                        protection.condition-policy.protective_wear:0);
                    break;
                }
            }
            if(!add_strength(asset.organization==a.store?result.strength_a:result.strength_b,
                              row.receipt,policy))return false;
            staged.push_back(row);
        }
        if(!result.strength_a||staged.size()>limit-book.members.size()||
           staged.size()>UINT32_MAX-book.retired_members.count-book.members.size())return false;
        std::sort(staged.begin(),staged.end(),[](const Staged& x,const Staged& y) noexcept {
            return x.receipt.actor<y.receipt.actor;
        });
        book.members.reserve(book.members.size()+staged.size());
        book.records.reserve(book.records.size()+1);
    }catch(...){return false;}
    const auto outcome=contest::resolve(w.seed,d.id,{a.store,result.strength_a},
                                        {b.store,result.strength_b});
    if(!outcome.winner)return false;
    result.winner=outcome.winner;result.roll_a=outcome.roll_a;
    result.roll_b=outcome.roll_b;result.tie=outcome.tie_roll;
    result.offset=static_cast<std::uint32_t>(book.retired_members.count+book.members.size());
    result.count=static_cast<std::uint32_t>(staged.size());
    // Unique actor and asset ownership was checked before staging. No
    // population compaction, allocating operation or external callback here.
    for(const auto& row:staged){
        auto& person=w.descendants[row.slot-2];
        person.military_service=row.service;project_labor::used(w,person.id);
        equipment::spend_condition(stock,*equipment::find(stock,row.receipt.asset),policy.wear);
        if(row.receipt.protection_asset)
            equipment::spend_condition(stock,*equipment::find(stock,row.receipt.protection_asset),policy.protective_wear);
        book.members.push_back(row.receipt);
    }
    book.records.push_back(result);
    return true;
}
}
