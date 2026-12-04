#pragma once
#include "housing_occupancy.hpp"
#include "settlement.hpp"

namespace genesis::settled_founder {
// Disposable treatment: reuse the actual residence and ordinary actions.
// No new inventory, free healing, fertility adjustment or permanent tether.
inline bool prefer_home(const World& w,const construction::State& sites,
                        const infrastructure::Shelters& conditions,
                        const housing::State& residences,Citizen& c,
                        settlement::State& visits) noexcept {
    if(!is_founder(c)||founder_incapacitated(c)||c.action!=Action::idle||
       c.hunger>settlement::free_need_max||c.thirst>settlement::free_need_max)
        return false;
    const int k=housing::home(residences,c.id);
    if(k<0||!housing::usable(sites,conditions,unsigned(k)))return false;
    const auto tile=sites.sites[unsigned(k)].tile;
    if(tile>=w.tiles.size())return false;
    const int x=tile%width,y=tile/width;
    const int distance=std::abs(int(c.x)-x)+std::abs(int(c.y)-y);
    // Only inspect stocks inside the existing local perception radius.
    if(distance>settlement::home_radius)return false;
    const auto& stock=w.tiles[tile];
    if(stock.food<settlement::home_stock_min||stock.water<settlement::home_stock_min)
        return false;
    if(distance){
        move_toward(w,c,x,y);++visits.steps;
        if(construction::location(c)==tile)++visits.arrivals;
        return true;
    }
    // A provisional discretionary locality bias, not a biological rate.
    // Permit occasional exploration; urgent needs and productive work
    // have already taken precedence before this policy is consulted.
    return (w.tick%8+c.id%8)%8!=0;
}
}
