#pragma once
#include "observer_map.hpp"
#include "observer_pixel_layout.hpp"
#include "observer_pixel_status.hpp"
#include "panel_rgb.hpp"
namespace genesis::observer {
// One screen pixel represents one living Pixel. The map remains fixed at
// 800x480 and all 100x60 world tiles remain visible. Drawing is read-only.
inline void citizen(GenesisPanel& lcd,const World& world,const Citizen& c,
                    const PixelLayout& layout) noexcept {
    int x{},y{};
    if(!layout.position(world,c,x,y))return;
    lcd.drawPixel(x,y,pixel_status_color(primary_pixel_status(c)));
}
inline void draw_tile(GenesisPanel& lcd,const integrated::State& s,std::size_t i) noexcept {
    const int x=int(i%width)*tile_px,y=int(i/width)*tile_px;
    const auto t=view(s,i);
    lcd.fillRect(x,y,tile_px,tile_px,t.ground);
    if(t.tree) {
        lcd.fillRect(x+3,y+5,2,2,rgb(96,72,42));
        lcd.fillRect(x+2,y+1,4,4,rgb(25,68,36));
    }
    // Wildlife remains simulated; only the public map markers are hidden.
    // Keep terrain and vegetation as the backdrop for citizens and buildings.
}
inline void draw(GenesisPanel& lcd,const integrated::State& s,
                  const PixelLayout& layout) noexcept {
    lcd.startWrite();
    for(std::size_t i=0;i<s.world.tiles.size();++i)draw_tile(lcd,s,i);
    for(unsigned k=0;k<construction::site_count;++k) {
        const auto& site=s.sites.sites[k];
        if(site.stage==construction::Stage::empty||site.tile>=s.world.tiles.size()) continue;
        const int x=(site.tile%width)*tile_px,y=(site.tile/width)*tile_px;
        const auto color=site_color(construction::kind_at(k));
        lcd.drawRect(x+1,y+1,6,6,color);
        if(site.stage==construction::Stage::complete) lcd.fillRect(x+2,y+2,4,4,color);
    }
    for(std::size_t i=0;i<s.world.descendant_count;++i)
        citizen(lcd,s.world,s.world.descendants[i],layout);
    for(const auto& founder:s.world.founders)citizen(lcd,s.world,founder,layout);
    lcd.endWrite();
}
}
