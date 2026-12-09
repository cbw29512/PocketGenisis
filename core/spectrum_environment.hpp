#pragma once
#include "spectrum_impact.hpp"
#include "shelter_condition.hpp"
#include "wildlife.hpp"
#include "exceptional_fall.hpp"

namespace genesis::spectrum_environment {
// Actual environmental state, not an additional event or a mortality roll.
// Same provisional half-stock law and exact footprint as the existing
// physical catastrophe debit. Animals subsequently feed through their normal owner.
struct ShelterDebit {
    std::uint64_t building{},wear_before{},wear_after{};
    unsigned slot{},tile{},before{},after{};
};
struct Batch {
    std::uint64_t tick{};
    std::array<ShelterDebit,construction::site_count> rows{};
    unsigned size{};
};
inline bool apply(const World& w,const construction::State& sites,
        infrastructure::Shelters& conditions,wildlife::Wildlife& wild,
        exceptional::Event& event,Batch& batch) noexcept {
    if(batch.tick||batch.size||event.kind!=exceptional::Kind::spectrum_stock_impact||
       event.tick!=w.tick||!event.impact.size||event.impact.size>event.impact.rows.size()||
       !infrastructure::valid_shelters(conditions,sites,w.tick))return false;
    const auto proposal=event_spectrum::schedule(w.seed,annual_world::year_at(w.tick));
    if(!spectrum_impact::admitted(proposal)||proposal.tick!=w.tick)return false;
    const auto damage=spectrum_impact::damage_percent(proposal.severity);
    const auto count=event.impact.size;
    std::uint64_t lost=0;
    // Check all physical rows and the cumulative budget before mutation.
    for(unsigned i=0;i<count;++i){
        auto& row=event.impact.rows[i];
        if(row.tile>=wild.tiles.size()||(i&&event.impact.rows[i-1].tile>=row.tile))return false;
        const auto stock=wild.tiles[row.tile].forage_stock;
        if(stock>wildlife::forage::limit)return false;
        row.forage_before=stock;
        row.forage_after=stock-(row.protected_tile?0:impact_stock::debit(stock,damage));
        lost+=row.forage_before-row.forage_after;
    }
    if(lost>UINT64_MAX-wild.forage_cleared)return false;
    // Stage the entire bounded shelter subset; real repair/age counters
    // and permanent building identities are preserved.
    auto staged=conditions;
    unsigned used=0;
    for(unsigned k=0;k<sites.sites.size();++k){
        const auto& site=sites.sites[k];
        if(construction::kind_at(k)!=construction::hut||site.stage!=construction::Stage::complete)continue;
        const auto end=event.impact.rows.begin()+count;
        const auto at=std::lower_bound(event.impact.rows.begin(),end,unsigned(site.tile),
            [](const spectrum_impact::TileDebit& row,unsigned tile){return row.tile<tile;});
        if(at==end||at->tile!=site.tile||at->protected_tile)continue;
        auto& next=staged[k];const auto& old=conditions[k];
        if(!site.started||site.tile>=w.tiles.size()||
           !infrastructure::damage(next,site,impact_stock::debit(old.remaining,damage)))
            return false;
        batch.rows[used++]={site.started,old.wear,next.wear,k,unsigned(site.tile),old.remaining,next.remaining};
    }
    if(!infrastructure::valid_shelters(staged,sites,w.tick))return false;
    // Commit exactly once. Cleared includes all actual non-consumption
    // rooted stock removal, whether development or disaster.
    for(unsigned i=0;i<count;++i){
        const auto& row=event.impact.rows[i];
        wild.tiles[row.tile].forage_stock=static_cast<std::uint16_t>(row.forage_after);
    }
    wild.forage_cleared+=lost;conditions=staged;
    batch.tick=w.tick;batch.size=used;return true;
}
}
