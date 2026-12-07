#include "../core/local_conflict_pairs.hpp"
#include <iostream>
#include <memory>
#include <stdexcept>
using namespace genesis;
namespace conflict=local_conflict;
static void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
struct Capture {
    std::array<conflict::Pair,8> pairs{};
    std::size_t size{};
    bool operator()(conflict::Pair p) noexcept {
        if(size==pairs.size())return false;
        pairs[size++]=p;return true;
    }
};
int main(){
    try{
        auto w=std::make_unique<World>();initialize(*w,42);
        w->tick=20*ticks_per_year;w->descendant_count=8;w->next_citizen_id=11;
        for(unsigned i=0;i<8;++i){
            auto& c=w->descendants[i];c.id=3+i;c.birth_tick=1;
            c.parent1=1;c.parent2=2;c.x=i<3?10:i<5?11:i<7?12:13;
            c.y=10;c.health=80;c.hunger=25;c.personality.fill(50);
            if(i==3||i==4){c.hunger=0;c.thirst=25;}
        }
        w->tiles[10*width+10].food=1;
        w->tiles[10*width+11].water=1;
        w->tiles[10*width+12].food=1;
        w->tiles[10*width+13].food=1;
        founder_policy::Sanctuary eden{12,10,1,1};
        auto scratch=std::make_unique<conflict::PairScratch>();
        Capture a,b;
        check(conflict::discover_pairs(*w,*scratch,&eden,[&](auto p) noexcept{return a(p);}),
              "bounded scan");
        check(a.size==2&&a.pairs[0].x==10&&a.pairs[0].claimant_count==3&&
              a.pairs[1].x==11&&a.pairs[1].claimant_count==2&&
              a.pairs[1].resource==conflict::Resource::water,
              "one pair per resource, singleton and Eden excluded");
        check(conflict::discover_pairs(*w,*scratch,&eden,[&](auto p) noexcept{return b(p);}),
              "same snapshot replay");
        for(unsigned i=0;i<a.size;++i){
            const auto p=a.pairs[i];const auto q=b.pairs[i];
            check(p.actor==q.actor&&p.other==q.other&&p.actor!=p.other,
                  "stable distinct participants");
            const conflict::Contact c{p.actor,p.other,p.resource,{true,true,true}};
            check(conflict::assess(*w,c,{1,{30,30,30}},&eden).admitted,
                  "pair and decision share identical claim law");
        }
        check(!conflict::discover_pairs(*w,*scratch,&eden,[](auto) noexcept{return false;}),
              "visitor refusal propagated");
        std::array<bool,3> actors{};
        for(unsigned i=1;i<=32;++i){
            w->seed=i;Capture next;
            check(conflict::discover_pairs(*w,*scratch,&eden,[&](auto p) noexcept{return next(p);}),
                  "seeded ordering");
            actors[next.pairs[0].actor-3]=true;
            // Compare hoisted rank with the original unoptimized sequence.
            for(std::uint64_t id=3;id<11;++id){
                Rng x{w->seed^conflict::pair_domain};Rng y{x.next()^w->tick};
                Rng z{y.next()^id};
                check(conflict::pair_rank_from_prefix(conflict::pair_rank_prefix(*w),id)==z.next(),
                      "rank prefix preserves original word sequence");
            }
            Capture filtered;
            check(conflict::discover_pairs(*w,*scratch,&eden,[&](auto p) noexcept{return filtered(p);},true)&&
                  filtered.size==1&&scratch->size==2&&
                  filtered.pairs[0].actor==next.pairs[1].actor&&
                  filtered.pairs[0].other==next.pairs[1].other&&
                  filtered.pairs[0].claimant_count==next.pairs[1].claimant_count,
                  "water-only discovery preserves selected pair and avoids food scratch");
        }
        check(actors[0]&&actors[1]&&actors[2],"actor not permanently fixed by lowest ID");
        w->descendants[1].id=3;Capture invalid;
        check(!conflict::discover_pairs(*w,*scratch,&eden,[&](auto p) noexcept{return invalid(p);})&&
              !invalid.size,"duplicate identity refused before any publication");
        check(!conflict::discover_pairs(*w,*scratch,&eden,[&](auto p) noexcept{return invalid(p);},true)&&
              !invalid.size,"filtered discovery still validates all identities");
        check(w->tiles[10*width+10].food==1&&w->archive_count==0,
              "no mutation to stock or mortality");
        std::cout<<"PASS bounded local conflict pair discovery\n";return 0;
    }catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}
}
