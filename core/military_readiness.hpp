#pragma once
#include "military_admission.hpp"
#include "military_contest.hpp"

namespace genesis::military::readiness {
inline constexpr unsigned version=1;
// A transient, event-time force snapshot, not another population or
// equipment owner. Scores are provisional abstract strength units.
struct Snapshot {
    bool valid{};
    std::uint64_t organization{},tick{},active{},ready{},strength{};
    std::uint64_t training{},duty{},condition{},food{},water{};
    std::array<std::uint64_t,service::grade_count> grades{};
    std::uint64_t appointed{};
    bool requested_ready{}; // Derived from this exact roster, never inferred from count.
    contest::Side side() const noexcept {
        return valid?contest::Side{organization,strength}:contest::Side{};
    }
};
// Optional caller-owned roster. The aggregate and participant identities
// are produced by one eligibility pass; no second independently computed army.
// Only size is authoritative, and remains zero on any failed validation.
struct Member {
    std::uint64_t pixel{},asset{},organization{},term{};
    unsigned strength{},health{},condition{};
    unsigned food{},water{},water_source{};
    // Preserve the full physical pollution burden from portable custody.
    std::uint64_t water_burden{},food_until{};
};
struct Roster {
    std::array<Member,descendant_capacity> members{};
    std::size_t size{};
};
inline Snapshot capture(const World& w,const discovery::State& knowledge,
        const construction::State& sites,const multi_field::State& farms,
        const housing::State& homes,const equipment::Book& stock,
        std::uint64_t organization,const founder_policy::Sanctuary* sanctuary,
        std::uint64_t requested_member=0,Roster* roster=nullptr,bool strategic=false) noexcept {
    if(roster)roster->size=0;
    if(!organization||!w.tick||w.descendant_count>descendant_capacity||
       (sanctuary&&!founder_policy::valid(*sanctuary))||
       !admission::valid_custody(w,stock))return {};
    const construction::Site* station=nullptr;
    for(unsigned i=0;i<construction::store_count;++i){
        const auto& office=food_council::at(farms,i);
        if(office.store!=organization||!office.chair)continue;
        const auto* chair=live_citizen(w,office.chair);
        if(!chair)continue;
        // A defender need not grant an offensive recruitment mandate.
        if(polity::authority_term(w,knowledge,sites,farms,homes,*chair,
                organization,sanctuary).organization!=organization)continue;
        station=&sites.sites[construction::store_slot(i)];break;
    }
    if(!station||station->tile>=w.tiles.size())return {};
    Snapshot out{};out.organization=organization;out.tick=w.tick;
    const auto add=[](std::uint64_t& to,std::uint64_t amount) noexcept {
        if(amount>UINT64_MAX-to)return false;
        to+=amount;return true;
    };
    for(unsigned i=0;i<stock.count;++i){
        const auto& asset=stock.assets[i];
        if(!asset.holder||asset.organization!=organization)continue;
        const auto* c=live_citizen(w,asset.holder);
        if(!c||!c->health||!valid_military_service(*c,w.tick))return {};
        const auto& b=c->military_service;
        ++out.active;
        if(b.command_since)++out.appointed;
        if((strategic&&(!labor::eligible(w,*c,sanctuary)||asset.changed_tick>=w.tick||
                       b.duty==UINT64_MAX||b.training>=UINT64_MAX-b.duty))||
           c->health>100||is_ill(*c)||biological_age_years(*c,w.tick)<18||
           !b.training||asset.kind!=equipment::Kind::basic||!asset.producer||
           !asset.production_community||asset.condition<=1||
           !portable::ration_ready(*c,w.tick)||!land_walkable(w,c->x,c->y)||
           (sanctuary&&founder_policy::contains(*sanctuary,c->x,c->y))||
           workplace_responsibility::distance(*c,*station)>workplace_responsibility::local_radius||
           polity::membership(w,sites,farms,homes,*c).polity!=organization)continue;
        // One contribution per uniquely held actual load. No equipment
        // or rank multiplier without qualified effects; health/condition
        // reduce effective physical readiness. One ready person retains
        // positive strength even at the minimum nonzero physical score.
        const auto physical=effective_score(*c,c->strength,w.tick,Capability::strength);
        if(!physical||physical>100)continue;
        const auto strength=std::max(1u,physical*unsigned(c->health)*unsigned(asset.condition)/10000u);
        if(strength>contest::max_strength-out.strength||
           !add(out.training,b.training)||!add(out.duty,b.duty)||
           !add(out.condition,asset.condition)||!add(out.food,c->carried.food)||
           !add(out.water,c->carried.water))return {};
        if(roster){
            if(out.ready>=roster->members.size())return {};
            roster->members[out.ready]={c->id,asset.id,organization,b.terms,
                strength,c->health,asset.condition,c->carried.food,c->carried.water,
                c->carried.water_source_plus_one,c->carried.water_source_burden,c->carried.food_until};
        }
        out.strength+=strength;++out.ready;++out.grades[unsigned(b.grade)];
        if(requested_member&&c->id==requested_member)out.requested_ready=true;
    }
    if(roster)roster->size=static_cast<std::size_t>(out.ready);
    out.valid=true;return out;
}
}
