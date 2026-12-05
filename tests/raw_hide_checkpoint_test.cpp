#define PG_LAB_HARVEST_EVIDENCE
#define PG_LAB_RAW_HIDE_EXPERIMENT
#include "../tools/lab_full_profile.hpp"
// Establish all integrated layout flags before the ecology codec.
#include "../core/integrated_world.hpp"
#include "../storage/lab_ecology_component.hpp"
#include <iostream>
#include <memory>
#include <stdexcept>

using namespace genesis;
static void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
int main(){
    try{
        hides::Store s{};
        hides::record(s,10,wildlife::deer,1);
        hides::record(s,10,wildlife::rabbit,2);
        hides::record(s,11,wildlife::chicken,2);
        check(s.produced==3&&s.count==2&&hides::valid(s,2),"species yield or lot accounting");
        hides::expire(s,1+hides::lifetime);
        check(s.spoiled==2&&s.count==1&&s.lots[0].units==1,"older hide deadline reset");
        hides::expire(s,2+hides::lifetime);
        check(s.spoiled==3&&hides::valid(s,2+hides::lifetime),"expiry conservation");
        s={};
        for(unsigned n=0;n<hides::slots+1;++n)hides::record(s,n,wildlife::cattle,1);
        check(s.count==hides::slots&&s.discarded==3&&s.produced==3*(hides::slots+1),
              "capacity overflow erased or invented material");
        check(hides::valid(s,1),"full ledger conservation");
        auto malformed=s;malformed.lots[0].units=4;
        check(!hides::valid(malformed,1),"invalid material units admitted");
        malformed=s;malformed.produced++;
        check(!hides::valid(malformed,1),"fabricated material admitted");
        hides::expire(s,1+hides::lifetime);
        check(s.count==0&&s.spoiled==3*hides::slots&&hides::valid(s,1+hides::lifetime),
              "full ledger expiry");
        // Real ecology component round trip with a nonzero raw stock and
        // actual animal removal. Full validation must match source counters.
        auto sim=std::make_unique<integrated::Simulation>();
        check(sim->create(47),"create world");
        auto state=std::make_unique<integrated::State>(sim->state());
        std::size_t tile=0;
        for(;tile<state->wild.tiles.size();++tile)
            if(state->wild.tiles[tile].count[wildlife::deer]&&
               state->world.tiles[tile].surface==Surface::land)break;
        check(tile<state->wild.tiles.size(),"seed has no deer on land");
        auto& t=state->wild.tiles[tile];
        harvest::Receipt receipt{};
        check(wildlife::take_meat(t,state->ecology,true,&receipt)&&receipt.species==wildlife::deer,
              "actual harvested deer");
        hides::record(state->wild.raw_hides,tile,receipt.species,state->world.tick);
        check(integrated::valid(*state),"nonzero raw stock failed provenance validation");
        namespace codec=storage::lab_ecology;
        const codec::Context context{state->world.seed,state->world.tick,
            livestock::captures(state->animals),state->animals.meat_produced};
        const auto bytes=codec::encode(*state,context);
        auto decoded=codec::decode(bytes,context);
        check(codec::encode(*decoded,context)==bytes&&
              decoded->wild.raw_hides.produced==2&&decoded->wild.raw_hides.lots[0].tile==tile,
              "raw stock failed checkpoint round trip");
        codec::install(*state,*decoded);
        check(integrated::valid(*state),"decoded raw stock failed integration validation");
        state->wild.raw_hides.produced+=2;state->wild.raw_hides.discarded+=2;
        check(!integrated::valid(*state),"fabricated source passed conservation");
        std::cout<<"PASS raw hide yield, independent expiry, bounded stock, provenance and codec\n";
        return 0;
    }catch(const std::exception& e){
        std::cerr<<"FAIL raw hides: "<<e.what()<<'\n';return 1;
    }
}
