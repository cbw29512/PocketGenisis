#pragma once
#include "settlement_inventory.hpp"

namespace genesis::settlement_view {
// Prototype observer grouping, NOT ownership or a permanent settlement ID.
// Only existing site tiles participate; no arbitrary claimed territory.
struct SiteCluster {
    std::array<std::uint16_t,construction::site_count> tiles{};
    std::size_t count{};
};
inline bool adjacent(std::uint16_t a,std::uint16_t b) noexcept {
    return std::abs(int(a%width)-int(b%width))+
           std::abs(int(a/width)-int(b/width))==1;
}
inline bool cluster(const construction::State& sites,std::uint16_t anchor,SiteCluster& out) noexcept {
    SiteCluster all{},result{};
    if(anchor>=std::size_t(width)*height)return false;
    for(const auto& s:sites.sites){
        if(s.stage==construction::Stage::empty)continue;
        if(s.tile>=std::size_t(width)*height)return false;
        all.tiles[all.count++]=s.tile;
    }
    std::sort(all.tiles.begin(),all.tiles.begin()+all.count);
    all.count=std::unique(all.tiles.begin(),all.tiles.begin()+all.count)-all.tiles.begin();
    if(!std::binary_search(all.tiles.begin(),all.tiles.begin()+all.count,anchor))return false;
    // Fixed capacity breadth-first search over the small legacy site list.
    std::array<bool,construction::site_count> visited{};
    const auto index=std::lower_bound(all.tiles.begin(),all.tiles.begin()+all.count,anchor)-all.tiles.begin();
    visited[index]=true;result.tiles[result.count++]=anchor;
    for(std::size_t i=0;i<result.count;++i){
        for(std::size_t j=0;j<all.count;++j){
            if(!visited[j]&&adjacent(result.tiles[i],all.tiles[j])){
                visited[j]=true;result.tiles[result.count++]=all.tiles[j];
            }
        }
    }
    std::sort(result.tiles.begin(),result.tiles.begin()+result.count);
    out=result;return true;
}
}
