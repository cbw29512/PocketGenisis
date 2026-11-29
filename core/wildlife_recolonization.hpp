#pragma once
// Included after wildlife_movement.hpp; uses its existing resource score.
namespace genesis::wildlife {
#ifdef PG_WILDLIFE_ESCAPE_PROBE
#include "wildlife_escape.hpp"
#endif
template<class Habitat>
inline void migrate_habitat(const World& w,Wildlife& state,Totals& out,
                            const Habitat& habitat,bool avoid) noexcept {
    const auto color=(w.tick/60)%2;
    const bool disperse=w.tick%600<120;
    for(unsigned pass=0;pass<2;++pass){
        for(std::size_t i=0;i<state.tiles.size();++i){
            const auto x=i%width,y=i/width;
            auto& from=state.tiles[i];
            for(std::size_t k=0;k<species_count;++k){
                const unsigned n=from.count[k];
                if(!n)continue;
                const bool unsuitable=state.developed[i]||!habitat(i,k);
                if(pass==0?(unsuitable||(x+y)%2!=color):!unsuitable)continue;
                const unsigned local=unsuitable?0:support(w,state,i,k,true,avoid);
                const bool stressed=n>local;
                // Singletons seek real conspecifics; a healthy group can
                // donate a pair without stripping its own breeding stock.
                if(!unsuitable&&!stressed&&n!=1&&(!disperse||n<4))continue;
                std::size_t best=i;unsigned best_room=0,best_rank=0;
                const auto consider=[&](std::size_t j) noexcept {
                    if(state.developed[j]||!habitat(j,k))return;
                    const unsigned dest=state.tiles[j].count[k];
                    const unsigned room=std::min(group_limit-dest,support(w,state,j,k,false,avoid));
                    if(!room)return;
                    unsigned rank=0;
                    if(unsuitable||stressed)rank=1;
                    else if(n==1&&dest)rank=2;
                    else if(disperse&&n>=4&&!dest&&room>=2)rank=1;
                    if(!rank)return;
                    if(rank>best_rank||(rank==best_rank&&room>best_room)){
                        best=j;best_rank=rank;best_room=room;
                    }
                };
                if(x)consider(i-1);
                if(x+1<width)consider(i+1);
                if(y)consider(i-width);
                if(y+1<height)consider(i+width);
#ifdef PG_WILDLIFE_ESCAPE_PROBE
                if(best==i&&stressed&&!unsuitable){
                    best=escape_step(w,state,i,k,habitat,avoid);
                    if(best!=i)best_room=group_limit-state.tiles[best].count[k];
                }
#endif
                if(best==i)continue;
                const unsigned requested=unsuitable?n:stressed?n-local:n==1?1:2;
                const unsigned moved=std::min(requested,best_room);
#ifdef PG_WILDLIFE_CONDITION_PROBE
                condition::move(from,state.tiles[best],k,moved);
#else
                from.count[k]-=moved;state.tiles[best].count[k]+=moved;
#endif
                out.migrated+=moved;
            }
        }
    }
}
}
