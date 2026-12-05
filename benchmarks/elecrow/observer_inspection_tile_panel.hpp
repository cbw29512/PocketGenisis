#pragma once

#include "observer_render.hpp"
#include "../../core/tile_climate.hpp"

namespace genesis::observer {

inline void draw_status_key(GenesisPanel& lcd,int x,int y,PixelStatus status,
                            const char* label) noexcept {
    lcd.fillRect(x,y+1,6,6,pixel_status_color(status));
    lcd.setCursor(x+9,y);lcd.print(label);
}

inline void draw_tile_inspection_panel(GenesisPanel& lcd,
        const integrated::State& s,std::size_t i) noexcept {
    constexpr int panel_width=300,panel_height=250;
    const auto& t=s.terrain.cells[i];
    const auto& stocks=s.world.tiles[i];
    const auto black=rgb(12,17,22),white=rgb(245,245,235);
    const char* biome="Unknown";
    switch(t.biome) {
        case terrain_probe::Biome::lowland:biome="Lowland";break;
        case terrain_probe::Biome::grassland:biome="Grassland";break;
        case terrain_probe::Biome::forest:biome="Forest";break;
        case terrain_probe::Biome::dryland:biome="Dryland";break;
        case terrain_probe::Biome::highland:biome="Highland";break;
    }
    std::uint64_t animals=0;
    for(const auto n:s.wild.tiles[i].count)animals+=n;
    lcd.fillRect(0,0,panel_width,panel_height,black);
    lcd.drawRect(0,0,panel_width,panel_height,white);
    lcd.setTextSize(2);lcd.setTextColor(white,black);
    lcd.setCursor(8,8);lcd.printf("Tile %u,%u",unsigned(i%width),unsigned(i/width));
    lcd.setTextSize(1);
    lcd.setCursor(8,34);lcd.printf("Biome: %s  Elevation: %u",biome,unsigned(t.elevation));
    lcd.setCursor(8,50);lcd.printf("Moisture: %u  Wet habitat: %s",unsigned(t.moisture),
        hydrology::wet(s.drainage.cells[i])?"yes":"no");
    lcd.setCursor(8,66);lcd.printf("Food %u  Water %u",unsigned(stocks.food),unsigned(stocks.water));
    lcd.setCursor(8,82);lcd.printf("Wood %u  Stone %u",unsigned(stocks.wood),unsigned(stocks.stone));
    lcd.setCursor(8,98);lcd.printf("Wild %llu  Fish %u",static_cast<unsigned long long>(animals),
        unsigned(s.fish.cells[i].fish));

    const founder_policy::Sanctuary* garden=nullptr;
#ifdef PG_GARDEN_SANCTUARY_PROBE
    garden=&s.garden.sanctuary;
#endif
    const auto local=climate::tile_at_tick(unsigned(i%width),unsigned(i/width),
        unsigned(t.elevation),s.world.tick,garden);
    const int temperature=local.temperature;
    const char* seasons[]={"Spring","Summer","Autumn","Winter"};
    lcd.setCursor(8,114);
    if(local.sanctuary)lcd.print("Eden: eternal spring");
    else lcd.printf("Local season: %s (model)",seasons[local.season]);
    lcd.setCursor(8,130);lcd.printf("Model temperature: %s%d.%d C",
        temperature<0?"-":"",climate::absolute(temperature)/10,climate::absolute(temperature)%10);

    const int structure_slot=structure_slot_at(s,i);
    if(structure_slot>=0) {
        const auto slot=static_cast<unsigned>(structure_slot);
        const auto& site=s.sites.sites[slot];
        const auto kind=construction::kind_at(slot);
        const auto& blueprint=construction::blueprints[kind];
        lcd.setCursor(8,146);lcd.printf("Structure: %s",blueprint.name);
        lcd.setCursor(8,162);lcd.printf("Stage: %s  Work: %u/%u",
            structure_stage_label(site.stage),unsigned(site.work),blueprint.work);
        if(kind==construction::hut) {
#ifdef PG_SHELTER_CONDITION_PROBE
            const auto& condition=s.shelter_conditions[slot];
#ifdef PG_HOUSING_OCCUPANCY_PROBE
            const auto beds=housing::occupied(s.residences,slot);
            if(infrastructure::matches(condition,site)) {
                lcd.setCursor(8,178);lcd.printf("Condition: %u%%  Beds: %u/%u",
                    condition.remaining,beds,housing::beds_per_hut);
            } else {
                lcd.setCursor(8,178);lcd.printf("Condition: n/a  Beds: %u/%u",
                    beds,housing::beds_per_hut);
            }
#else
            if(infrastructure::matches(condition,site)) {
                lcd.setCursor(8,178);lcd.printf("Condition: %u%%",condition.remaining);
            } else {
                lcd.setCursor(8,178);lcd.print("Condition: not initialized");
            }
#endif
#else
            lcd.setCursor(8,178);lcd.print("Condition: unavailable");
#endif
        } else {
            lcd.setCursor(8,178);lcd.print("Condition: not tracked for this type");
        }
    } else {
        lcd.setCursor(8,146);lcd.print("Structure: none");
        lcd.setCursor(8,162);lcd.print("No construction on this tile");
        lcd.setCursor(8,178);lcd.print("Condition: not applicable");
    }

    unsigned residents=0;
    for(const auto& founder:s.world.founders)
        residents+=founder.x==i%width&&founder.y==i/width;
    for(std::size_t n=0;n<s.world.descendant_count;++n) {
        const auto& resident=s.world.descendants[n];
        residents+=resident.x==i%width&&resident.y==i/width;
    }
    lcd.setCursor(8,194);lcd.printf("Pixels: %u  visible: %u",residents,
        std::min(residents,PixelLayout::pixels_per_tile));

    // The temporary tile panel contains the key; the full world stays visible.
    draw_status_key(lcd,8,210,PixelStatus::healthy,"Healthy");
    draw_status_key(lcd,80,210,PixelStatus::hungry,"Hungry");
    draw_status_key(lcd,151,210,PixelStatus::sick,"Sick");
    draw_status_key(lcd,220,210,PixelStatus::critical,"Critical");
    draw_status_key(lcd,8,226,PixelStatus::dehydrated,"Dehydrated");
    draw_status_key(lcd,105,226,PixelStatus::exhausted,"Exhausted");
    draw_status_key(lcd,205,226,PixelStatus::recovering,"Recovering");
    lcd.setCursor(8,238);lcd.print("Tap this panel to close");
}

} // namespace genesis::observer
