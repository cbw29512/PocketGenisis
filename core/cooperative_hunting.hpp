#pragma once
#include "animal_tracking.hpp"
#include "multi_field.hpp"
#include "material_tools.hpp"
namespace genesis::cooperative_hunting {
inline constexpr unsigned version=1;
enum class Kind : unsigned { prepare=0, harvest=1 };
struct Receipt {
    std::uint64_t tick{},actor{},helper{},community{},helper_community{};
    unsigned tile{},level{},helper_level{},species{},animals_before{},animals_after{},meat_before{},meat_after{},
             tool_before{},tool_after{},stone_before{},stone_after{};
    Kind kind{};
};
using Sink=void(*)(void*,const Receipt&) noexcept;
inline Sink sink=nullptr;
inline void* context=nullptr;
inline Sink tool_sink=nullptr;
inline void* tool_context=nullptr;
inline void record(const Receipt& r) noexcept {
    if(sink)sink(context,r);
    if(tool_sink)tool_sink(tool_context,r);
}
inline technology_effects::Retained qualified(const World& w,const discovery::State& research,
        const multi_field::State& farms,const Citizen& c,const founder_policy::Sanctuary* sanctuary,
        std::uint64_t effective_tick) noexcept {
    if(!founder_policy::may_work(c,w.tick)||!discovery::available(c)||is_ill(c)||
       !land_walkable(w,c.x,c.y)||discovery::inside_sanctuary(c,sanctuary)||
       discovery::is_researcher(research,c.id)||multi_field::has_primary(farms,c.id)||
       !career::work_time::can_credit(c.career_time,unsigned(career::registry::Role::hunter),effective_tick))return {};
    const auto* holder=discovery::holder_at(research,c.id);
    if(!holder||!(holder->known&discovery::tech_bit(discovery::cooperative_hunting)))return {};
    return technology_effects::retained(research,c,discovery::cooperative_hunting);
}
inline unsigned pressure(const World& w,const construction::State& sites,const storage::State& stores,
        const wildlife::Wildlife& wild,const Citizen& worker,const founder_policy::Sanctuary* sanctuary) noexcept {
    const auto tile=construction::location(worker);
    if(tile>=w.tiles.size()||wild.developed[tile]||w.tiles[tile].food||wild.tiles[tile].meat||
       !wildlife::prey_available(wild.tiles[tile]))return 0;
    unsigned need=0;
    for(std::size_t i=0;i<w.descendant_count;++i){
        const auto& c=w.descendants[i];
        if(!c.health||c.hunger<12||c.carried.food||distance_between(worker,c)>1||
           !land_walkable(w,c.x,c.y)||discovery::inside_sanctuary(c,sanctuary)||
           !forager::food_shortage(w,sites,stores,wild,c))continue;
        need=std::max(need,unsigned(c.hunger)*100);
    }
    return need;
}
struct Offer {unsigned pressure{},level{};};
inline Offer offer(const World& w,const discovery::State& research,const construction::State& sites,
        const storage::State& stores,const multi_field::State& farms,const wildlife::Wildlife& wild,
        const Citizen& c,const founder_policy::Sanctuary* sanctuary) noexcept {
    if(w.tick==UINT64_MAX)return {};
    const auto retained=qualified(w,research,farms,c,sanctuary,w.tick+1);
    if(!retained.level)return {};
    const auto tile=construction::location(c);
    const auto& book=wild.raw_hides.tools;
    if(!material_tools::available(book,tile,w.tiles[tile].stone))return {};
    const auto need=pressure(w,sites,stores,wild,c,sanctuary);
    if(!need)return {};
    for(std::size_t i=0;i<w.descendant_count;++i){
        const auto& other=w.descendants[i];
        if(other.id!=c.id&&other.x==c.x&&other.y==c.y&&
           qualified(w,research,farms,other,sanctuary,w.tick+1).level)
            return {need,retained.level};
    }
    return {};
}
struct Claims {
    std::array<std::uint64_t,descendant_capacity> ids{};
    unsigned count{};
    bool add(std::uint64_t id) noexcept {
        if(!id||count>=ids.size())return false;
        for(unsigned i=0;i<count;++i)if(ids[i]==id)return false;
        ids[count++]=id;return true;
    }
};
inline bool prepare(World& w,const discovery::State& research,const construction::State& sites,
        const storage::State& stores,const multi_field::State& farms,wildlife::Wildlife& wild,Citizen& c,
        const founder_policy::Sanctuary* sanctuary) noexcept {
    const auto retained=qualified(w,research,farms,c,sanctuary,w.tick);
    if(!retained.level||!pressure(w,sites,stores,wild,c,sanctuary))return false;
    const auto tile=construction::location(c);auto& stock=w.tiles[tile];auto& book=wild.raw_hides.tools;
    if(book.remaining[tile]||!stock.stone)return false;
    const unsigned before=stock.stone;
    return career::registry::admit_paid_task(career::registry::Role::hunter,c,w.tick,[&]() noexcept {
        // Existing generic local implement owner. No new fabrication model.
        if(!material_tools::craft(book,tile,stock.stone))return false;
        c.action=Action::gather;
        record({w.tick,c.id,0,retained.community,0,tile,retained.level,0,
            unsigned(wildlife::species_count),0,0,wild.tiles[tile].meat,wild.tiles[tile].meat,
            0,book.remaining[tile],before,stock.stone,Kind::prepare});
        return true;
    });
}
inline bool hunt(World& w,const discovery::State& research,const construction::State& sites,
        const storage::State& stores,const multi_field::State& farms,wildlife::Wildlife& wild,
        wildlife::Totals& totals,Citizen& a,Citizen& b,const founder_policy::Sanctuary* sanctuary) noexcept {
    if(!w.tick||a.id==b.id||a.x!=b.x||a.y!=b.y)return false;
    const auto ra=qualified(w,research,farms,a,sanctuary,w.tick),rb=qualified(w,research,farms,b,sanctuary,w.tick);
    if(!ra.level||!rb.level||!pressure(w,sites,stores,wild,a,sanctuary))return false;
    const auto tile=construction::location(a);auto& h=wild.raw_hides;auto& book=h.tools;
    if(!book.remaining[tile]||book.custodian[tile]||h.cooperative_hunt_uses==UINT64_MAX)return false;
    auto next=wild.tiles[tile];auto next_totals=totals;harvest::Receipt removal{};
    if(!wildlife::harvest_prey(next,next_totals,&removal))return false;
    // Check the actual hide ledger before any tool or animal debit.
    if(!hides::valid(h,w.tick)||w.tick>UINT64_MAX-hides::lifetime||
       h.produced>UINT64_MAX-hides::yield[removal.species])return false;
    const unsigned old_tool=book.remaining[tile],old_meat=wild.tiles[tile].meat,stone=w.tiles[tile].stone;
    return career::registry::admit_paid_pair(career::registry::Role::hunter,a,b,w.tick,[&]() noexcept {
        if(!material_tools::use(book,tile))return false;
        ++h.cooperative_hunt_uses;wild.tiles[tile]=next;totals=next_totals;
        // Wild harvest evidence uses the existing survival-clock
        // convention; completed action time is raw tick + 1.
        removal.tick=w.tick-1;removal.actor=a.id;removal.tile=tile;removal.source=harvest::Source::wild;
        harvest::record(removal);hides::record(h,tile,removal.species,removal.tick);
        a.action=b.action=Action::gather;
        record({w.tick,a.id,b.id,ra.community,rb.community,tile,ra.level,rb.level,
            unsigned(removal.species),removal.animals_before,removal.animals_after,old_meat,next.meat,
            old_tool,book.remaining[tile],stone,stone,Kind::harvest});
        return true;
    });
}
// Every worker independently selected this shared D100 opportunity in
// survival. Stable claims survive mortality compaction; do not recruit or
// pay any helper whose actual choice was another action.
inline void commit(World& w,const discovery::State& research,const construction::State& sites,
        const storage::State& stores,const multi_field::State& farms,wildlife::Wildlife& wild,
        wildlife::Totals& totals,const Claims& claims,const founder_policy::Sanctuary* sanctuary) noexcept {
    if(!claims.count)return;
    hides::expire(wild.raw_hides,w.tick);
    std::bitset<std::size_t(width)*height> worked;
    for(unsigned i=0;i<claims.count;++i){
        const auto slot=live_slot(w,claims.ids[i]);if(slot<2||slot>=live_capacity)continue;
        auto& first=w.descendants[slot-2];
        if(!qualified(w,research,farms,first,sanctuary,w.tick).level)continue;
        const auto tile=construction::location(first);
        if(worked[tile])continue;
        // Preparation is a separate single paid task. It never grants a
        // helper credit or removes prey. Only an actual pair can harvest.
        if(!wild.raw_hides.tools.remaining[tile]){
            if(prepare(w,research,sites,stores,farms,wild,first,sanctuary))worked.set(tile);
            continue;
        }
        for(unsigned j=i+1;j<claims.count;++j){
            const auto other=live_slot(w,claims.ids[j]);if(other<2||other>=live_capacity)continue;
            auto& second=w.descendants[other-2];
            if(hunt(w,research,sites,stores,farms,wild,totals,first,second,sanctuary)){
                worked.set(tile);break;
            }
        }
    }
}
}
