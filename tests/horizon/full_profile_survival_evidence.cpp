// Observe the actual full lab profile, not the reduced legacy fixture.
#include "../../tools/lab_full_profile.hpp"
#include "../../storage/lab_full_checkpoint.hpp"
#include <array>
#include <cstdlib>
#include <iostream>
#include <memory>
#include <stdexcept>
using namespace genesis;
namespace codec=storage::lab_full_checkpoint;
static void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
int main(int argc,char** argv){
    try{
        if(argc!=2)throw std::runtime_error("expected requested seed");
        const auto seed=std::stoull(argv[1]);
        auto sim=std::make_unique<integrated::Simulation>();
        check(sim->create(seed),"full profile creation");
        std::size_t reported=0;
        for(unsigned year=1;year<=2;++year){
            const auto end=std::uint64_t(year)*ticks_per_year;
            while(sim->state().world.tick<end){
                check(sim->step(60),"full profile tick");
                const auto& w=sim->state().world;
                while(reported<w.archive_count){
                    const auto& death=w.archive[reported++];
                    const auto& p=death.citizen;
                    const auto tile=std::size_t(p.y)*width+p.x;
                    check(tile<w.tiles.size()&&death.death_tick>=p.birth_tick,"valid archived identity");
                    unsigned parents=0,near=0;
                    for(auto id:{p.parent1,p.parent2}){
                        if(const auto* c=live_citizen(w,id)){
                            ++parents;
                            near+=distance_between(p,*c)<=1;
                        }
                    }
                    std::cout<<"FULL_SURVIVAL_DEATH seed="<<seed<<" accepted="<<w.seed
                             <<" id="<<p.id<<" tick="<<death.death_tick
                             <<" age_ticks="<<death.death_tick-p.birth_tick
                             <<" cause="<<unsigned(death.cause)
                             <<" thirst="<<unsigned(p.thirst)<<" hunger="<<unsigned(p.hunger)
                             <<" tile_water="<<w.tiles[tile].water
                             <<" tile_food="<<w.tiles[tile].food
                             <<" parents_alive="<<parents<<" parents_near="<<near<<"\n";
                }
            }
            check(integrated::valid(sim->state()),"year boundary invariant");
            const auto bytes=codec::encode(sim->state());
            const auto snapshot=codec::decode(bytes);
            auto restored=std::make_unique<integrated::Simulation>();
            check(snapshot&&codec::install(*restored,*snapshot),"full profile restore");
            check(codec::encode(restored->state())==bytes,"canonical full-profile checkpoint");
            const auto& w=sim->state().world;
            std::array<unsigned,7> causes{};
            for(std::size_t i=0;i<w.archive_count;++i){
                const auto cause=unsigned(w.archive[i].cause);
                check(cause>0&&cause<causes.size(),"known cause");
                ++causes[cause];
            }
            std::cout<<"FULL_SURVIVAL_YEAR seed="<<seed<<" accepted="<<w.seed<<" year="<<year
                     <<" living_mortals="<<w.descendant_count<<" archive="<<w.archive_count
                     <<" starvation="<<causes[1]<<" dehydration="<<causes[2]
                     <<" old_age="<<causes[3]<<" childbirth="<<causes[4]
                     <<" disease="<<causes[5]<<" parental_childbirth="<<causes[6]
                     <<" checkpoint_bytes="<<bytes.size()<<"\n";
            // Continue the restored owner: the actual next year must run
            // under the same versioned profile, without an invented reset.
            sim=std::move(restored);
        }
        std::cout<<"PASS full-profile two-year survival evidence and annual checkpoint restoration\n";
        return 0;
    }catch(const std::exception& e){std::cerr<<"FAIL full survival evidence: "<<e.what()<<'\n';return 1;}
}
