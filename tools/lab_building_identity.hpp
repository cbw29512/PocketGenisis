#pragma once
#include "../core/integrated_world.hpp"

namespace genesis::lab {
inline const char* building_stage_name(construction::Stage stage) noexcept {
    switch(stage) {
        case construction::Stage::empty:return "empty";
        case construction::Stage::building:return "building";
        case construction::Stage::complete:return "complete";
        case construction::Stage::abandoned:return "abandoned";
    }
    return "invalid";
}
inline const char* building_event_name(construction::EventKind kind) noexcept {
    switch(kind) {
        case construction::EventKind::started:return "started";
        case construction::EventKind::resumed:return "resumed";
        case construction::EventKind::completed:return "completed";
        case construction::EventKind::abandoned:return "abandoned";
        case construction::EventKind::none:return "none";
    }
    return "invalid";
}
inline bool valid_building_identities(const integrated::State& s) noexcept {
    for(unsigned i=0;i<construction::site_count;++i) {
        const auto& site=s.sites.sites[i];
        if(site.stage==construction::Stage::empty)continue;
        const auto required=construction::blueprints[construction::kind_at(i)].work;
        if(!site.started||site.started>s.world.tick||site.tile>=s.world.tiles.size()||
           site.work>required||site.last_work<site.started||site.last_work>s.world.tick||
           unsigned(site.stage)>unsigned(construction::Stage::abandoned))return false;
        if(site.stage==construction::Stage::building&&site.finished)return false;
        if((site.stage==construction::Stage::complete||site.stage==construction::Stage::abandoned)&&
           (site.finished<site.started||site.finished>s.world.tick))return false;
        if(site.stage==construction::Stage::complete&&site.work!=required)return false;
        if(site.stage==construction::Stage::building&&site.work>=required)return false;
        for(unsigned j=0;j<i;++j)
            if(s.sites.sites[j].stage!=construction::Stage::empty&&
               s.sites.sites[j].started==site.started)return false;
    }
    return true;
}
inline int building_site_for_event(const integrated::State& s,
                                   const construction::Event& event) noexcept {
    int found=-1;
    for(unsigned i=0;i<construction::site_count;++i) {
        const auto& site=s.sites.sites[i];
        if(site.stage==construction::Stage::empty||site.tile!=event.tile||
           construction::kind_at(i)!=static_cast<construction::Kind>(event.type))continue;
        if(found>=0)return -2;
        found=static_cast<int>(i);
    }
    return found;
}


}
