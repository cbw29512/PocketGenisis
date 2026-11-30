#pragma once
#include "observer_terrain_data.hpp"
#include "panel_rgb.hpp"
namespace genesis::observer {
inline const char* mineral_name(terrain_resources::Mineral m) noexcept {
    switch(m){
        case terrain_resources::Mineral::clay:return "Clay";
        case terrain_resources::Mineral::copper:return "Copper";
        case terrain_resources::Mineral::tin:return "Tin";
        case terrain_resources::Mineral::iron:return "Iron";
        case terrain_resources::Mineral::coal:return "Coal";
        case terrain_resources::Mineral::gold:return "Gold";
        case terrain_resources::Mineral::silver:return "Silver";
        case terrain_resources::Mineral::gem:return "Gem";
        default:return "None";
    }
}
inline void draw_terrain_panel(GenesisPanel& lcd,const integrated::State& s,std::size_t i,
                               int w,int h) noexcept {
    const auto t=inspect_terrain(s,i);
    if(!t.valid)return;
    const auto black=rgb(12,17,22),white=rgb(245,245,235);
    lcd.startWrite();lcd.fillRect(0,0,w,h,black);lcd.drawRect(0,0,w,h,white);
    lcd.setTextColor(white,black);lcd.setTextSize(2);lcd.setCursor(8,8);
    lcd.print(biome_name(t.biome));
    lcd.setTextSize(1);
    lcd.setCursor(8,34);lcd.printf("Cell %u,%u  Living Pixels %u",t.x,t.y,t.pixels);
    lcd.setCursor(8,50);lcd.printf("Elevation %u/255  Moisture %u/255",t.elevation,t.moisture);
    lcd.setCursor(8,66);lcd.printf("Food %u  Water %u",t.food,t.water);
    lcd.setCursor(8,82);lcd.printf("Wood %u  Stone %u",t.wood,t.stone);
    lcd.setCursor(8,98);lcd.print(t.lake?"Lake habitat":t.wet?"River/channel habitat":"No mapped aquatic habitat");
    lcd.setCursor(8,114);lcd.printf("Catchment %u cells  Runoff %u",t.catchment,t.runoff);
    lcd.setCursor(8,130);lcd.printf("Fish %u  Aquatic forage %u",t.fish,t.aquatic_forage);
    lcd.setCursor(8,146);lcd.printf("Deer %u Rabbit %u Boar %u",t.animals[wildlife::deer],t.animals[wildlife::rabbit],t.animals[wildlife::boar]);
    lcd.setCursor(8,162);lcd.printf("Cattle %u Chicken %u",t.animals[wildlife::cattle],t.animals[wildlife::chicken]);
    lcd.setCursor(8,178);lcd.printf("Wolf %u Bear %u Meat %u",t.animals[wildlife::wolf],t.animals[wildlife::bear],t.meat);
    lcd.setCursor(8,194);lcd.printf("Buildings %u  Projects %u",t.buildings,t.building_projects);
    lcd.setCursor(8,210);
    if(t.mineral_discovered)lcd.printf("%s remaining %u",mineral_name(t.mineral),t.mineral_remaining);
    else lcd.print("Minerals: not surveyed");
    lcd.setCursor(8,234);lcd.print("Tap this panel to close");
    lcd.endWrite();
}
}
