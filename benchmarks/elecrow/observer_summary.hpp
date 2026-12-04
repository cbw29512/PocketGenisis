#pragma once
#include "observer_render.hpp"
#include "observer_settings.hpp"
#include "observer_diagnostics.hpp"
#include "observer_detail_pages.hpp"
#include <cstdio>
#include <cstring>
namespace genesis::observer {
// Derived counters only. No RNG, state mutation or checkpoint format change.
struct WorldSummary {
    std::uint64_t tick{},food{},water{},wood{},stone{},fish{},wild{};
    std::size_t living{},deaths{},pregnancies{},discoveries{},buildings{};
    std::array<unsigned,5> stages{};
};
inline WorldSummary summarize(const integrated::State& s) noexcept {
    WorldSummary out{};
    out.tick=s.world.tick;
    out.living=s.world.founders.size()+s.world.descendant_count;
    out.deaths=s.world.archive_count;
    out.pregnancies=s.world.pregnancy_count;
    const auto count=[&](const Citizen& c){++out.stages[static_cast<unsigned>(life_stage(c,out.tick))];};
    // Founders are immortal adults by design; mortal stages exclude them.
    for(std::size_t i=0;i<s.world.descendant_count;++i)count(s.world.descendants[i]);
    for(const auto& tile:s.world.tiles){
        out.food+=tile.food;out.water+=tile.water;out.wood+=tile.wood;out.stone+=tile.stone;
    }
    for(const auto& cell:s.fish.cells)out.fish+=cell.fish;
    out.wild=wildlife::population(s.wild);
    for(const auto& record:s.knowledge.first)if(record.founder)++out.discoveries;
    for(const auto& site:s.sites.sites)if(site.stage==construction::Stage::complete)++out.buildings;
    return out;
}
// A compact globe, with a larger invisible touch target. Stippled
// shading leaves the actual map visible between pixels (RGB565, no alpha).
inline constexpr int globe_left=744,globe_top=0,globe_size=56;
inline bool globe_hit(int x,int y) noexcept {
    return x>=globe_left&&x<globe_left+globe_size&&
           y>=globe_top&&y<globe_top+globe_size;
}
inline void draw_world_button(GenesisPanel& lcd) {
    constexpr int cx=772,cy=28,r=21;
    const auto line=rgb(220,236,229),shade=rgb(22,42,51);
    for(int y=-r;y<=r;++y)for(int x=-r;x<=r;++x){
        const int d=x*x+y*y;
        if(d>r*r)continue;
        const bool rim=d>=(r-2)*(r-2);
        const bool meridian=(4*x*x+y*y>=r*r-40&&4*x*x+y*y<=r*r+40);
        const bool latitude=(y==0||y==-10||y==10);
        // Half-tone strokes and quarter-density shading retain map detail.
        if((rim||meridian||latitude)&&((x+y)&1)==0)
            lcd.drawPixel(cx+x,cy+y,line);
        else if((x&1)==0&&(y&1)==0)
            lcd.drawPixel(cx+x,cy+y,shade);
    }
}
// Paint the static panel once. Opaque, padded text updates only changed rows.
class SummaryPainter {
    std::array<std::array<char,64>,32> previous_{};
    std::uint8_t previous_brightness_{},previous_speed_{255},previous_reset_{};
    bool initialized_{};
    StatsPage previous_page_{StatsPage::world};
    unsigned previous_death_page_{};
    std::uint64_t previous_selected_death_{};
public:
    void invalidate() noexcept {initialized_=false;}
    void draw(GenesisPanel& lcd,const WorldSummary& s,
              const DisplaySettings& settings,const SaveStatus& saved,const integrated::State& state,const Diagnostics& d) {
        const auto bg=rgb(12,22,30),fg=rgb(245,245,235),muted=rgb(151,181,190);
        const bool first=!initialized_||previous_reset_!=settings.reset_stage||previous_page_!=settings.page||previous_death_page_!=settings.death_page||previous_selected_death_!=settings.selected_death;
        previous_selected_death_=settings.selected_death;
        previous_page_=settings.page;previous_death_page_=settings.death_page;
        previous_reset_=settings.reset_stage;
        lcd.startWrite();
        if(settings.reset_stage){
            if(first){
                lcd.fillRect(30,30,740,420,bg);lcd.drawRect(30,30,740,420,rgb(210,75,65));
                lcd.setTextColor(fg,bg);lcd.setTextSize(3);lcd.setCursor(48,48);lcd.print("Nuclear option");
                lcd.setTextSize(2);
#ifdef PG_ELECROW_GENESIS_TRIAL
                lcd.setCursor(48,110);lcd.print("Stop the disposable RAM trial?");
                lcd.setCursor(48,150);lcd.print("Reboot to start over. RAM progress is lost.");
                lcd.setCursor(48,190);lcd.print("SD card is not accessed.");
#else
                lcd.setCursor(48,110);lcd.print("Permanently erase this test world?");
                lcd.setCursor(48,150);lcd.print("All citizens, history and checkpoints will be lost.");
                lcd.setCursor(48,190);lcd.print("Other SD card files will not be touched.");
#endif
                lcd.setCursor(48,240);lcd.print(settings.reset_stage==1?"Continue to final confirmation.":"FINAL confirmation: deletion cannot be undone.");
                lcd.fillRoundRect(48,376,302,44,5,settings.reset_stage==1?rgb(36,53,62):rgb(148,42,38));
                lcd.fillRoundRect(450,376,302,44,5,settings.reset_stage==1?rgb(148,42,38):rgb(36,53,62));
                lcd.setCursor(65,390);lcd.print(settings.reset_stage==1?"Cancel":"Erase world");
                lcd.setCursor(470,390);lcd.print(settings.reset_stage==1?"Continue":"Cancel");
            }
            initialized_=true;lcd.endWrite();return;
        }
        if(first){
            for(auto& row:previous_)row.fill(0);
            lcd.fillRect(30,30,740,420,bg);lcd.drawRect(30,30,740,420,fg);
            lcd.setTextColor(fg,bg);lcd.setTextSize(3);
            lcd.setCursor(48,48);lcd.print("World statistics");
            lcd.setTextSize(2);
            lcd.drawFastHLine(48,298,704,muted);
        }
        lcd.setTextSize(2);lcd.setTextColor(fg,bg);
        const auto line=[&](unsigned index,int x,int y,int width,const char* fmt,auto... args){
            char next[64]{};
            std::snprintf(next,sizeof(next),fmt,args...);
            if(!first&&std::strcmp(previous_[index].data(),next)==0)return;
            std::strncpy(previous_[index].data(),next,previous_[index].size()-1);
            previous_[index].back()=0;
            // Default built-in font: 6 pixels per glyph at text size 1.
            char padded[64]{};
            std::snprintf(padded,sizeof(padded),"%-*.*s",width,width,next);
            lcd.setCursor(x,y);lcd.print(padded);
        };
        if(settings.page==StatsPage::world){
            line(0,48,90,58,"Year %llu | Tick %llu",(unsigned long long)(s.tick/ticks_per_year+1),(unsigned long long)s.tick);
            line(1,48,126,30,"Living: %u",unsigned(s.living));
            line(2,48,150,30,"Immortal founders: 2");
            line(3,48,174,30,"Recorded deaths: %u",unsigned(s.deaths));
            line(4,48,198,30,"Infants: %u Children: %u",s.stages[0],s.stages[1]);
            line(5,48,222,30,"Teens: %u Adults: %u",s.stages[2],s.stages[3]);
            line(6,48,246,30,"Elders: %u",s.stages[4]);
            line(7,420,126,27,"Food: %llu",(unsigned long long)s.food);
            line(8,420,150,27,"Water: %llu",(unsigned long long)s.water);
            line(9,420,174,27,"Wood %llu Stone %llu",(unsigned long long)s.wood,(unsigned long long)s.stone);
            line(10,420,198,27,"Wild animals: %llu",(unsigned long long)s.wild);
            line(11,420,222,27,"Fish: %llu",(unsigned long long)s.fish);
            line(12,420,246,27,"Discoveries: %u",unsigned(s.discoveries));
            line(13,420,270,27,"Buildings: %u",unsigned(s.buildings));
            line(14,48,270,30,"Pregnancies: %u",unsigned(s.pregnancies));
        }else if(settings.page==StatsPage::people)people_page(state,line);
        else if(settings.page==StatsPage::deaths){
            if(settings.selected_death)death_detail(state.world,settings.selected_death,line);
            else deaths_page(state,settings.death_page,line);
            if(first){
                if(!settings.selected_death){
                    lcd.fillRoundRect(420,264,140,32,5,rgb(36,53,62));
                    lcd.setCursor(432,272);lcd.print("Newer");
                }
                lcd.fillRoundRect(600,264,152,32,5,rgb(36,53,62));
                lcd.setCursor(612,272);lcd.print(settings.selected_death?"Back":"Older");
            }
        }else if(settings.page==StatsPage::progress)progress_page(state,line);
        else if(settings.page==StatsPage::garden)garden_page(state,line);
        else {
            line(0,48,90,30,"Performance / Settings");
            if(d.rate_valid){
                line(1,48,112,30,"Actual ticks/s: %.1f",d.ticks_per_second);
                line(2,48,134,30,"Step busy: %.1f%%",d.step_busy_percent);
                line(3,48,156,30,"Peak step: %.1f ms",double(d.peak_step_us)/1000);
            }else{
                line(1,48,112,30,"Measuring tick rate...");
                line(2,48,134,30,"Step busy: --");
                line(3,48,156,30,"Peak step: --");
            }
            line(4,420,90,27,"Free heap: %llu KiB",(unsigned long long)(d.free_heap/1024));
            line(5,420,112,27,"Free PSRAM: %llu KiB",(unsigned long long)(d.free_psram/1024));
            line(6,420,134,27,"Min heap: %llu KiB",(unsigned long long)(d.minimum_heap/1024));
            line(7,420,156,27,"Stack HWM: %llu",(unsigned long long)d.stack_watermark);
            line(8,48,178,30,"Brightness");
            if(d.save_valid)line(9,420,246,27,"Save: %.2f s",double(d.save_us)/1000000);
            else line(9,420,246,27,"Save time: --");
            if(d.storage_valid)line(10,420,270,27,"SD free: %.2f GB",double(d.sd_free)/1000000000);
            else line(10,420,270,27,"SD free: unavailable");
            line(11,48,246,30,"Uptime: %.2f h",double(d.uptime_us)/3600000000.0);
            if(first){
                lcd.fillRoundRect(48,264,312,32,5,rgb(115,40,37));
                lcd.setCursor(60,272);lcd.print("Nuclear option");
            }
        }
        #ifdef PG_ELECROW_GENESIS_TRIAL
        line(30,48,310,58,"RAM trial - SD untouched");
        #else
        line(30,48,310,58,"SD capacity: %.1f GB",(double)saved.card_bytes/1000000000.0);
        #endif
        if(saved.generation)line(31,48,334,58,"Verified save #%llu | Tick %llu | Slot %c",
            (unsigned long long)saved.generation,(unsigned long long)saved.tick,saved.slot==0?'A':'B');
        else line(31,48,334,58,"No verified checkpoint");
        if(first||previous_speed_!=settings.speed){
            lcd.fillRect(400,44,352,44,bg);
            lcd.fillRoundRect(400,44,56,44,5,rgb(36,53,62));
            lcd.fillRoundRect(696,44,56,44,5,rgb(36,53,62));
            lcd.setTextSize(2);lcd.setTextColor(fg,bg);
            lcd.setCursor(420,58);lcd.print("-");
            lcd.setCursor(716,58);lcd.print("+");
            lcd.setCursor(468,58);lcd.print(rate_labels[settings.speed]);
            previous_speed_=settings.speed;
        }
        if(settings.page==StatsPage::settings&&(first||previous_brightness_!=settings.brightness)){
            const auto button=[&](int x,const char* label,bool active){
                lcd.fillRoundRect(x,198,168,44,5,active?rgb(58,105,80):rgb(36,53,62));
                lcd.setTextColor(fg);lcd.setCursor(x+12,212);lcd.print(label);
            };
            button(48,"Dim",settings.brightness==64);
            button(232,"Normal",settings.brightness==128);
            button(416,"Bright",settings.brightness==255);
            previous_brightness_=settings.brightness;
        }
        if(first){
            constexpr const char* labels[]={"World","People","Deaths","Progress","Eden","Setup","Close"};
            lcd.setTextSize(1);
            for(unsigned i=0;i<7;++i){
                const int x=48+int(i)*100;
                lcd.fillRoundRect(x,376,96,44,5,i==unsigned(settings.page)?rgb(58,105,80):rgb(36,53,62));
                lcd.setTextColor(fg);lcd.setCursor(x+8,394);lcd.print(labels[i]);
            }
        }
        initialized_=true;
        lcd.endWrite();
    }
};
}
