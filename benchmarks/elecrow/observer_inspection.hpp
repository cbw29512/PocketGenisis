#pragma once
#include "observer_render.hpp"
#include "observer_inspection_tile_panel.hpp"
#include "observer_inspection_pixel_panel.hpp"
#ifdef PG_PERSISTENT_OBSERVER
#include "observer_summary.hpp"
#endif
#include <lgfx/v1/touch/Touch_GT911.hpp>
namespace genesis::observer {
// Only observer state: selected stable ID and last rendered hit targets.
// Never modify a Citizen or call a simulation tick from touch handling.
class Inspection {
    static constexpr int panel_width=300,panel_height=250;
    lgfx::Touch_GT911 touch_;
    static constexpr int mode_x=648,mode_y=8,mode_w=96,mode_h=40;
    InspectMode mode_{InspectMode::pixel};
    std::array<PixelMarker,descendant_capacity+2> marks_{};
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
        if(p.x>=mode_x&&p.x<mode_x+mode_w&&p.y>=mode_y&&p.y<mode_y+mode_h) {
            mode_=mode_==InspectMode::pixel?InspectMode::tile:InspectMode::pixel;
            selected_=0;selected_tile_=0;return true;
        }
        if((selected_||selected_tile_)&&p.x<panel_width&&p.y<panel_height) {selected_=0;selected_tile_=0;}
        else {
            const auto hit=pick_map(p.x,p.y,mode_,marks_.data(),count_);
            selected_=hit.pixel;selected_tile_=hit.tile_plus_one;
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
        const auto button_bg=rgb(12,17,22),button_fg=rgb(245,245,235);
        lcd.fillRect(mode_x,mode_y,mode_w,mode_h,button_bg);
        lcd.drawRect(mode_x,mode_y,mode_w,mode_h,button_fg);
        lcd.setTextColor(button_fg,button_bg);lcd.setTextSize(1);
        lcd.setCursor(mode_x+12,mode_y+8);lcd.print("INSPECT MODE");
        lcd.setTextSize(2);lcd.setCursor(mode_x+14,mode_y+20);
        lcd.print(mode_==InspectMode::tile?"Tiles":"Pixels");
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
            draw_tile_inspection_panel(lcd,s,layout,selected_tile_-1);
        } else if(selected_) {
            draw_pixel_inspection_panel(lcd,s,live_citizen(s.world,selected_));
        }
        lcd.endWrite();
    }
};
}
