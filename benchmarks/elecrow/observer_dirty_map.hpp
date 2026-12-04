#pragma once
#include "observer_render.hpp"
namespace genesis::observer {
// Visual cache only: no simulation copies, RNG calls or save changes.
// Terrain, resident identity/status/slot and construction progress all
// contribute to one bounded per-tile signature. Unchanged tile backgrounds
// are left on the LCD; old footprints are restored when a Pixel moves.
class MapPainter {
    static constexpr std::size_t count=std::size_t(width)*height;
    std::array<std::uint32_t,count> previous_{};
    bool initialized_{};
    static std::uint32_t mix(std::uint32_t hash,std::uint32_t value) noexcept {
        hash^=value;
        return hash*16777619u;
    }
    static std::uint32_t signature(const integrated::State& s,std::size_t tile,
                                   const PixelLayout& layout) noexcept {
        const auto t=view(s,tile);
        std::uint32_t hash=std::uint32_t(t.ground)|(std::uint32_t(t.tree)<<16);
        const auto residents=layout.tile_signature(tile);
        hash=mix(hash,static_cast<std::uint32_t>(residents));
        hash=mix(hash,static_cast<std::uint32_t>(residents>>32));
        const int slot=structure_slot_at(s,tile);
        hash=mix(hash,static_cast<std::uint32_t>(slot+1));
        if(slot>=0) {
            const auto& site=s.sites.sites[unsigned(slot)];
            hash=mix(hash,static_cast<std::uint32_t>(construction::kind_at(unsigned(slot))));
            hash=mix(hash,static_cast<std::uint32_t>(site.stage));
            hash=mix(hash,site.work);
        }
        return hash;
    }
public:
    void invalidate() noexcept {initialized_=false;}
    void draw(GenesisPanel& lcd,const integrated::State& s,const PixelLayout& layout) noexcept {
        lcd.startWrite();
        for(std::size_t i=0;i<count;++i){
            const auto next=signature(s,i,layout);
            if(!initialized_||next!=previous_[i])draw_tile(lcd,s,i);
            previous_[i]=next;
        }
        for(unsigned k=0;k<construction::site_count;++k){
            const auto& site=s.sites.sites[k];
            if(site.stage==construction::Stage::empty||site.tile>=count)continue;
            const int x=int(site.tile%width)*int(tile_px);
            const int y=int(site.tile/width)*int(tile_px);
            draw_structure(lcd,site,k,x,y);
        }
        for(std::size_t i=0;i<s.world.descendant_count;++i)
            citizen(lcd,s.world,s.world.descendants[i],layout);
        for(const auto& c:s.world.founders)citizen(lcd,s.world,c,layout);
        lcd.endWrite();initialized_=true;
    }
};
}
