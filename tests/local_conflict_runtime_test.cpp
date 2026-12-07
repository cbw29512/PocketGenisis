#include "../tools/lab_full_profile.hpp"
#include "../core/integrated_world.hpp"
#include "../tools/lab_conflict_evidence.hpp"
#include <filesystem>
#include <fstream>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>

using namespace genesis;
namespace conflict=local_conflict;
namespace runtime=conflict::runtime;
static void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
struct Capture {
    lab::ConflictEvidence& writer;
    conflict::EncounterReceipt row{};
    bool refuse=true;
    unsigned calls{};
    static bool reserve(void* ctx,const conflict::EncounterReceipt* rows,std::size_t n) noexcept {
        auto& self=*static_cast<Capture*>(ctx);
        ++self.calls;
        if(self.refuse||n!=1)return false;
        self.row=rows[0];
        return self.writer.reserve(rows,n);
    }
};
int main(int argc,char** argv){
    try{
        if(argc!=2)throw std::runtime_error("fixture output prefix required");
        const std::string prefix=argv[1];
        auto w=std::make_unique<World>();
        initialize(*w,42);
        w->surface_rules=physical_surface_rules_id;
        for(auto& tile:w->tiles){
            tile.surface=Surface::land;tile.water_body_id=0;tile.water=0;
        }
        const auto& laws=runtime::rules;
        constexpr std::uint64_t pulse=20*ticks_per_year;
        static_assert(pulse%runtime::interval==0);
        w->tick=pulse;w->descendant_count=2;w->next_citizen_id=5;
        for(unsigned i=0;i<2;++i){
            auto& c=w->descendants[i];c.id=i+3;c.birth_tick=1;
            c.parent1=1;c.parent2=2;c.x=10;c.y=10;
            c.health=10;c.thirst=25;c.personality.fill(50);
        }
        const auto tile=10*width+10;
        w->tiles[tile].water=1;
        const founder_policy::Sanctuary eden{11,10,1,1};
        w->tiles[tile+1].water=100; // Eden is not accessible from outside.
        conflict::Pair pair{3,4,conflict::Resource::water,10,10,2};
        {
            const SanctuaryMovementScope boundary{*w,&eden};
            const auto only_local=runtime::available(*w,pair,3);
            check(only_local[conflict::retreat]&&only_local[conflict::negotiate]&&
                  only_local[conflict::confront],"Eden cannot be an alternate source");
            w->tiles[tile-1].water=1;
            check(!runtime::available(*w,pair,3)[conflict::confront],
                  "reachable alternate water excludes confrontation");
            w->tiles[tile-1].water=0;
        }
        // Obtain a real seeded lethal roll using the actual runtime eligibility,
        // not a forced outcome or a mask manufactured by the test.
        auto scratch=std::make_unique<conflict::PairScratch>();
        conflict::EncounterReceipt lethal{};
        bool found=false;
        for(unsigned seed=1;seed<10000&&!found;++seed){
            w->seed=seed;
            const SanctuaryMovementScope boundary{*w,&eden};
            check(conflict::discover_pairs(*w,*scratch,&eden,[&](auto p) noexcept{
                conflict::EncounterReceipt r{};
                if(!conflict::plan_encounter(*w,p,laws,runtime::available(*w,p,p.actor),
                        runtime::available(*w,p,p.other),&eden,r))return false;
                if(r.disposition==conflict::Disposition::fatal){lethal=r;found=true;}
                return true;
            }),"actual runtime proposal");
        }
        check(found&&lethal.damage==10,"nonzero physical outcome exists");
        bool fatalities=false;
        check(!runtime::finish(*w,&eden,fatalities)&&!w->archive_count,
              "due phase cannot run without evidence owner");
        lab::ConflictEvidence writer(prefix);
        Capture capture{writer};
        runtime::Binding binding(&capture,Capture::reserve);
        w->tick=pulse-1;
        check(runtime::finish(*w,&eden,fatalities)&&!capture.calls,
              "no exposure outside the scheduled pulse");
        // Compare early rejection against the original complete projection.
        for(unsigned stock=0;stock<=3;++stock){
            w->tiles[tile].water=static_cast<std::uint16_t>(stock);
            for(unsigned thirst: {0u,11u,12u,25u,100u}){
                for(unsigned hunger: {0u,25u,100u}){
                    auto candidate=w->descendants[0];
                    candidate.thirst=static_cast<std::uint8_t>(thirst);
                    candidate.hunger=static_cast<std::uint8_t>(hunger);
                    for(unsigned carried: {0u,1u}){
                        candidate.carried.water=static_cast<std::uint8_t>(carried);
                        auto projected=candidate;accrue_needs(*w,projected);
                        conflict::Resource resource{};
                        const bool reference=conflict::claim(*w,projected,resource,&eden)&&
                                             resource==conflict::Resource::water;
                        check(conflict::observation::projected_water_claim(*w,candidate,&eden)==reference,
                              "early rejection preserves exact projected claim");
                    }
                }
            }
        }
        w->tiles[tile].water=1;
        // Observe actual local stock before either claimant consumes it.
        CareRequests requests{};
        requests[3]=1; // a care-assigned adult is not a self-care claim
        check(conflict::observation::capture(*w,requests,&eden)&&
              binding.pulse().eligible==1&&!binding.pulse().contested_tiles,
              "assigned care excluded from projected self-care claims");
        binding.pulse()={};requests={};
        const auto before=w->descendants[0];
        check(conflict::observation::capture(*w,requests,&eden)&&
              binding.pulse().tick==pulse&&binding.pulse().eligible==2&&
              binding.pulse().contested_tiles==1&&binding.pulse().contested_claimants==2,
              "pre-consumption projected competing claims");
        check(w->descendants[0].thirst==before.thirst&&
              w->descendants[0].action==before.action&&w->tiles[tile].water==1,
              "projection changes neither need, action nor stock");
        check(!conflict::observation::capture(*w,requests,&eden),
              "pending pulse cannot be overwritten");
        w->tick=pulse;
        check(!runtime::finish(*w,&eden,fatalities)&&capture.calls==1&&
              !w->archive_count&&w->descendant_count==2,
              "reservation failure leaves participants alive");
        capture.refuse=false;
        check(runtime::finish(*w,&eden,fatalities)&&fatalities&&capture.calls==2,
              "actual runtime executes nonempty lethal receipt");
        check(w->archive_count==1&&w->archive[0].cause==DeathCause::violence&&
              w->archive[0].citizen.id==lethal.pair.other&&
              capture.row.event==lethal.event&&capture.row.damage==10,
              "runtime receipt and archived cause agree");
        check(w->movement_sanctuary==nullptr&&w->tiles[tile].water==1&&
              w->tiles[tile+1].water==100,"boundary restored; no invented water debit");
        check(binding.pulse().completed&&binding.pulse().late_pairs==1&&
              binding.pulse().late_claimants==2,"paired late observation");
        check(conflict::observation::valid_counts(binding.pulse()),"valid combined pulse");
        auto malformed=binding.pulse();
        malformed.contested_tiles=0;
        check(!conflict::observation::valid_counts(malformed),"orphan pre-claimants");
        malformed=binding.pulse();malformed.late_pairs=0;
        check(!conflict::observation::valid_counts(malformed),"orphan late claimants");
        malformed=binding.pulse();malformed.eligible=descendant_capacity+1;
        check(!conflict::observation::valid_counts(malformed),"capacity exceeded");
        writer.flush();
        check(!runtime::finish(*w,&eden,fatalities)&&capture.calls==2,
              "same pulse cannot run twice");
        std::ofstream meta(prefix+".fixture");
        meta.exceptions(std::ios::badbit|std::ios::failbit);
        meta<<w->seed<<' '<<w->tick<<' '<<w->archive[0].citizen.id<<'\n';
        std::cout<<"PASS nonempty actual conflict runtime and independent audit fixture\n";
        return 0;
    }catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}
}
