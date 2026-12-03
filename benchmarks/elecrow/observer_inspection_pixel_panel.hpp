#pragma once

#include "observer_render.hpp"
#include "../../core/pixel_profile.hpp"
#ifdef PG_ELECROW_GENESIS_TRIAL
#include "../../tools/lab_pixel_identity.hpp"
#endif

namespace genesis::observer {
#ifdef PG_ELECROW_GENESIS_TRIAL
inline const lab::identity::Registry* trial_names=nullptr;
#endif

inline void draw_pixel_inspection_panel(GenesisPanel& lcd,
        const integrated::State& s,const Citizen* c) noexcept {
    constexpr int panel_width=300,panel_height=250;
    const auto black=rgb(12,17,22),white=rgb(245,245,235);
    lcd.fillRect(0,0,panel_width,panel_height,black);
    lcd.drawRect(0,0,panel_width,panel_height,white);
    lcd.setTextSize(2);lcd.setTextColor(white,black);
    if(!c) {
        lcd.setCursor(8,8);lcd.print("No longer living");
    } else {
#ifdef PG_ELECROW_GENESIS_TRIAL
        const auto* name=trial_names?trial_names->find(c->id):nullptr;
        if(name)lcd.printf("%s%s #%llu",name->given.c_str(),
            name->namesake?" Jr.":"",static_cast<unsigned long long>(c->id));
        else lcd.printf("Pixel %llu",static_cast<unsigned long long>(c->id));
#else
        if(c->id==1||c->id==2)
            lcd.printf("Founder %llu",static_cast<unsigned long long>(c->id));
        else lcd.printf("Pixel %llu",static_cast<unsigned long long>(c->id));
#endif
        lcd.setTextSize(1);
        lcd.setCursor(8,34);lcd.printf("Position %u,%u  Health %u",
            unsigned(c->x),unsigned(c->y),unsigned(c->health));
        lcd.setCursor(8,50);lcd.printf("Hunger %u  Thirst %u  Fatigue %u",
            unsigned(c->hunger),unsigned(c->thirst),unsigned(c->fatigue));
        const auto visible_status=primary_pixel_status(*c);
        lcd.fillRect(8,67,6,6,pixel_status_color(visible_status));
        lcd.setCursor(18,66);lcd.printf("Status: %s",pixel_status_label(visible_status));
        char condition_first[48]{},condition_second[48]{};
        pixel_condition_lines(*c,condition_first,sizeof(condition_first),
                              condition_second,sizeof(condition_second));
        lcd.setCursor(8,82);lcd.printf("Conditions: %s",condition_first);
        lcd.setCursor(8,98);lcd.printf("Also: %s",condition_second[0]?condition_second:"none");
        lcd.setCursor(8,114);lcd.printf("Parents %llu / %llu",
            static_cast<unsigned long long>(c->parent1),
            static_cast<unsigned long long>(c->parent2));
#ifdef PG_ELECROW_GENESIS_TRIAL
        const auto age=(s.world.tick-c->birth_tick)/ticks_per_year;
        lcd.setCursor(8,130);lcd.printf("Age: %llu%s Stage %u Act %u Role %u",
            static_cast<unsigned long long>(age),c->id<=2?"y*":"y",
            unsigned(life_stage(*c,s.world.tick)),unsigned(c->action),unsigned(c->purpose));
#else
        lcd.setCursor(8,130);lcd.printf("Stage %u Act %u Role %u",
            unsigned(life_stage(*c,s.world.tick)),unsigned(c->action),unsigned(c->purpose));
#endif
        const auto stats=profile::attributes(*c,s.world.tick);
        lcd.setCursor(8,146);lcd.print("Attribute            Birth / Current");
        for(unsigned i=0;i<stats.size();++i) {
            lcd.setCursor(8,162+int(i)*16);
            const auto& stat=stats[i];
            if(stat.available)
                lcd.printf("%-19s %3u / %3u",profile::attribute_names[i],stat.birth,stat.effective);
            else lcd.printf("%-19s unavailable",profile::attribute_names[i]);
        }
    }
    lcd.setTextSize(1);lcd.setCursor(8,234);lcd.print("Tap this panel to close");
}

} // namespace genesis::observer
