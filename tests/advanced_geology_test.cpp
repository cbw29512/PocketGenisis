#define PG_DISPOSABLE_SCALE_PROBE
#define PG_ADVANCED_GEOLOGY_LAB_PROBE
#include "terrain_resources.hpp"
#include <iostream>
#include <memory>
#include <stdexcept>

using namespace genesis;
namespace tr=terrain_resources;
using M=tr::Mineral;
static void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}

int main(){
    try{
        auto terrain=std::make_unique<terrain_probe::State>();
        auto a=std::make_unique<tr::State>(),b=std::make_unique<tr::State>();
        std::array<unsigned,unsigned(M::count)> observed{};
        constexpr unsigned patch=5;
        for(std::uint64_t seed=42;seed<50;++seed){
            terrain_probe::generate(*terrain,seed);
            tr::generate(*a,*terrain,seed);
            tr::generate(*b,*terrain,seed);
            check(tr::valid(*a)&&tr::valid(*b),"valid generated deposits");
            for(unsigned y=0;y<height;++y)for(unsigned x=0;x<width;++x){
                const auto i=y*width+x;
                const auto& d=a->deposits[i];const auto& copy=b->deposits[i];
                check(d.kind==copy.kind&&d.remaining==copy.remaining&&!d.discovered,
                      "deterministic hidden geology");
                const auto block=(y/patch)*((width+patch-1)/patch)+x/patch;
                Rng seam{seed^0x4d494e4552414c31ULL^std::uint64_t(block)};
                std::uint32_t roll{};seam.bounded(100,roll);
                const auto legacy=tr::select(terrain->cells[i].biome,roll);
                if(legacy!=M::none){
                    Rng grade{seed^0x47524144454d494eULL^std::uint64_t(i)};
                    std::uint32_t amount{};grade.bounded(tr::richness(legacy),amount);
                    check(d.kind==legacy&&d.remaining==amount+1,"legacy stock unchanged");
                }else check(d.kind==M::none||unsigned(d.kind)>=tr::legacy_mineral_count,
                           "new minerals fill empty cells only");
                observed[unsigned(d.kind)]+=d.remaining;
            }
        }
        for(unsigned k=tr::legacy_mineral_count;k<unsigned(M::count);++k)
            check(observed[k]>0,"advanced resource represented across sample seeds");
        tr::Deposit oil{100,M::petroleum,0};
        std::uint16_t inventory=0;
        check(tr::extract(oil,M::petroleum,30,inventory,60)==0&&oil.remaining==100,
              "undiscovered deposit inaccessible");
        oil.discovered=1;
        check(tr::extract(oil,M::natural_gas,30,inventory,60)==0,"wrong resource rejected");
        check(tr::extract(oil,M::petroleum,80,inventory,60)==60&&oil.remaining==40,
              "bounded inventory and conserved transfer");
        check(tr::extract(oil,M::petroleum,80,inventory,60)==0,"full inventory");
        check(tr::extract(oil,M::petroleum,80,inventory,100)==40&&oil.remaining==0&&inventory==100,
              "finite endowment exhausted");
        check(tr::extract(oil,M::petroleum,1,inventory,200)==0,"no stock after exhaustion");
        check(tr::extract(oil,M::petroleum,1,oil.remaining,200)==0,"reject aliased inventory");
        std::cout<<"PASS advanced geology: finite deposits and conserved extraction\n";
        return 0;
    }catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<'\n';return 1;}
}
