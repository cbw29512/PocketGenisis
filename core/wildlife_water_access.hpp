#pragma once
// Included after wildlife state and shared ration definitions. Model a
// bounded drinking excursion within a feeding interval: actual water is
// drawn from a cardinal neighboring land tile, not generated at the origin.
// No path across developed habitat; donors retain resident maintenance.
namespace genesis::wildlife::access {
inline unsigned maintenance(const WildlifeTile& t) noexcept {
    unsigned n=0;
    for(std::size_t k=0;k<species_count;++k)n+=budget::demand(t.count[k],k);
    return n;
}
inline unsigned urgent(const WildlifeTile& t) noexcept {
    unsigned n=0;
    for(std::size_t k=0;k<species_count;++k){
        const auto need=t.count[k]*ration_weights[k];
        const auto gap=need>t.water_reserve[k]?need-t.water_reserve[k]:0u;
        n+=(gap+3)/4;
    }
    return n;
}
inline unsigned draw(Tile& receiver,Tile& donor,unsigned needed,unsigned resident_need) noexcept {
    const unsigned surplus=donor.water>resident_need?donor.water-resident_need:0u;
    const unsigned room=receiver.water<100?100-receiver.water:0u;
    const auto moved=std::min({needed,surplus,room});
    donor.water-=moved;receiver.water+=moved;return moved;
}
inline void drinking_excursions(World& w,const Wildlife& wild,Totals& out) noexcept {
    const auto phase=w.tick/600;
    for(std::size_t step=0;step<w.tiles.size();++step){
        const auto i=static_cast<std::size_t>((step+phase)%w.tiles.size());
        if(wild.developed[i])continue;
#ifdef PG_PHYSICAL_SURFACE_PROBE
        if(w.surface_rules==physical_surface_rules_id&&w.tiles[i].surface==Surface::ocean)continue;
#endif
        const auto need=urgent(wild.tiles[i]);
        auto& receiver=w.tiles[i];
        if(receiver.water>=need)continue;
        const auto x=i%width,y=i/width;
        const std::array<std::size_t,4> neighbors{{
            x?i-1:i,x+1<width?i+1:i,y?i-width:i,y+1<height?i+width:i}};
        for(unsigned j=0;j<4&&receiver.water<need;++j){
            const auto donor=neighbors[(j+phase)%4];
            if(donor==i||wild.developed[donor])continue;
#ifdef PG_PHYSICAL_SURFACE_PROBE
            if(w.surface_rules==physical_surface_rules_id&&w.tiles[donor].surface==Surface::ocean)continue;
#endif
            out.water_excursion+=draw(receiver,w.tiles[donor],need-receiver.water,
                                      maintenance(wild.tiles[donor]));
        }
    }
}
}
