#pragma once
// Included in wildlife namespace after support(). A bounded two-step
// search is only used when a stressed cohort has no viable neighbor.
// The actual movement remains one cardinal tile, never teleportation.
template<class Habitat>
inline std::size_t escape_step(const World& w,const Wildlife& state,
                               std::size_t origin,std::size_t k,
                               const Habitat& habitat,bool avoid) noexcept {
    const auto neighbors=[](std::size_t i) noexcept {
        const auto x=i%width,y=i/width;
        return std::array<std::size_t,4>{{x?i-1:i,x+1<width?i+1:i,
                                        y?i-width:i,y+1<height?i+width:i}};
    };
    std::size_t best=origin;unsigned score=0;
    for(const auto first:neighbors(origin)){
        if(first==origin||state.developed[first]||!habitat(first,k)||
           state.tiles[first].count[k]>=group_limit)continue;
        for(const auto second:neighbors(first)){
            if(second==first||second==origin||state.developed[second]||
               !habitat(second,k))continue;
            const auto room=std::min(group_limit-unsigned(state.tiles[second].count[k]),
                                     support(w,state,second,k,false,avoid));
            if(room>score){score=room;best=first;}
        }
    }
    return best;
}
