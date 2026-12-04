#include "../tools/lab_full_statistics.hpp"
#include "lab_ecology_component_checks.hpp"
#include <iostream>
#include <memory>
#include <stdexcept>
using namespace genesis;
static void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
int main(){
    try{
        auto sim=std::make_unique<integrated::Simulation>();
        check(sim->create(1),"admitted world");
        // Use the actual full profile, real survival and conception, not a
        // manufactured adult fixture. Stop after the first recorded birth.
        constexpr auto limit=2*ticks_per_year;
        while(sim->state().world.next_citizen_id==3&&sim->state().world.tick<limit)
            check(world_step::step(*sim,lab::full_engine::default_cadence),"integrated founding tick");
        const auto& w=sim->state().world;
        check(w.next_citizen_id>3,"founder-only world must reach first delivery");
        check(w.descendant_count+w.archive_count==w.next_citizen_id-3,
              "birth and archive identities reconcile");
        check(integrated::valid(sim->state()),"integrated state after delivery");
        std::cout<<"PASS full-lab founding delivery tick="<<w.tick<<'\n';

        // Garden-born children are protected until adulthood. Advance the
        // controlled fixture to the recorded adulthood tick and let the
        // authoritative Garden transaction perform the legal land departure.
        auto damaged=std::make_unique<integrated::State>(sim->state());
        auto& controlled=damaged->world;
        auto& sanctuary=damaged->garden;
        check(controlled.descendant_count==1&&sanctuary.pending_count==1,
              "first Founder child was not registered for protected childhood");
        const auto first_id=controlled.descendants[0].id;
        controlled.tick=sanctuary.pending[0].adulthood_tick;
        check(garden::complete_integrated_tick(controlled,sanctuary),
              "adult Founder child could not leave the sanctuary");
        check(sanctuary.pending_count==0&&
              !founder_policy::contains(sanctuary.sanctuary,
                  controlled.descendants[0].x,controlled.descendants[0].y),
              "adult Founder child did not make a legal land departure");

        // Add a second adult Founder descendant to establish the observing
        // phase. This is a controlled population fixture, not a frequency claim.
        Citizen second{};
        second.id=controlled.next_citizen_id;
        second.parent1=1;second.parent2=2;second.birth_tick=1;
        second.health=100;second.lifespan_years=70;second.action=Action::idle;
        bool placed=false;
        const auto& first=controlled.descendants[0];
        for(std::size_t tile=0;tile<controlled.tiles.size()&&!placed;++tile) {
            const int x=static_cast<int>(tile%width),y=static_cast<int>(tile/width);
            if(!land_walkable(controlled,x,y)||
               founder_policy::contains(sanctuary.sanctuary,
                   static_cast<std::uint16_t>(x),static_cast<std::uint16_t>(y)))continue;
            const int dx=x-int(first.x),dy=y-int(first.y);
            const int distance=(dx<0?-dx:dx)+(dy<0?-dy:dy);
            if(distance<=2)continue;
            second.x=static_cast<std::uint16_t>(x);
            second.y=static_cast<std::uint16_t>(y);
            placed=true;
        }
        check(placed,"could not place the second adult descendant on legal land");
        controlled.descendants[1]=second;
        ++controlled.descendant_count;++controlled.next_citizen_id;
        check(garden::complete_integrated_tick(controlled,sanctuary),
              "second adult Founder descendant could not be reconciled");
        check(sanctuary.sanctuary.phase==founder_policy::Phase::observing&&
              garden::valid_for_world(controlled,sanctuary),
              "two living adult descendants did not establish observing phase");
        check(integrated::valid(*damaged),"controlled adult-descendant fixture invalid");

        // Kill an adult, non-protected descendant. The first child remains
        // alive, and the Garden must enter repopulating rather than erase history.
        auto& victim=controlled.descendants[1];
        const auto lost_id=victim.id;
        const auto birth=victim.birth_tick;
        const auto accepted=controlled.seed;
        victim.health=1;victim.diseases[0].illness=6;victim.diseases[0].immunity=0;
        auto recovered=std::make_unique<integrated::Simulation>();
        check(recovered->restore(*damaged,sim->observation()),
              "valid controlled adult-collapse state admitted");
        damaged.reset();
        const auto collapse_deadline=controlled.tick+120;
        while(recovered->state().world.descendant_count==2&&
              recovered->state().world.tick<collapse_deadline)
            check(world_step::step(*recovered,lab::full_engine::default_cadence),"collapse tick");
        const auto& collapsed=recovered->state().world;
        check(collapsed.descendant_count==1&&collapsed.archive_count==1&&
              collapsed.archive[0].citizen.id==lost_id&&
              collapsed.archive[0].cause==DeathCause::disease,
              "adult disease death was not archived without deleting the survivor");
        check(collapsed.descendants[0].id==first_id&&
              recovered->state().garden.sanctuary.phase==founder_policy::Phase::repopulating,
              "survivor or Garden repopulation phase was lost");
        const auto death_tick=collapsed.archive[0].death_tick;
        const auto next_id=collapsed.next_citizen_id;
        check(collapsed.seed==accepted&&next_id==lost_id+1,
              "original world identity retained");

        // No injected successor and no RNG manipulation. Use the same
        // engine, resources and Founder-bridge policy for recovery.
        const auto recovery_deadline=collapsed.tick+3*ticks_per_year;
        while(recovered->state().world.next_citizen_id==next_id&&
              recovered->state().world.tick<recovery_deadline)
            check(world_step::step(*recovered,lab::full_engine::default_cadence),"recovery tick");
        const auto& after=recovered->state().world;
        check(after.seed==accepted&&after.tick>death_tick&&after.next_citizen_id==next_id+1,
              "new identity issued after collapse");
        const Citizen* successor=nullptr;
        bool survivor=false;
        for(std::size_t i=0;i<after.descendant_count;++i) {
            if(after.descendants[i].id==next_id)successor=&after.descendants[i];
            if(after.descendants[i].id==first_id)survivor=true;
        }
        check(after.descendant_count==2&&successor&&successor->parent1==1&&
              successor->parent2==2&&survivor,
              "actual living Founder successor and surviving Pixel");
        check(after.archive_count==1&&after.archive[0].citizen.id==lost_id&&
              after.archive[0].citizen.birth_tick==birth&&after.archive[0].death_tick==death_tick,
              "previous Pixel history preserved");
        check(integrated::valid(recovered->state()),"recovered full-lab state valid");
        std::cout<<"PASS full-lab controlled adult collapse and Garden recovery tick="<<after.tick<<'\n';
        lab::ecology_checks::qualify(*recovered);
        return 0;
    }catch(const std::exception& ex){std::cerr<<"FAIL "<<ex.what()<<'\n';return 1;}
}
