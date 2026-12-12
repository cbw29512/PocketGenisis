// Real unified creation and checkpoint; no long run or new extraction owner.
#define PG_LAB_MVP_WIRING_EXPERIMENT
#define PG_CONFLICT_GATE_FACES 500
#define PG_CONFLICT_ESCALATION_FACES 500
#define PG_CONFLICT_MAX_DAMAGE 100
#include "../tools/lab_full_profile.hpp"
#include "../storage/lab_full_checkpoint.hpp"
#include <iostream>
#include <memory>
#include <stdexcept>
using namespace genesis;
namespace tr=terrain_resources;
static void check(bool ok,const char* message){if(!ok)throw std::runtime_error(message);}
int main(){
    try{
        static_assert(unsigned(tr::Mineral::count)==14);
        for(const auto seed:{1u,42u,47u}){
            auto sim=std::make_unique<integrated::Simulation>();
            check(sim->create(seed)&&sim->configure_cadence(43200),"world with all natural endowments rejected");
            const auto& state=sim->state();
            std::array<unsigned,unsigned(tr::Mineral::count)> land{};
            for(unsigned i=0;i<state.minerals.deposits.size();++i){
                const auto& d=state.minerals.deposits[i];
                check(!d.discovered,"undiscovered resources leaked into initial knowledge");
                if(state.world.tiles[i].surface==Surface::land)land[unsigned(d.kind)]+=d.remaining;
            }
            for(unsigned k=1;k<land.size();++k)
                check(land[k]>=world_admission::min_mineral_units&&state.founding.report.ore[k]>=land[k],
                    "generation accepted missing natural resource");
            // Retained old mineral distribution on this accepted seed: the
            // additional endowments occupy only historically empty patches.
            for(unsigned i=0;i<state.minerals.deposits.size();++i){
                const auto& d=state.minerals.deposits[i];
                const auto block=(i/width/5)*((width+4)/5)+(i%width)/5;
                Rng seam{state.world.seed^UINT64_C(0x4d494e4552414c31)^block};
                std::uint32_t roll{};seam.bounded(100,roll);
                const auto original=tr::select(state.terrain.cells[i].biome,roll);
                if(original!=tr::Mineral::none)
                    check(d.kind==original,"new geology replaced existing deposit");
            }
            auto depleted=std::make_unique<tr::State>(state.minerals);
            for(auto& d:depleted->deposits)
                if(d.kind==tr::Mineral::lithium)d.remaining=0;
            const auto missing=world_admission::inspect(state.world,state.terrain,*depleted,
                state.wild,state.fish,&state.drainage);
            check(!missing.accepted&&missing.ore[unsigned(tr::Mineral::lithium)]==0,
                  "missing natural stock was accepted or regenerated");
            const auto checkpoint=storage::lab_full_checkpoint::encode(state);
            const auto loaded=storage::lab_full_checkpoint::decode(checkpoint);
            for(unsigned i=0;i<state.minerals.deposits.size();++i){
                const auto& a=state.minerals.deposits[i];const auto& b=loaded->state->minerals.deposits[i];
                check(a.kind==b.kind&&a.remaining==b.remaining&&a.discovered==b.discovered,
                      "natural endowment lost or unlocked by checkpoint");
            }
            check(storage::lab_full_checkpoint::encode(*loaded->state)==checkpoint,"canonical checkpoint changed");
        }
        std::cout<<"PASS real unified origins: all 13 finite natural categories present, hidden and persisted\n";
    }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
}
