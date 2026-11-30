#include "mortal_research.hpp"
#include <cassert>
#include <iostream>
#include <memory>
using namespace genesis;
using namespace genesis::discovery;

int main(){
    auto storage=std::make_unique<World>();auto& w=*storage;
    initialize(w,43);w.tick=20*ticks_per_year;
    w.descendant_count=2;
    for(unsigned i=0;i<2;++i){
        auto& c=w.descendants[i];c.id=i+3;c.x=50;c.y=30;
        c.birth_tick=1;c.health=100;c.action=Action::idle;
    }
    auto& tile=w.tiles[30*width+50];tile={100,100,100,100};
    MortalExperiment job{};PersonalKnowledge<10> p{};p.owner_id=4;
    std::array<Record,tech_count> first{};
    PersonalKnowledge<10> founder{};founder.owner_id=1;
    assert(begin_mortal(w,job,founder,stable_id(fire)).kind==EventKind::none);
    assert(begin_mortal(w,job,p,stable_id(cooking)).kind==EventKind::none);
    w.descendants[1].birth_tick=w.tick-5*ticks_per_year;
    assert(begin_mortal(w,job,p,stable_id(fire)).kind==EventKind::none);
    w.descendants[1].birth_tick=1;
    assert(begin_mortal(w,job,p,stable_id(fire)).kind==EventKind::started);
    assert(job.owner_id==4&&tile.wood==98&&tile.stone==99);
    assert(progress_mortal(w,job,p,first).kind==EventKind::none&&job.work==0);
    // Compact the active array as if another citizen died.
    w.descendants[0]=w.descendants[1];w.descendant_count=1;
    // Choose a deterministic stream state with an admitted success, without
    // consuming the world's stream during fixture selection.
    for(std::uint64_t seed=0;;++seed){
        Rng probe{seed};std::uint32_t roll{};probe.bounded(100,roll);
        if(roll<chance(w.descendants[0],fire,w.tick)){w.streams[research].state=seed;break;}
    }
    Event result{};
    for(unsigned i=0;i<work_required;++i){++w.tick;result=progress_mortal(w,job,p,first);}
    assert(!job.active);
    assert(result.founder==4);
    assert(result.kind==EventKind::discovered);
    assert(first[fire].founder==4&&p.book.contains(stable_id(fire)));
    assert(begin_mortal(w,job,p,stable_id(stone_tools)).kind==EventKind::started);
    w.descendant_count=0;++w.tick;
    assert(progress_mortal(w,job,p,first).kind==EventKind::abandoned&&!job.active);
    // A full book cannot admit a paid experiment.
    w.descendant_count=1;
    PersonalKnowledge<1> full{};full.owner_id=4;
    assert(full.book.insert(stable_id(fire))==knowledge::Insert::added);
    const auto before=tile.stone;
    assert(begin_mortal(w,job,full,stable_id(stone_tools)).kind==EventKind::none);
    assert(tile.stone==before);
    // A paid failure does not create knowledge or a first-discovery record.
    assert(begin_mortal(w,job,p,stable_id(stone_tools)).kind==EventKind::started);
    for(std::uint64_t seed=0;;++seed){
        Rng probe{seed};std::uint32_t roll{};probe.bounded(100,roll);
        if(roll>=chance(w.descendants[0],stone_tools,w.tick)){w.streams[research].state=seed;break;}
    }
    for(unsigned i=0;i<work_required;++i){++w.tick;result=progress_mortal(w,job,p,first);}
    assert(result.kind==EventKind::failed&&!first[stone_tools].founder&&!p.book.contains(stable_id(stone_tools)));
    std::cout<<"Mortal research: stable ownership, prerequisites, costs, compaction and death verified\n";
}
