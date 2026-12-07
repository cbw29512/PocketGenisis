#include "../tools/lab_full_profile.hpp"
#include "../storage/lab_research_state_component.hpp"
#include <iostream>
#include <memory>
#include <stdexcept>
using namespace genesis;
namespace d=genesis::discovery;
namespace c=genesis::storage::lab_research_state;
static void check(bool ok,const char* why){
    if(!ok)throw std::runtime_error(why);
}
template<class F> static void rejects(F f,const char* why){
    try{f();}catch(const std::exception&){return;}
    throw std::runtime_error(why);
}
static Citizen adult(std::uint64_t id,std::uint16_t x,std::uint16_t y){
    Citizen citizen{};
    citizen.id=id;citizen.x=x;citizen.y=y;citizen.health=100;
    citizen.birth_tick=1;citizen.parent1=1;citizen.parent2=2;
    citizen.action=Action::idle;citizen.personality[0]=citizen.personality[3]=50;
    citizen.lifespan_years=70;
    return citizen;
}
static void stock(World& w,std::uint16_t x,std::uint16_t y){
    auto& tile=w.tiles[std::size_t(y)*width+x];
    tile.wood=100;tile.stone=100;tile.food=100;
}
static bool same_event(const d::Event& a,const d::Event& b){
    return a.kind==b.kind&&a.tech==b.tech&&a.founder==b.founder;
}
static void refresh_crc(storage::Bytes& bytes){
    const auto checksum=storage::crc32(bytes,bytes.size()-4);
    for(unsigned i=0;i<4;++i)
        bytes[bytes.size()-4+i]=static_cast<std::uint8_t>(checksum>>(i*8));
}
int main(){
    try{
        auto world=std::make_unique<World>();
        initialize(*world,42);
        world->tick=20*ticks_per_year;
        world->descendants[0]=adult(3,0,0);
        world->descendants[1]=adult(4,10,0);
        world->descendant_count=2;
        world->next_citizen_id=5;
        stock(*world,0,0);stock(*world,10,0);
        auto state=std::make_unique<d::State>();
        const auto started=d::advance(*world,*state,d::probe_cadence);
        check(started.kind==d::EventKind::started,"two-community research did not start");
        check(state->experiment_count==2&&state->community_count==2&&state->holder_count==2,
              "concurrent research state was not populated");
        for(unsigned i=0;i<5;++i){
            ++world->tick;
            d::advance(*world,*state,d::probe_cadence);
        }
        // Persist one distinct contributor in each cooperating community.
        const auto contributor_year=world->tick/d::normal_cadence+1;
        for(std::uint32_t i=0;i<state->holder_count;++i) {
            auto& holder=state->holders[i];
            holder.contributed_year=contributor_year;
            auto& community=state->communities[holder.community];
            community.contributors_year=contributor_year;
            community.contributors=1;
        }
        // Add one completed annual result alongside the two active experiments.
        const auto first=state->experiments[0];
        const auto other=first.tech==d::fire?d::stone_tools:d::fire;
        auto* reserved=d::reserve_annual(*state,first.community,other);
        check(reserved!=nullptr,"reserve real research record");
        auto& annual=*reserved;
        const auto result=annual_research::resolve(
            annual,world->tick/d::normal_cadence,5,{5000,0,1,true,true},0);
        check(result.outcome==annual_research::Outcome::advanced,"annual research fixture failed");
        const auto holder_slot=d::holder_index(*state,first.researcher);
        const auto* researcher=d::find_mortal(*world,first.researcher);
        check(holder_slot<state->holder_count&&
              state->holders[holder_slot].id==first.researcher&&researcher,
              "research holder fixture missing");
        auto& holder=state->holders[holder_slot];
        holder.known=static_cast<d::Mask>(holder.known|d::tech_bit(static_cast<d::Tech>(other)));
        state->first[other]={world->tick,first.researcher};
        state->founder_archive=static_cast<d::Mask>(state->founder_archive|d::tech_bit(static_cast<d::Tech>(other)));
        const auto& cost=d::rules[other];
        auto& tile=world->tiles[std::size_t(researcher->y)*width+researcher->x];
        tile.wood=static_cast<std::uint16_t>(tile.wood-cost.wood);
        tile.stone=static_cast<std::uint16_t>(tile.stone-cost.stone);
        tile.food=static_cast<std::uint16_t>(tile.food-cost.food);
        state->material_wood+=cost.wood;state->material_stone+=cost.stone;
        state->material_food+=cost.food;
        ++state->attempts;++state->successes;
        check(c::valid(*world,*state,d::probe_cadence),"source research state failed semantic validation");
        check(!d::actor_knows(*state,world->descendants[0],static_cast<d::Tech>(255))&&
              !d::eligible(d::Mask{},static_cast<d::Tech>(255))&&
              !d::mortal_eligible(*state,&holder,static_cast<d::Tech>(255),world->tick),
              "out-of-range technology ID admitted");
        const auto bytes=c::encode(*world,*state,d::probe_cadence);
#ifdef PG_LAB_WORD_KNOWLEDGE_EXPERIMENT
#ifdef PG_LAB_SPARSE_RESEARCH_EXPERIMENT
        static_assert(c::version==6&&d::mask_wire_bytes==8&&sizeof(d::TechId)==2);
        check(state->communities[first.community].annual.size()==2,"only admitted records allocated");
        check(state->communities[first.community].annual[d::heat_drying].level==0&&
              state->communities[first.community].annual.size()==2,"absent read cannot allocate");
#else
        static_assert(c::version==5&&d::mask_wire_bytes==8&&sizeof(d::TechId)==2);
#endif
        static_assert(sizeof(d::Event{}.tech)==2&&sizeof(d::Experiment{}.tech)==2);
        check(!d::valid_technology(static_cast<d::Tech>(1500)),"unregistered high technology ID accepted");
        check(bytes.size()==c::encoded_size(*state),"word-sized research payload");
        auto high=std::make_unique<d::State>(*state);
        high->experiments[0].tech=1500;high->job.tech=1500;
        rejects([&]{(void)c::encode(*world,*high,d::probe_cadence);},"unregistered high experiment ID accepted");
        auto wrong_schema=bytes;wrong_schema[4]=c::version-1;refresh_crc(wrong_schema);
#ifdef PG_LAB_SPARSE_RESEARCH_EXPERIMENT
        // Independently exercise the actual sparse wire decoder with a
        // duplicate ID. No enclosing checksum can excuse malformed state.
        storage::Writer malformed_book;
        malformed_book.field(d::TechId{2});
        for(unsigned i=0;i<2;++i){
            malformed_book.field(d::TechId{0});
            c::annual_fields(malformed_book,annual_research::AnnualState{});
        }
        rejects([&]{
            storage::Reader in{malformed_book.bytes,0,malformed_book.bytes.size()};
            d::SparseAnnualBook<d::tech_count> decoded;
            c::community_annual_fields(in,decoded);
        },"duplicate sparse technology accepted");
#endif
        rejects([&]{(void)c::decode(wrong_schema,*world,d::probe_cadence);},"prior word schema accepted");
        auto bad=std::make_unique<d::State>(*state);
        bad->holders[0].known.data[0]|=UINT64_C(1)<<63;
        rejects([&]{(void)c::encode(*world,*bad,d::probe_cadence);},"padding knowledge accepted");
#endif
        auto restored=c::decode(bytes,*world,d::probe_cadence);
        check(c::encode(*world,restored->knowledge,d::probe_cadence)==bytes,"research state did not round-trip exactly");
        check(restored->knowledge.experiment_count==2&&restored->knowledge.community_count==2,
              "active experiments or communities were omitted");
        for(std::uint32_t i=0;i<restored->knowledge.holder_count;++i) {
            const auto& holder=restored->knowledge.holders[i];
            check(holder.contributed_year==contributor_year&&
                  restored->knowledge.communities[holder.community].contributors==1,
                  "annual contributor identity or total was omitted");
        }
        check(restored->knowledge.communities[first.community].annual[other].advances==1,
              "annual research counters were omitted");
        check(restored->knowledge.first[other].founder==first.researcher,
              "first-discovery attribution was omitted");
        check(restored->knowledge.founder_archive==d::tech_bit(static_cast<d::Tech>(other)),
              "Founder archive was omitted from the research checkpoint");
        check(restored->knowledge.job.active&&
              restored->knowledge.job.researcher==first.researcher&&
              restored->knowledge.excluded_worker==0,
              "compatibility mirror or transient lease restoration is incorrect");
        auto installed=std::make_unique<integrated::State>();
        installed->world=*world;installed->cadence=d::probe_cadence;
        c::install(*installed,*restored);
        check(c::encode(*installed)==bytes,"integrated research install changed state");
        auto installed_snapshot=c::decode(bytes,*installed);
        check(c::encode(installed->world,installed_snapshot->knowledge,installed->cadence)==bytes,
              "integrated research decode changed state");
        auto foreign_install=std::make_unique<integrated::State>();
        foreign_install->world=*world;foreign_install->cadence=d::probe_cadence+1;
        rejects([&]{c::install(*foreign_install,*restored);},
                "research snapshot installed into a foreign cadence");
        auto damaged=bytes;damaged.back()^=1;
        rejects([&]{(void)c::decode(damaged,*world,d::probe_cadence);},"research CRC corruption accepted");
        damaged=bytes;damaged.pop_back();
        rejects([&]{(void)c::decode(damaged,*world,d::probe_cadence);},"truncated research state accepted");
        auto wrong_rules=bytes;wrong_rules[26]^=1;refresh_crc(wrong_rules);
        rejects([&]{(void)c::decode(wrong_rules,*world,d::probe_cadence);},"foreign research rule identity accepted");
        auto wrong_world=std::make_unique<World>(*world);
        ++wrong_world->tick;
        rejects([&]{(void)c::decode(bytes,*wrong_world,d::probe_cadence);},"foreign world tick accepted");
        rejects([&]{(void)c::decode(bytes,*world,d::probe_cadence+1);},"foreign simulation cadence accepted");
        auto malformed=std::make_unique<d::State>(*state);
        malformed->experiments[0].researcher=1;
        malformed->job.researcher=1;
        rejects([&]{(void)c::encode(*world,*malformed,d::probe_cadence);},"founder accepted as a mortal researcher");
        malformed=std::make_unique<d::State>(*state);
        malformed->excluded_worker=3;
        rejects([&]{(void)c::encode(*world,*malformed,d::probe_cadence);},"transient worker lease crossed checkpoint boundary");
        malformed=std::make_unique<d::State>(*state);
        malformed->known[0]=d::tech_bit(d::fire);
        rejects([&]{(void)c::encode(*world,*malformed,d::probe_cadence);},
                "watcher founder retained mortal research knowledge");
        malformed=std::make_unique<d::State>(*state);
        malformed->founder_archive=0;
        rejects([&]{(void)c::encode(*world,*malformed,d::probe_cadence);},
                "Founder archive lost a first-discovered technology");
        malformed=std::make_unique<d::State>(*state);
        malformed->founder_archive=static_cast<d::Mask>(1u<<15);
        rejects([&]{(void)c::encode(*world,*malformed,d::probe_cadence);},
                "Founder archive accepted an unknown technology bit");
        malformed=std::make_unique<d::State>(*state);
        malformed->communities[0].contributors_year=contributor_year+1;
        rejects([&]{(void)c::encode(*world,*malformed,d::probe_cadence);},
                "future contributor-year state was accepted");
        malformed=std::make_unique<d::State>(*state);
        malformed->communities[0].contributors=
            genesis::descendant_capacity+genesis::history_capacity+1;
        rejects([&]{(void)c::encode(*world,*malformed,d::probe_cadence);},
                "contributor count exceeded world identity capacity");
        // Resume from the decoded component and compare every research decision.
        auto left_world=std::make_unique<World>(*world);
        auto right_world=std::make_unique<World>(*world);
        auto left_state=std::make_unique<d::State>(*state);
        auto right_state=c::decode(bytes,*right_world,d::probe_cadence);
        for(unsigned i=0;i<80;++i){
            ++left_world->tick;++right_world->tick;
            const auto a=d::advance(*left_world,*left_state,d::probe_cadence);
            const auto b=d::advance(*right_world,right_state->knowledge,d::probe_cadence);
            check(same_event(a,b),"restored research event diverged");
            check(left_world->streams[research].state==right_world->streams[research].state,
                  "restored research RNG diverged");
            for(std::size_t tile_index=0;tile_index<left_world->tiles.size();++tile_index){
                const auto& l=left_world->tiles[tile_index];
                const auto& r=right_world->tiles[tile_index];
                check(l.wood==r.wood&&l.stone==r.stone&&l.food==r.food&&l.water==r.water,
                      "restored research material state diverged");
            }
            check(c::encode(*left_world,*left_state,d::probe_cadence)==
                  c::encode(*right_world,right_state->knowledge,d::probe_cadence),
                  "restored research state diverged");
        }
        std::cout<<"PASS full mortal research-state persistence and deterministic resume\n";
        return 0;
    }catch(const std::exception& e){
        std::cerr<<"FAIL research-state persistence: "<<e.what()<<'\n';
        return 1;
    }
}
