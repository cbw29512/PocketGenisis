#include "settlement_view.hpp"
#include <array>
#include <iostream>
#include <stdexcept>
using namespace genesis;
using namespace genesis::settlement_view;
static void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
int main(){
    try{
        Footprint view{};
        const std::uint16_t village[]={101};
        check(summarize(village,1,view)&&view.tiles==1&&view.span_x()==1&&view.span_y()==1,
              "village single tile");
        const std::uint16_t town[]={101,102,201,202};
        check(summarize(town,4,view)&&view.mapped_area_m2()==4000000&&view.span_x()==2&&view.span_y()==2,
              "town footprint");
        std::array<std::uint16_t,400> metro{};
        for(unsigned y=0;y<20;++y)for(unsigned x=0;x<20;++x)
            metro[y*20+x]=static_cast<std::uint16_t>((y+10)*width+x+5);
        check(summarize(metro.data(),metro.size(),view)&&view.tiles==400&&
              view.mapped_area_m2()==400000000&&view.span_x()==20&&view.span_y()==20,
              "large footprint");
        const std::uint16_t irregular[]={101,102,201};
        check(summarize(irregular,3,view)&&view.mapped_area_m2()==3000000&&
              view.span_x()==2&&view.span_y()==2,"do not claim empty bounding-box cell");
        const std::uint16_t duplicate[]={101,101},unsorted[]={102,101},outside[]={6000};
        check(!summarize(duplicate,2,view)&&!summarize(unsorted,2,view)&&
              !summarize(outside,1,view)&&!summarize(nullptr,1,view)&&view.tiles==3,
              "reject invalid membership without changing last valid view");
        check(summarize(nullptr,0,view)&&!view.tiles&&!view.span_x()&&!view.span_y(),
              "empty footprint");
        std::cout<<"PASS: settlement view, irregular area, bounds and invalid membership\n";
        return 0;
    }catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<'\n';return 1;}
}
