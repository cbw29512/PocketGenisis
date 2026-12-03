#include "../benchmarks/elecrow/observer_structure_art.hpp"
#include <array>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>

using namespace genesis;
using namespace genesis::observer;

static void check(bool ok,const char* why) {
    if(!ok)throw std::runtime_error(why);
}

int main() {
    try {
        const std::array<construction::Kind,6> kinds{{
            construction::campfire,construction::hut,construction::store,
            construction::field,construction::channel,construction::enclosure
        }};
        std::array<std::array<std::uint8_t,7>,6> masks{};
        std::array<std::uint16_t,6> colors{};
        for(std::size_t i=0;i<kinds.size();++i) {
            const auto art=structure_art(kinds[i]);
            colors[i]=art.body_color;
            bool visible=false;
            for(unsigned row=0;row<7;++row) {
                masks[i][row]=structure_mask(art,row);
                visible=visible||masks[i][row]!=0;
            }
            check(visible,"each implemented construction type has a visible silhouette");
            check(structure_has_pixel(art,0,0)==((masks[i][0]&0x80u)!=0),
                  "pixel lookup uses left-to-right screen coordinates");
            check(!structure_has_pixel(art,8,0)&&!structure_has_pixel(art,0,7),
                  "art is bounded to the seven-row silhouette area");
        }
        for(std::size_t i=0;i<kinds.size();++i)for(std::size_t j=i+1;j<kinds.size();++j) {
            check(masks[i]!=masks[j],"every implemented structure type has a distinct silhouette");
            check(colors[i]!=colors[j],"every implemented structure type has a distinct primary color");
        }

        check(structure_progress_pixels(construction::Stage::empty,20,20)==0,
              "empty sites never render a progress bar");
        check(structure_progress_pixels(construction::Stage::building,0,20)==0,
              "new construction starts with an empty progress bar");
        check(structure_progress_pixels(construction::Stage::building,1,20)==1,
              "first real work unit becomes visible");
        check(structure_progress_pixels(construction::Stage::building,10,20)==4,
              "half-complete work displays half a progress bar");
        check(structure_progress_pixels(construction::Stage::building,20,20)==8,
              "all eight progress pixels display at full work");
        check(structure_progress_pixels(construction::Stage::complete,0,20)==8,
              "completed structures display a full progress bar");
        check(structure_progress_pixels(construction::Stage::abandoned,10,20)==4,
              "abandoned structures retain their actual completed work");
        check(structure_progress_pixels(construction::Stage::building,20,0)==0,
              "invalid zero-work blueprints do not divide by zero");

        for(unsigned slot=0;slot<construction::site_count;++slot) {
            const auto art=structure_art(construction::kind_at(slot));
            unsigned original=0,surviving=0;
            for(unsigned y=0;y<7;++y)for(unsigned x=0;x<8;++x) {
                if(!structure_has_pixel(art,x,y))continue;
                ++original;
                if(!structure_ruin_gap(slot,x,y))++surviving;
            }
            check(structure_ruin_gap(slot,2,3)==structure_ruin_gap(slot,2,3),
                  "ruin damage is deterministic");
            check(surviving>0&&surviving<original,
                  "each abandoned structure retains a visibly broken silhouette");
        }

        auto state=std::make_unique<integrated::State>();
        state->sites.sites[0].stage=construction::Stage::complete;
        state->sites.sites[0].tile=77;
        state->sites.sites[1].stage=construction::Stage::abandoned;
        state->sites.sites[1].tile=88;
        check(structure_slot_at(*state,77)==0&&structure_slot_at(*state,88)==1,
              "tile inspection resolves actual structure slots");
        check(structure_slot_at(*state,99)==-1,
              "tiles without construction do not invent a structure");
        state->sites.sites[0].stage=construction::Stage::empty;
        check(structure_slot_at(*state,77)==-1,
              "empty construction slots are not rendered");

        check(std::string(structure_stage_label(construction::Stage::building))=="Building",
              "construction stage label is exposed");
        check(std::string(structure_stage_label(construction::Stage::complete))=="Complete",
              "completion stage label is exposed");
        check(std::string(structure_stage_label(construction::Stage::abandoned))=="Abandoned",
              "abandoned stage label is exposed");

        for(unsigned slot=0;slot<construction::site_count;++slot) {
            const auto art=structure_art(construction::kind_at(slot));
            bool visible=false;
            for(unsigned row=0;row<7;++row)visible=visible||structure_mask(art,row)!=0;
            check(visible,"every extra site slot maps to a supported structure identity");
        }

        std::cout<<"PASS distinct structure silhouettes, construction stages and progress\n";
        return 0;
    } catch(const std::exception& e) {
        std::cerr<<"FAIL "<<e.what()<<'\n';
        return 1;
    }
}
