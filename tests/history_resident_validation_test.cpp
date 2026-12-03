#include "../storage/history_validation.hpp"
#include <iostream>
#include <memory>
#include <stdexcept>
using namespace genesis;
using namespace genesis::storage;
static void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
// Contract fixture: one committed external death. Resident records are
// deliberately in reverse identity order, but increasing death times.
struct Index {
    DeathRecord row{};
    std::uint64_t world_seed{};
    bool omit{};
    std::uint64_t seed() const noexcept{return world_seed;}
    std::uint64_t count() const noexcept{return 1;}
    const DeathRecord* last() const noexcept{return &row;}
    const DeathRecord* find(std::uint64_t id) const noexcept{return id==row.citizen.id?&row:nullptr;}
    template<class Visit> bool visit(const Visit& visit) const{return omit||visit(row);}
};
static DeathRecord dead(std::uint64_t id,std::uint64_t tick){
    Citizen c{};c.id=id;c.parent1=1;c.parent2=2;c.birth_tick=1;
    c.health=0;c.thirst=100;
    return {c,tick,DeathCause::dehydration};
}
int main(){
    try{
        auto owner=std::make_unique<World>();auto& w=*owner;initialize(w,42);
        const auto adult=20*ticks_per_year;
        w.tick=adult+history_capacity+100;
        w.archive_count=history_capacity-1;w.descendant_count=1;
        w.next_citizen_id=history_capacity+4;
        Index index{dead(3,adult+1),w.seed,false};
        for(std::size_t i=0;i<w.archive_count;++i)
            w.archive[i]=dead(history_capacity+2-i,adult+2+i);
        auto& c=w.descendants[0];c.id=w.next_citizen_id-1;
        c.parent1=4;c.parent2=history_capacity+2;c.birth_tick=adult;
        check(valid_history_view(w,index),"full bounded resident tail with reverse identity order");
        ResidentDeaths resident{};
        check(resident.build(w),"index build");
        for(std::size_t i=0;i<w.archive_count;++i)
            check(resident.find(w,w.archive[i].citizen.id)==&w.archive[i],"exact resident identity lookup");
        check(!resident.find(w,3)&&!resident.find(w,c.id),"external and live identities not in tail");
        const auto saved=w.archive[1].citizen.id;
        w.archive[1].citizen.id=w.archive[0].citizen.id;
        check(!valid_history_view(w,index),"duplicate resident ID rejected");
        w.archive[1].citizen.id=saved;
        w.archive[0].death_tick=adult;
        check(!valid_history_view(w,index),"out-of-order death rejected");
        w.archive[0].death_tick=adult+2;
        c.birth_tick=adult+3;
        check(!valid_history_view(w,index),"parent died before child birth");
        c.birth_tick=adult;
        index.row.citizen.health=100;
        check(!valid_history_view(w,index),"invalid external death rejected");
        index.row.citizen.health=0;
        index.omit=true;
        check(!valid_history_view(w,index),"incomplete prefix visitor rejected");
        index.omit=false;
        check(valid_history_view(w,index),"restored valid history");
        std::cout<<"PASS bounded resident identity lookup and complete history validation\n";return 0;
    }catch(const std::exception& ex){std::cerr<<"FAIL "<<ex.what()<<'\n';return 1;}
}
