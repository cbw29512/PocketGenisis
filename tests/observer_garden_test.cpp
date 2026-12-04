#include "../tools/lab_full_profile.hpp"
#include "../benchmarks/elecrow/observer_map.hpp"
#include "../benchmarks/elecrow/observer_settings.hpp"
#include "../benchmarks/elecrow/observer_detail_pages.hpp"
#include <iostream>
#include <stdexcept>
using namespace genesis;
static void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
int main(){
    try{
        integrated::Simulation sim;
        check(sim.create(61),"Garden observer world creation failed");
        const auto& state=sim.state();
        const auto& sanctuary=state.garden.sanctuary;
        const auto index=std::size_t(sanctuary.y)*width+sanctuary.x;
        const auto tile=observer::view(state,index);
        check(tile.sanctuary,"Garden tile is not marked on the map");
        check(!observer::view(state,index+2).sanctuary,
              "Garden marker leaked to a neighboring map tile");
        const auto occupancy=garden::inspect(state.world,sanctuary,sanctuary.x,
                                              sanctuary.y,state.knowledge.founder_archive);
        check(occupancy.available&&occupancy.founders==2&&
              occupancy.mortals==0&&occupancy.total()==2,
              "Eden occupancy panel did not use actual residents");
        unsigned rendered=0;
        auto line=[&](auto...){++rendered;};
        observer::garden_page(state,line);
        check(rendered>=9,"Eden panel omitted phase, occupancy or archive rows");

        observer::DisplaySettings settings{};settings.overview=true;
        check(settings.touch(500,390)&&settings.page==observer::StatsPage::garden,
              "Eden navigation tab did not select the Garden page");
        check(settings.touch(600,390)&&settings.page==observer::StatsPage::settings,
              "Settings navigation tab moved to the wrong page");
        check(settings.touch(700,390)&&!settings.overview&&
              settings.page==observer::StatsPage::world,
              "Close navigation tab did not close the observer");
        std::cout<<"PASS Garden map marker, occupancy panel and navigation\n";
        return 0;
    }catch(const std::exception& e){
        std::cerr<<"FAIL Garden observer: "<<e.what()<<'\n';return 1;
    }
}
