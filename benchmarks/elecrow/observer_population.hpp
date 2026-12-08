#pragma once
#include "../../core/world.hpp"
#include <algorithm>
namespace genesis::observer {
// Read-only projection of the currently resident history. Does not invent
// milestones or change mortality. Future external archive must supply its
// full lifetime counters rather than treating the resident tail as totals.
inline constexpr unsigned death_cause_count=6;
inline constexpr std::array<const char*,death_cause_count> death_labels{{
    "Starvation","Dehydration","Old age","Fatal birth","Disease","Parent childbirth"
}};
inline const char* cause_label(DeathCause cause) noexcept {
    const auto value=unsigned(cause);
    return value>=1&&value<=death_cause_count?death_labels[value-1]:"Unknown";
}
struct PopulationStats {
    std::size_t founders{},descendants{},deaths{},live_births{},fatal_births{},created{},unknown{};
    std::uint64_t lost_gestations{};
    std::size_t pregnancies{};
    std::array<unsigned,5> stages{};
    std::array<unsigned,death_cause_count> causes{};
    // Recorded deaths after live arrival (birth or creation); age at death.
    std::array<unsigned,5> death_stages{};
    unsigned infant_starvation{},infant_dehydration{};
};
inline PopulationStats population_stats(const World& w) noexcept {
    PopulationStats p{};
    p.founders=w.founders.size();
    p.descendants=std::min(w.descendant_count,w.descendants.size());
    p.deaths=std::min(w.archive_count,w.archive.size());
    p.pregnancies=w.pregnancy_count;p.lost_gestations=w.lost_gestations;
    for(std::size_t i=0;i<p.descendants;++i){
        const auto& c=w.descendants[i];
        ++p.stages[unsigned(life_stage(c,w.tick))];
        p.created+=founder_created(c);
    }
    for(std::size_t i=0;i<p.deaths;++i){
        const auto cause=unsigned(w.archive[i].cause);
        if(cause>=1&&cause<=death_cause_count)++p.causes[cause-1];
        else ++p.unknown;
        const auto& record=w.archive[i];
        p.created+=founder_created(record.citizen);
        if(record.cause!=DeathCause::childbirth){
            const auto stage=unsigned(life_stage(record.citizen,record.death_tick));
            ++p.death_stages[stage];
            if(stage==unsigned(LifeStage::infant)){
                p.infant_starvation+=record.cause==DeathCause::starvation;
                p.infant_dehydration+=record.cause==DeathCause::dehydration;
            }
        }
    }
    p.fatal_births=p.causes[unsigned(DeathCause::childbirth)-1];
    // Resident history only: created adults are arrivals, not births.
    p.live_births=p.descendants+p.deaths-p.fatal_births-p.created;
    return p;
}
// Stable lookup: a new death must not change which citizen is inspected.
inline const DeathRecord* death_by_id(const World& w,std::uint64_t id) noexcept {
    if(id<3)return nullptr;
    const auto count=std::min(w.archive_count,w.archive.size());
    for(std::size_t i=0;i<count;++i)
        if(w.archive[i].citizen.id==id)return &w.archive[i];
    return nullptr;
}
inline constexpr unsigned deaths_per_page=5;
inline std::size_t death_pages(std::size_t count) noexcept {
    return count?1+(count-1)/deaths_per_page:1;
}
// Newest first. Existing immutable records are the source of truth.
inline const DeathRecord* death_at(const World& w,std::size_t page,unsigned row) noexcept {
    const auto count=std::min(w.archive_count,w.archive.size());
    if(page>=death_pages(count)||row>=deaths_per_page)return nullptr;
    const auto offset=page*deaths_per_page+row;
    return offset<count?&w.archive[count-1-offset]:nullptr;
}
}
