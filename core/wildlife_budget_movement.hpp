#pragma once
// Included after wildlife_budget.hpp, with its existing units and weights.
namespace genesis::wildlife::budget {
inline unsigned remaining(unsigned stock,unsigned used) noexcept {
    return stock>used?stock-used:0;
}
// Return additional supported animals, not units of food. At an origin
// exclude the moving group; at a destination count every resident group.
inline unsigned movement_support(const WildlifeTile& t,const Tile& r,
                                 std::size_t k,bool origin,bool avoid) noexcept {
    unsigned water=0,plants=0,predators=0,energy=0;
#ifdef PG_ROOTED_FORAGE_PROBE
    unsigned rooted=0;
#endif
    for(std::size_t j=0;j<species_count;++j){
        const unsigned n=origin&&j==k?0:t.count[j];
        const auto need=demand(n,j);
        water+=need;
        if(j<wolf){
#ifdef PG_ROOTED_FORAGE_PROBE
            if(forage::uses_forage(j))rooted+=need;else
#endif
            plants+=need;
            energy+=n*yield[j];
        }
        else predators+=need;
    }
    unsigned food=0;
    if(k<wolf){
#ifdef PG_ROOTED_FORAGE_PROBE
        food=forage::uses_forage(k)?remaining(t.forage_stock,rooted):remaining(r.food,plants);
#else
        food=remaining(r.food,plants);
#endif
        if(avoid)food=remaining(food,2u*predators);
    }else{
        food=remaining(energy,predators);
        if(k==bear)food+=remaining(r.food,plants);
    }
    return supported(std::min(food,remaining(r.water,water)),k);
}
}
