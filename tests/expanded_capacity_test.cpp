#define PG_DISPOSABLE_SCALE_PROBE
#define PG_DISPOSABLE_4096_PROBE
#define PG_DISPOSABLE_8192_PROBE
#include "parent_tiles.hpp"
#include "admission_headroom.hpp"
#include <iostream>
#include <memory>
#include <vector>
#include <stdexcept>
using namespace genesis;
static void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
int main(){
    try{
        static_assert(descendant_capacity==8192&&history_capacity==16384);
        auto w=std::make_unique<World>();
        initialize(*w,43);
        check(valid_population(*w),"larger profile initialization");
        const auto h=admission_headroom(*w);
        check(h.valid&&h.active_remaining==8192&&h.history_remaining==16384,"capacity reporting");
        detail::ParentTiles index{};
        Citizen p{};p.x=20;p.y=20;
        index.add(p,2);index.add(p,31);index.add(p,32);
        index.add(p,8193);
        p.x=99;index.add(p,4097);
        index.sort();
        p.x=20;
        std::vector<std::size_t> found;
        index.later_neighbors(p,2,[&](std::size_t slot){found.push_back(slot);});
        check(found==std::vector<std::size_t>({31,32,8193}),"sparse high slots and order");
        found.clear();p.x=99;
        index.later_neighbors(p,4097,[&](std::size_t slot){found.push_back(slot);});
        check(found.empty(),"no stale bits after tile switch");
        found.clear();p.x=20;
        index.later_neighbors(p,31,[&](std::size_t slot){found.push_back(slot);});
        check(found==std::vector<std::size_t>({32,8193}),"rebuild and exact order");
        detail::ParentTiles small{};small.add(p,2);small.add(p,3);small.sort();
        check(small.used_words==1,"bounded occupied prefix");
        found.clear();small.later_neighbors(p,2,[&](std::size_t slot){found.push_back(slot);});
        check(found==std::vector<std::size_t>({3}),"small prefix");
        // Identity indices must represent slots above the former limit.
        w->tick=1;w->descendant_count=8192;w->next_citizen_id=8195;
        for(std::size_t i=0;i<w->descendant_count;++i){
            auto& c=w->descendants[i];c=Citizen{};
            c.id=i+3;c.parent1=1;c.parent2=2;c.birth_tick=1;
        }
        check(valid_population(*w),"full active array and identity index");
        const auto full=admission_headroom(*w);
        check(full.valid&&full.blocked&&!full.active_remaining,"visible technical stop");
        w->descendants[8191].id=w->descendants[8190].id;
        check(!valid_population(*w),"duplicate high identity rejected");
        std::cout<<"PASS expanded host bounds and sparse neighborhood ordering\n";
        return 0;
    }catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}
}
