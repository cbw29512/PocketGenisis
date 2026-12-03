#pragma once
#include "observer_render.hpp"
#include "../../core/pixel_profile.hpp"
#include "../../core/climate_projection.hpp"
#ifdef PG_PERSISTENT_OBSERVER
#include "observer_summary.hpp"
#endif
#include <lgfx/v1/touch/Touch_GT911.hpp>
#ifdef PG_ELECROW_GENESIS_TRIAL
#include "../../tools/lab_pixel_identity.hpp"
#endif
namespace genesis::observer {
#ifdef PG_ELECROW_GENESIS_TRIAL
inline const lab::identity::Registry* trial_names=nullptr;
#endif
inline void draw_status_key(GenesisPanel& lcd,int x,int y,PixelStatus status,
                            const char* label) noexcept {
    lcd.fillRect(x,y+1,6,6,pixel_status_color(status));
    lcd.setCursor(x+9,y);lcd.print(label);
}
// Only observer state: selected stable ID and last rendered hit targets.
// Never modify a Citizen or call a simulation tick from touch handling.
class Inspection {
    static constexpr int panel_width=300,panel_height=250;
    lgfx::Touch_GT911 touch_;
    struct Marker {std::uint64_t id;int x,y;};
    std::array<Marker,descendant_capacity+2> marks_{};
    std::size_t count_{};
    std::uint64_t selected_{};
    // Tile index plus one: zero means no terrain selection.
    std::size_t selected_tile_{};
    bool ready_{},pressed_{};
#ifdef PG_PERSISTENT_OBSERVER
    DisplaySettings settings_{};
    SaveStatus saved_{};
    Diagnostics diagnostics_{};
    SummaryPainter summary_painter_{};
#endif
    std::uint32_t last_poll_{};
public:
#ifdef PG_PERSISTENT_OBSERVER
    void save_status(const SaveStatus& saved) noexcept {saved_=saved;}
    void diagnostics(const Diagnostics& d) noexcept {diagnostics_=d;}
    std::uint8_t brightness() const noexcept {return settings_.brightness;}
    unsigned ticks_per_second() const noexcept {return settings_.ticks_per_second();}
    bool take_reset() noexcept {return settings_.take_reset();}
    bool overview_open() const noexcept {return settings_.overview;}
    bool citizen_open() const noexcept {return selected_!=0||selected_tile_!=0;}
    void invalidate_summary() noexcept {summary_painter_.invalidate();}
#endif
    void begin() noexcept {
        auto cfg=touch_.config();
        cfg.i2c_port=1;cfg.pin_sda=19;cfg.pin_scl=20;
        cfg.i2c_addr=0x14;cfg.freq=100000;
        cfg.pin_int=-1;cfg.pin_rst=-1;cfg.bus_shared=false;
        cfg.x_min=0;cfg.x_max=799;cfg.y_min=0;cfg.y_max=479;
        touch_.config(cfg);
        // Pinned driver tries 0x14 and 0x5D itself. No external reset,
        // expander changes, touch-count reconfiguration or SD access.
        ready_=touch_.init();
        Serial.printf("TOUCH ready=%u addr=0x%02x no_reset=1\n",
            unsigned(ready_),unsigned(touch_.config().i2c_addr));
    }
    bool poll(std::uint32_t now) noexcept {
        if(!ready_||std::uint32_t(now-last_poll_)<50) return false;
        last_poll_=now;
        lgfx::touch_point_t p{};
        const bool down=touch_.getTouchRaw(&p,1)!=0;
        if(!down) {pressed_=false;return false;}
        if(pressed_) return false;
        pressed_=true;
        Serial.printf("TOUCH x=%d y=%d\n",int(p.x),int(p.y));
        if(p.x<0||p.x>=800||p.y<0||p.y>=480) {
            Serial.println("TOUCH outside native bounds");return false;
        }
#ifdef PG_PERSISTENT_OBSERVER
        if(settings_.overview)return settings_.touch(p.x,p.y);
        if(globe_hit(p.x,p.y)){settings_.overview=true;selected_=0;selected_tile_=0;return true;}
#endif
        // Outside the small globe target, map positions remain inspectable
        // unless the temporary citizen panel covers them.
        if((selected_||selected_tile_)&&p.x<panel_width&&p.y<panel_height) {selected_=0;selected_tile_=0;}
        else {
            selected_=0;selected_tile_=0;int best=25*25;
            for(std::size_t i=0;i<count_;++i) {
                const auto& m=marks_[i];
                const int dx=p.x-m.x,dy=p.y-m.y,d=dx*dx+dy*dy;
                if(d<best) {best=d;selected_=m.id;}
            }
            if(!selected_)selected_tile_=1+std::size_t(p.y/tile_px)*width+std::size_t(p.x/tile_px);
        }
        Serial.printf("INSPECT selected=%llu\n",static_cast<unsigned long long>(selected_));
        return true;
    }
    void draw_overlay(GenesisPanel& lcd,const integrated::State& s,
                      const PixelLayout& layout) noexcept {
#ifdef PG_PERSISTENT_OBSERVER
        if(settings_.overview){
            settings_.sync_deaths(unsigned(death_pages(s.world.archive_count)));
            settings_.visible_deaths.fill(0);
            if(settings_.page==StatsPage::deaths&&!settings_.selected_death)
                for(unsigned i=0;i<deaths_per_page;++i)
                    if(const auto* d=death_at(s.world,settings_.death_page,i))
                        settings_.visible_deaths[i]=d->citizen.id;
            summary_painter_.draw(lcd,summarize(s),settings_,saved_,s,diagnostics_);return;
        }
        draw_world_button(lcd);
#endif
        count_=0;
        const auto add=[&](const Citizen& c) noexcept {
            int x{},y{};
            if(count_<marks_.size()&&layout.position(s.world,c,x,y))
                marks_[count_++]={c.id,x,y};
        };
        for(const auto& c:s.world.founders)add(c);
        for(std::size_t i=0;i<s.world.descendant_count;++i)add(s.world.descendants[i]);
        // An unselected observer draws nothing over the civilization.
        if(!selected_&&!selected_tile_) return;
        const auto black=rgb(12,17,22),white=rgb(245,245,235);
        lcd.startWrite();
        lcd.setTextSize(2);lcd.setTextColor(white,black);
        if(selected_tile_&&selected_tile_<=s.world.tiles.size()) {
            const auto i=selected_tile_-1;
            const auto& t=s.terrain.cells[i];
            const auto& stocks=s.world.tiles[i];
            const char* biome="Unknown";
            switch(t.biome){
                case terrain_probe::Biome::lowland:biome="Lowland";break;
                case terrain_probe::Biome::grassland:biome="Grassland";break;
                case terrain_probe::Biome::forest:biome="Forest";break;
                case terrain_probe::Biome::dryland:biome="Dryland";break;
                case terrain_probe::Biome::highland:biome="Highland";break;
            }
            unsigned long long animals=0;
            for(const auto n:s.wild.tiles[i].count)animals+=n;
            lcd.fillRect(0,0,panel_width,panel_height,black);lcd.drawRect(0,0,panel_width,panel_height,white);
            lcd.setCursor(8,8);lcd.printf("Tile %u,%u",unsigned(i%width),unsigned(i/width));
            lcd.setTextSize(1);
            // Keep the inspection panel compact enough for the complete
            // structure record, resident count and status legend.
            lcd.setCursor(8,34);lcd.printf("Biome: %s  Elevation: %u",biome,unsigned(t.elevation));
            lcd.setCursor(8,50);lcd.printf("Moisture: %u  Wet habitat: %s",unsigned(t.moisture),
                hydrology::wet(s.drainage.cells[i])?"yes":"no");
            lcd.setCursor(8,66);lcd.printf("Food %u  Water %u",unsigned(stocks.food),unsigned(stocks.water));
            lcd.setCursor(8,82);lcd.printf("Wood %u  Stone %u",unsigned(stocks.wood),unsigned(stocks.stone));
            lcd.setCursor(8,98);lcd.printf("Wild %llu  Fish %u",animals,unsigned(s.fish.cells[i].fish));
            const int temperature=climate::ambient_at_tick(unsigned(i/width),height,unsigned(t.elevation),s.world.tick);
            const char* seasons[]={"Spring","Summer","Autumn","Winter"};
            lcd.setCursor(8,114);lcd.printf("Local season: %s (model)",
                seasons[climate::local_season(s.world.tick,unsigned(i/width),height)]);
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
                    if(infrastructure::matches(condition,site)) {
                        lcd.setCursor(8,178);lcd.printf("Condition: %u%%",condition.remaining);
                    } else {
                        lcd.setCursor(8,178);lcd.print("Condition: not initialized");
                    }
#else
                    lcd.setCursor(8,178);lcd.print("Condition: unavailable");
#endif
#ifdef PG_HOUSING_OCCUPANCY_PROBE
                    lcd.setCursor(150,178);lcd.printf("Beds: %u/%u",
                        housing::occupied(s.residences,slot),housing::beds_per_hut);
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
            for(std::size_t n=0;n<s.world.descendant_count;++n){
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
        } else if(selected_) {
            const auto* c=live_citizen(s.world,selected_);
            lcd.fillRect(0,0,panel_width,panel_height,black);lcd.drawRect(0,0,panel_width,panel_height,white);
            lcd.setCursor(8,8);lcd.setTextColor(white,black);
            if(!c) lcd.print("No longer living");
            else {
#ifdef PG_ELECROW_GENESIS_TRIAL
                const auto* name=trial_names?trial_names->find(c->id):nullptr;
                if(name)lcd.printf("%s%s #%llu",name->given.c_str(),name->namesake?" Jr.":"",(unsigned long long)c->id);
                else lcd.printf("Pixel %llu",(unsigned long long)c->id);
#else
                if(c->id==1||c->id==2)
                    lcd.printf("Founder %llu",static_cast<unsigned long long>(c->id));
                else lcd.printf("Pixel %llu",static_cast<unsigned long long>(c->id));
#endif
                lcd.setTextSize(1);
                lcd.setCursor(8,34);lcd.printf("Position %u,%u  Health %u",unsigned(c->x),unsigned(c->y),unsigned(c->health));
                lcd.setCursor(8,50);lcd.printf("Hunger %u  Thirst %u  Fatigue %u",unsigned(c->hunger),unsigned(c->thirst),unsigned(c->fatigue));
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
                // Birth/current attributes remain authoritative and read-only.
                const auto stats=profile::attributes(*c,s.world.tick);
                lcd.setCursor(8,146);lcd.print("Attribute            Birth / Current");
                for(unsigned i=0;i<stats.size();++i){
                    lcd.setCursor(8,162+int(i)*16);
                    const auto& stat=stats[i];
                    if(stat.available)lcd.printf("%-19s %3u / %3u",profile::attribute_names[i],stat.birth,stat.effective);
                    else lcd.printf("%-19s unavailable",profile::attribute_names[i]);
                }
            }
            lcd.setTextSize(1);lcd.setCursor(8,234);lcd.print("Tap this panel to close");
        }
        lcd.endWrite();
    }
};
}
