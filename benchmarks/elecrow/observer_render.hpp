#pragma once
#include "observer_map.hpp"
#include "observer_pixel_layout.hpp"
#include "observer_pixel_status.hpp"
#include "observer_structure_art.hpp"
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
inline void draw_structure(GenesisPanel& lcd,const construction::Site& site,
                           unsigned slot,int x,int y) noexcept {
    if(site.stage==construction::Stage::empty||slot>=construction::site_count)return;
    const auto art=structure_art(construction::kind_at(slot));
    const auto& blueprint=construction::blueprints[construction::kind_at(slot)];
    const bool building=site.stage==construction::Stage::building;
    const bool abandoned=site.stage==construction::Stage::abandoned;
    const auto body=building?rgb(145,116,76):
                    abandoned?rgb(100,96,87):art.body_color;
    const auto accent=building?rgb(247,190,75):
                      abandoned?rgb(145,132,108):art.accent_color;

    // Seven rows carry the structure silhouette; row eight is progress.
    for(unsigned row=0;row<7;++row)for(unsigned col=0;col<8;++col) {
        const auto bit=static_cast<std::uint8_t>(0x80u>>col);
        const bool is_accent=(art.accent[row]&bit)!=0;
        if(!(art.body[row]&bit)&&!is_accent)continue;
        if(abandoned&&structure_ruin_gap(slot,col,row))continue;
        lcd.drawPixel(x+int(col),y+int(row),is_accent?accent:body);
    }
    if(building) {
        const auto scaffold=rgb(245,185,65);
        lcd.drawPixel(x,y,scaffold);lcd.drawPixel(x+7,y,scaffold);
        lcd.drawPixel(x,y+6,scaffold);lcd.drawPixel(x+7,y+6,scaffold);
    }
    const auto progress=structure_progress_pixels(site.stage,site.work,blueprint.work);
    const auto bar=building?rgb(255,202,72):
                   abandoned?rgb(133,119,98):rgb(91,207,121);
    for(unsigned pixel=0;pixel<progress;++pixel)
        lcd.drawPixel(x+int(pixel),y+7,bar);
}
inline void draw_tile(GenesisPanel& lcd,const integrated::State& s,std::size_t i) noexcept {
    const int x=int(i%width)*tile_px,y=int(i/width)*tile_px;
    const auto t=view(s,i);
    lcd.fillRect(x,y,tile_px,tile_px,t.ground);
    if(t.tree) {
        lcd.fillRect(x+3,y+5,2,2,rgb(96,72,42));
        lcd.fillRect(x+2,y+1,4,4,rgb(25,68,36));
    }
    if(t.sanctuary) {
        const auto edge=rgb(255,211,88);
        lcd.drawFastHLine(x,y,tile_px,edge);lcd.drawFastHLine(x,y+tile_px-1,tile_px,edge);
        lcd.drawFastVLine(x,y,tile_px,edge);lcd.drawFastVLine(x+tile_px-1,y,tile_px,edge);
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
        if(site.stage==construction::Stage::empty||site.tile>=s.world.tiles.size())continue;
        const int x=int(site.tile%width)*int(tile_px);
        const int y=int(site.tile/width)*int(tile_px);
        draw_structure(lcd,site,k,x,y);
    }
    for(std::size_t i=0;i<s.world.descendant_count;++i)
        citizen(lcd,s.world,s.world.descendants[i],layout);
    for(const auto& founder:s.world.founders)citizen(lcd,s.world,founder,layout);
    lcd.endWrite();
}
}
