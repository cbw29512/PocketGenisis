#define PG_LAB_MVP_WIRING_EXPERIMENT
#define PG_CONFLICT_GATE_FACES 500
#define PG_CONFLICT_ESCALATION_FACES 500
#define PG_CONFLICT_MAX_DAMAGE 100
#include "../tools/lab_full_profile.hpp"
#include "../storage/lab_full_checkpoint.hpp"
#include "../tools/lab_pollution_evidence.hpp"
#include <filesystem>
#include <iostream>
#include <memory>
#include <stdexcept>
using namespace genesis;
namespace d=discovery;
static void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
struct Fixture {std::unique_ptr<integrated::State> state;unsigned source{},destination{};};
static Fixture fixture(unsigned level){
    auto sim=std::make_unique<integrated::Simulation>();check(sim->create(47)&&sim->configure_cadence(d::normal_cadence),"actual planet");
    auto s=std::make_unique<integrated::State>(sim->state());auto& w=s->world;auto& k=s->knowledge;
    w.tick=20*ticks_per_year;
    unsigned place=width*height;
    for(unsigned i=0;i+1<w.tiles.size();++i)
        if(i%width+1<unsigned(width)&&land_walkable(w,i%width,i/width)&&land_walkable(w,(i+1)%width,(i+1)/width)&&
           !founder_policy::contains(s->garden.sanctuary,i%width,i/width)&&
           !founder_policy::contains(s->garden.sanctuary,(i+1)%width,(i+1)/width)&&
           std::abs(int(i%width)-int(w.founders[0].x))+std::abs(int(i/width)-int(w.founders[0].y))>8){place=i;break;}
    check(place<w.tiles.size(),"actual accessible disposal pair");
    for(auto& t:w.tiles){t.wood=t.stone=t.food=0;t.water=1;}
    for(unsigned i=0;i<w.descendant_count;++i){
        auto& c=w.descendants[i];c.x=w.founders[0].x;c.y=w.founders[0].y;
        c.action=Action::idle;c.hunger=c.thirst=c.fatigue=0;c.health=100;c.personality.fill(50);c.birth_personality=c.personality;
    }
    auto& worker=w.descendants[0];worker.x=place%width;worker.y=place/width;
    w.tiles[place].water=20;w.tiles[place+1].water=0;
    auto* holder=d::insert_holder(k,worker.id);check(holder&&d::ensure_community(w,k,*holder,worker),"actual worker community");
    holder=&k.holders[d::holder_index(k,worker.id)];
    holder->known=d::tech_bit(d::water_sources);
    auto* a=d::reserve_annual(k,holder->community,d::water_sources);check(a!=nullptr,"water retained");
    a->level=a->historical_max=5;
    if(level){
        holder->known=holder->known|d::tech_bit(d::waste_separation);
        a=d::reserve_annual(k,holder->community,d::waste_separation);check(a!=nullptr,"waste retained");
        a->level=a->historical_max=level;
    }
    k.last_opportunity=k.last_teaching=w.tick;
    return {std::move(s),place,place+1};
}
int main(int argc,char** argv){
    try{
        {
            auto f=fixture(0);auto& s=*f.state;auto& w=s.world;auto& k=s.knowledge;auto& actor=w.descendants[0];
            w.tiles[f.source].food=1;k.last_opportunity=w.tick-d::normal_cadence+1;
            const auto options=d::research_options(w,k,actor,w.tick+1);
            check(options.topics[d::waste_separation].available,"actual waste research prerequisite present");
            auto* holder=&k.holders[d::holder_index(k,actor.id)];const auto known=holder->known;holder->known={};
            check(!d::research_options(w,k,actor,w.tick+1).topics[d::waste_separation].available,"no research before water recognition");
            holder->known=known;
            for(w.seed=1;d::select_topic(options,w,actor,w.tick+1)!=d::waste_separation;++w.seed){}
            std::uint64_t stream=0;std::uint32_t die=0;
            for(;;++stream){Rng r{stream};r.bounded(1000,die);if(die==0)break;}
            w.streams[research].state=stream;
            ++w.tick;{project_labor::Scope projects;check(d::advance(w,k).kind==d::EventKind::started&&w.tiles[f.source].food==0,"actual paid waste research");}
            for(unsigned i=0;i<d::work_required;++i){++w.tick;actor.action=Action::idle;project_labor::Scope projects;work_accident::Capture work;
                (void)d::advance(w,k);check(work.pending().work.size()==1&&work.pending().work[0].role==3,"actual paid research time");}
            check(k.first[d::waste_separation].founder==actor.id&&d::actor_knows(k,actor,d::waste_separation),"actual D1000 waste separation discovery");
        }
        for(unsigned level=1;level<=5;++level){
            auto f=fixture(level);auto& s=*f.state;auto& w=s.world;auto& k=s.knowledge;auto& worker=w.descendants[0];
            auto& organic=s.animals.organic;auto& waste=organic.pollution;
            check(manure::record_local_feed(organic,140,f.source)&&organic.lost==6&&manure::valid(organic),"real organic overflow");
            // Only the designated adjacent dry tile is safe. A live resident,
            // local water, full disposal capacity, or lost knowledge denies it.
            check(waste_handler::offer(w,k,s.sites,waste,worker,nullptr).destination_plus_one==f.destination+1,"actual disposal offer");
            auto& other=w.descendants[1];const auto x=other.x,y=other.y;
            other.x=f.destination%width;other.y=f.destination/width;
            check(!waste_handler::offer(w,k,s.sites,waste,worker,nullptr).destination_plus_one,"occupied land denied");
            other.x=x;other.y=y;
            w.tiles[f.destination].water=1;
            check(!waste_handler::offer(w,k,s.sites,waste,worker,nullptr).destination_plus_one,"water-bearing destination denied");
            w.tiles[f.destination].water=0;
            check(manure::record_local_feed(organic,62,f.destination)&&waste.burden[f.destination]==31,"real partial disposal stock");
            {
                work_accident::Capture work;
                livestock::Work policy{{k,s.sites,s.reserve,s.farms,s.home,d::normal_cadence},s.wild,s.animals};
                check(policy(w,worker)&&worker.action==Action::gather&&work.pending().work.size()==1&&work.pending().work[0].role==15,
                      "actual shared work selects paid waste handler");
                check(waste.burden[f.source]==5&&waste.burden[f.destination]==32&&
                      organic.lost==37&&!waste.recovered&&manure::valid(organic)&&
                      worker.career_time.ticks[career::work_time::index(15)]==1&&worker.career_time.occupation==15&&
                      !waste_handler::work(w,k,s.sites,waste,worker,nullptr),
                      "one real relocation conserves all organic stock and pays once");
            }
            ++w.tick;worker.action=Action::idle;
            check(!waste_handler::offer(w,k,s.sites,waste,worker,nullptr).destination_plus_one,"disposal full suppresses more work");
            const auto bytes=storage::lab_biology::encode(w);
            auto restored=storage::lab_biology::decode(bytes,w.seed,w.tick);
            check(restored->descendants[0].career_time.occupation==15,"paid occupation persists");
            // Controlled feed ledger for this component fixture: the real
            // producer above consumed its supplied feed inputs, not a claim
            // of a naturally grown herd or historical feed run.
            s.animals.resources.food=s.animals.resources.water=organic.feed;
            const auto economy=storage::lab_economy::encode(s);
            auto restored_economy=storage::lab_economy::decode(economy,*restored);
            check(restored_economy->animals.organic.pollution.burden[f.source]==5&&
                  restored_economy->animals.organic.pollution.burden[f.destination]==32&&
                  manure::valid(restored_economy->animals.organic),"actual conserved spatial stock survives economy codec");
            check(technology_effects::local_work_factor(100,level)==100+level,"shared retained level benefit");
            // A once-usable dry site can later be contaminated at a
            // replenished water source. Nothing grants immunity or erases it.
            w.tiles[f.destination].water=20;
            check(waste.burden[f.destination]==32,"stock remains when water refills");
            d::reserve_annual(k,0,d::waste_separation)->level=0;
            check(!waste_handler::offer(w,k,s.sites,waste,worker,nullptr).destination_plus_one,"knowledge loss blocks paid cleanup");
        }
        if(argc==2){
            auto f=fixture(5);auto& s=*f.state;auto& w=s.world;auto& k=s.knowledge;auto& worker=w.descendants[0];
            auto& organic=s.animals.organic;
            lab::PollutionEvidence writer((std::filesystem::path(argv[1])/"seed-47").string(),organic.pollution);
            check(manure::record_local_feed(organic,140,f.source),"actual polluted source");
            {work_accident::Capture work;check(waste_handler::work(w,k,s.sites,organic.pollution,worker,nullptr),"actual paid writer");}
            writer.drain(++w.tick);writer.flush();
            check(manure::valid(organic),"actual final ledger");
        }
        std::cout<<"PASS actual waste research, all5 levels, paid relocation, finite disposal, conserved burden and loss\n";
    }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
}
