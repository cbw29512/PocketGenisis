#pragma once
#include "observer_render.hpp"
#include "../../core/settlement_cluster.hpp"

namespace genesis::observer {
// Read-only RAM trial panel; a cluster is not a named/owned settlement.
inline void draw_site_inventory(GenesisPanel& lcd,const integrated::State& s,
                               std::uint16_t tile) noexcept {
    settlement_view::SiteCluster group{};
    settlement_view::Inventory inventory{};
    const bool ok=settlement_view::cluster(s.sites,tile,group)&&
        settlement_view::inspect(s.world,s.sites,group.tiles.data(),group.count,inventory);
    const auto black=rgb(12,17,22),white=rgb(245,245,235);
    lcd.startWrite();lcd.fillRect(0,0,300,250,black);lcd.drawRect(0,0,300,250,white);
    lcd.setTextColor(white,black);lcd.setTextSize(2);lcd.setCursor(8,8);
    lcd.print("Developed area");
    lcd.setTextSize(1);
    if(ok){
        lcd.setCursor(8,34);lcd.printf("Tiles %u | People present %u",unsigned(group.count),unsigned(inventory.present));
        lcd.setCursor(8,50);lcd.printf("Anchor %u,%u | Founders %u",unsigned(tile%width),unsigned(tile/width),unsigned(inventory.founders_present));
        lcd.setCursor(8,66);lcd.print("Site                 Done  Work  Abnd");
        for(unsigned i=0;i<construction::kind_count;++i){
            lcd.setCursor(8,82+int(i)*16);
            lcd.printf("%-20s %4u %5u %5u",construction::blueprints[i].name,
                unsigned(inventory.completed[i]),unsigned(inventory.building[i]),unsigned(inventory.abandoned[i]));
        }
        lcd.setCursor(8,182);lcd.printf("Food %llu  Water %llu",(unsigned long long)inventory.food,(unsigned long long)inventory.water);
        lcd.setCursor(8,198);lcd.printf("Wood %llu  Stone %llu",(unsigned long long)inventory.wood,(unsigned long long)inventory.stone);
        lcd.setCursor(8,214);lcd.print("Local stock units; not resident count");
    }else{
        lcd.setCursor(8,34);lcd.print("Area unavailable");
    }
    lcd.setCursor(8,234);lcd.print("Tap this panel to close");lcd.endWrite();
}
}
