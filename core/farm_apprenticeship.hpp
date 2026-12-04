#pragma once
// Included after agriculture and irrigation are defined. Reuse the actual
// crop task and lesson mask rather than granting knowledge for proximity.
namespace genesis::apprenticeship {
inline constexpr int local_radius=3;
inline constexpr std::uint64_t lookahead=8;
inline int distance(const Citizen& c,std::uint16_t tile) noexcept {
    return std::abs(int(c.x)-int(tile%width))+std::abs(int(c.y)-int(tile/width));
}
template<class Farms>
inline bool seek(const World& w,Citizen& c,const discovery::State& research,
                 const construction::State& sites,const Farms& farms,
                 std::uint64_t chosen,unsigned selected) noexcept {
    if(c.id<3||life_stage(c,w.tick)<LifeStage::adult||c.farming_lessons==7||
       !discovery::available(c)||c.hunger>6||c.thirst>6)return false;
    int best=local_radius+1;unsigned destination=0;
    for(unsigned i=0;i<construction::field_count;++i){
        if(chosen&&i!=selected)continue;
        const auto slot=construction::field_slot(i);
        const auto& plot=sites.sites[slot];
        if(plot.stage!=construction::Stage::complete||plot.tile>=w.tiles.size())continue;
        const auto d=distance(c,plot.tile);
        if(d>=best)continue;
        auto task=agriculture::task(w,sites,farms.crops[i],w.tick+1,slot);
        if(task==agriculture::Task::none&&!chosen)
            task=agriculture::task(w,sites,farms.crops[i],w.tick+lookahead,slot);
        if(task<agriculture::Task::plant||task>agriculture::Task::harvest||
           (c.farming_lessons&(1u<<(unsigned(task)-1))))continue;
        bool teacher=false;
        if(chosen){
            const auto* worker=live_citizen(w,chosen);
            teacher=worker&&agriculture::eligible_worker(w,research,*worker)&&
                    distance(*worker,plot.tile)==0;
        }else{
            for(const auto& founder:w.founders)
                if(agriculture::farmer(research,founder)&&distance(founder,plot.tile)<=1)
                    teacher=true;
        }
        if(!teacher)continue;
        best=d;destination=plot.tile;
    }
    if(best>local_radius)return false;
    // One ordinary step or idle observation. Knowledge is awarded only
    // by agriculture::observe_lesson after a successful crop transaction.
    if(best>1)move_toward(w,c,destination%width,destination/width);
    return true;
}
}
