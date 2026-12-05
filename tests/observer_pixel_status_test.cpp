#include "../benchmarks/elecrow/observer_pixel_layout.hpp"
#include "../benchmarks/elecrow/observer_pixel_status.hpp"
#include <array>
#include <iostream>
#include <set>
#include <stdexcept>
#include <string>
#include <utility>

using namespace genesis;
using namespace genesis::observer;

static void check(bool ok,const char* why){
    if(!ok)throw std::runtime_error(why);
}

int main(){
    try{
        Citizen pixel{};
        check(primary_pixel_status(pixel)==PixelStatus::healthy,"default Pixel is healthy");

        pixel.hunger=12;
        check(primary_pixel_status(pixel)==PixelStatus::hungry,"urgent hunger is orange status");
        pixel.hunger=0;pixel.thirst=12;
        check(primary_pixel_status(pixel)==PixelStatus::dehydrated,"urgent thirst is blue status");
        pixel.hunger=12;
        check(primary_pixel_status(pixel)==PixelStatus::dehydrated,"water wins equal-need priority");
        pixel.hunger=20;pixel.thirst=12;
        check(primary_pixel_status(pixel)==PixelStatus::hungry,"larger urgent need wins display priority");

        pixel.hunger=0;pixel.thirst=0;pixel.diseases[0].illness=1;
        check(primary_pixel_status(pixel)==PixelStatus::sick,"active disease is sick status");
        pixel.hunger=12;
        check(primary_pixel_status(pixel)==PixelStatus::hungry,"urgent need outranks noncritical illness");
        pixel.hunger=0;pixel.diseases[0].illness=0;pixel.fatigue=fatigue::sleep_at;
        check(primary_pixel_status(pixel)==PixelStatus::exhausted,"sleep threshold is exhausted status");
        pixel.fatigue=0;pixel.health=70;
        check(primary_pixel_status(pixel)==PixelStatus::recovering,"eligible low-health Pixel is recovering");
        pixel.health=founder_incapacitation_health;
        check(primary_pixel_status(pixel)==PixelStatus::critical,"existing incapacitation boundary is critical view");
        pixel.health=100;pixel.hunger=100;
        check(primary_pixel_status(pixel)==PixelStatus::critical,"full hunger triggers critical status");
        pixel.hunger=0;pixel.thirst=100;
        check(primary_pixel_status(pixel)==PixelStatus::critical,"full thirst triggers critical status");

        const std::array<PixelStatus,7> statuses{{
            PixelStatus::healthy,PixelStatus::hungry,PixelStatus::dehydrated,
            PixelStatus::sick,PixelStatus::exhausted,PixelStatus::recovering,
            PixelStatus::critical
        }};
        std::set<std::uint16_t> colors;
        for(const auto status:statuses)colors.insert(pixel_status_color(status));
        check(colors.size()==statuses.size(),"every Pixel status has a distinct RGB565 color");

        Citizen multi{};
        multi.health=80;multi.hunger=12;multi.thirst=12;multi.fatigue=fatigue::sleep_at;
        const auto flags=pixel_conditions(multi);
        check((flags&condition_hungry)&&(flags&condition_dehydrated)&&
              (flags&condition_exhausted)&&(flags&condition_recovering),
              "all simultaneous active conditions are retained");
        char first[48]{},second[48]{};
        pixel_condition_lines(multi,first,sizeof(first),second,sizeof(second));
        check(std::string(first).find("dehydrated")!=std::string::npos&&
              std::string(first).find("hungry")!=std::string::npos,
              "first condition line is complete");
        check(std::string(second).find("recovering")!=std::string::npos,
              "second condition line retains overflow conditions");
        multi.diseases[0].illness=1;
        check(pixel_conditions(multi)&condition_sick,"illness flag is independent of other conditions");
        check(!(pixel_conditions(multi)&condition_recovering),
              "illness prevents the existing recovery state");

        World world{};
        world.founders[0].id=1;world.founders[1].id=2;
        world.founders[0].x=5;world.founders[0].y=5;
        world.founders[1].x=5;world.founders[1].y=5;
        world.descendant_count=66;
        for(std::size_t i=0;i<world.descendant_count;++i){
            auto& citizen=world.descendants[i];
            citizen.id=i+3;citizen.x=5;citizen.y=5;
        }
        PixelLayout layout;
        layout.build(world);
        check(layout.overflow_count()==4,"more than 64 residents are reported as visual overflow");
        std::set<std::pair<int,int>> occupied;
        unsigned visible=0,hidden=0;
        std::array<std::pair<int,int>,68> first_positions{};
        auto record=[&](const Citizen& citizen,std::size_t index){
            int x{},y{};
            if(!layout.position(world,citizen,x,y)){++hidden;return;}
            check(x/8==citizen.x&&y/8==citizen.y,"screen marker remains inside authoritative world tile");
            check(occupied.insert({x,y}).second,"two residents never overwrite the same screen pixel");
            first_positions[index]={x,y};++visible;
        };
        record(world.founders[0],0);record(world.founders[1],1);
        for(std::size_t i=0;i<world.descendant_count;++i)record(world.descendants[i],i+2);
        check(visible==64&&hidden==4,"one unique screen pixel per visible resident up to tile capacity");

        layout.build(world);
        std::set<std::pair<int,int>> repeated;
        auto repeat=[&](const Citizen& citizen,std::size_t index){
            int x{},y{};
            if(layout.position(world,citizen,x,y)){
                check(first_positions[index]==std::pair<int,int>{x,y},
                      "same world and stable IDs produce the same pixel slots");
                repeated.insert({x,y});
            }
        };
        repeat(world.founders[0],0);repeat(world.founders[1],1);
        for(std::size_t i=0;i<world.descendant_count;++i)repeat(world.descendants[i],i+2);
        check(repeated.size()==64&&layout.overflow_count()==4,"repeat layout remains deterministic");

        const auto crowded_tile=5u*width+5u;
        const auto empty_neighbor=5u*width+6u;
        const auto crowded_signature=layout.tile_signature(crowded_tile);
        const auto empty_signature=layout.tile_signature(empty_neighbor);
        world.descendants[0].x=6;
        layout.build(world);
        check(layout.overflow_count()==3,"moving a resident frees a visual slot without changing population");
        check(layout.tile_signature(crowded_tile)!=crowded_signature&&
              layout.tile_signature(empty_neighbor)!=empty_signature,
              "moving a Pixel invalidates both its old and new tile backgrounds");
        const auto status_signature=layout.tile_signature(empty_neighbor);
        world.descendants[0].hunger=12;
        layout.build(world);
        check(layout.tile_signature(empty_neighbor)!=status_signature,
              "a status-color change invalidates only its affected tile signature");
        int moved_x{},moved_y{};
        check(layout.position(world,world.descendants[0],moved_x,moved_y)&&moved_x/8==6&&moved_y/8==5,
              "moved Pixel is rendered in its real tile");

        world.descendants[0].x=5; // Restore the resident moved by the dirty-tile fixture.
        world.descendant_count=63;
        layout.build(world);
        const auto tile=std::size_t(5)*width+5;
        const auto residents=tile_residents(world,layout,tile);
        check(residents.actual==65&&residents.visible==64,"tile reports 65 residents but only 64 visible");
        int fx{},fy{};
        check(layout.position(world,world.founders[0],fx,fy),"visible founder hit fixture");
        const PixelMarker marks[]={{1,fx,fy}};
        const auto tile_hit=pick_map(fx,fy,InspectMode::tile,marks,1);
        check(!tile_hit.pixel&&tile_hit.tile_plus_one==tile+1,
              "Tile mode opens occupied terrain and structures even on a visible Pixel");
        const auto pixel_hit=pick_map(fx,fy,InspectMode::pixel,marks,1);
        check(pixel_hit.pixel==1&&!pixel_hit.tile_plus_one,"Pixel mode still opens a visible Pixel");
        const auto empty=pick_map(48,40,InspectMode::pixel,marks,1);
        check(!empty.pixel&&empty.tile_plus_one==tile+2,"nearby Pixel cannot capture an empty neighbor");
        check(tile_residents(world,layout,tile+1).actual==0,"empty neighbor is reported empty");
        const auto outside=pick_map(800,480,InspectMode::tile,marks,1);
        check(!outside.pixel&&!outside.tile_plus_one,"outside coordinates select nothing");

        const auto before_hunger=multi.hunger,before_thirst=multi.thirst;
        const auto before_health=multi.health,before_fatigue=multi.fatigue;
        (void)primary_pixel_status(multi);
        (void)pixel_conditions(multi);
        check(multi.hunger==before_hunger&&multi.thirst==before_thirst&&
              multi.health==before_health&&multi.fatigue==before_fatigue,
              "observer status projection never mutates simulation state");

        std::cout<<"PASS Pixel status colors, simultaneous conditions and one-pixel map layout\n";
        return 0;
    }catch(const std::exception& e){
        std::cerr<<"FAIL "<<e.what()<<'\n';
        return 1;
    }
}
