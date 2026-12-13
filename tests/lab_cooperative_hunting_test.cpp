#define PG_LAB_MVP_WIRING_EXPERIMENT
#define PG_CONFLICT_GATE_FACES 500
#define PG_CONFLICT_ESCALATION_FACES 500
#define PG_CONFLICT_MAX_DAMAGE 100
#include "../tools/lab_full_profile.hpp"
#include "../storage/lab_full_checkpoint.hpp"
#include "../tools/lab_full_runner.hpp"
#include "../tools/lab_full_archive_retirement.hpp"
#include <filesystem>
#include <iostream>
#include <memory>
#include <stdexcept>
using namespace genesis;
namespace d=discovery;
static void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
struct Fixture {std::unique_ptr<integrated::State> state;unsigned tile{};};
static Fixture fixture(unsigned level,bool mature=true){
    auto sim=std::make_unique<integrated::Simulation>();
    check(sim->create(47)&&sim->configure_cadence(d::normal_cadence),"actual planet");
    auto s=std::make_unique<integrated::State>(sim->state());auto& w=s->world;auto& k=s->knowledge;
    if(mature)w.tick=20*ticks_per_year;
    unsigned tile=width*height;
    for(unsigned i=0;i<w.tiles.size();++i)
        if(land_walkable(w,i%width,i/width)&&!s->wild.developed[i]&&wildlife::prey_available(s->wild.tiles[i])&&
            !founder_policy::contains(s->garden.sanctuary,i%width,i/width)&&
            std::abs(int(i%width)-int(w.founders[0].x))+std::abs(int(i/width)-int(w.founders[0].y))>8){
            tile=i;break;
        }
    check(tile<w.tiles.size(),"actual land with prey");
    for(auto& t:w.tiles)t.food=t.wood=t.stone=0;
    if(mature)for(auto& t:w.tiles)t.water=0;
    for(unsigned i=0;i<w.descendant_count;++i){
        auto& c=w.descendants[i];
        if(mature){c.x=w.founders[0].x;c.y=w.founders[0].y;c.personality.fill(50);c.birth_personality=c.personality;}
        c.hunger=c.thirst=c.fatigue=0;c.action=Action::idle;
    }
    for(unsigned i=0;i<3;++i){auto& c=w.descendants[i];c.x=tile%width;c.y=tile/width;}
    auto& recipient=w.descendants[2];recipient.hunger=60;recipient.thirst=95;
    w.tiles[tile].stone=1;w.tiles[tile].water=20;
    for(unsigned i=0;i<2;++i){
        auto& c=w.descendants[i];auto* h=d::insert_holder(k,c.id);
        check(h&&d::ensure_community(w,k,*h,c),"actual worker community");
        h=&k.holders[d::holder_index(k,c.id)];
        h->known=level?d::tech_bit(d::cooperative_hunting):d::tech_bit(d::animal_tracking)|d::tech_bit(d::oral_teaching);
        for(auto tech:{d::animal_tracking,d::oral_teaching}){
            auto* a=d::reserve_annual(k,h->community,tech);check(a!=nullptr,"prerequisite retained level");
            a->level=a->historical_max=1;
        }
        if(level){auto* a=d::reserve_annual(k,h->community,d::cooperative_hunting);check(a!=nullptr,"retained hunt level");a->level=a->historical_max=level;}
    }
    k.last_opportunity=k.last_teaching=w.tick;
    return {std::move(s),tile};
}
static void test_owners(){
    {
        auto f=fixture(0);auto& s=*f.state;auto& w=s.world;auto& k=s.knowledge;auto& actor=w.descendants[0];
        w.descendants[1].health=0;w.descendants[2].health=0;
        w.tiles[f.tile].food=1;k.last_opportunity=w.tick-d::normal_cadence+1;
        const auto options=d::research_options(w,k,actor,w.tick+1);
        check(options.topics[d::cooperative_hunting].available,"actual qualified cooperative research");
        auto* holder=&k.holders[d::holder_index(k,actor.id)];const auto old=holder->known;
        holder->known=d::tech_bit(d::animal_tracking);
        check(!d::research_options(w,k,actor,w.tick+1).topics[d::cooperative_hunting].available,"both actual prerequisites required");
        holder->known=old;
        for(w.seed=1;d::select_topic(options,w,actor,w.tick+1)!=d::cooperative_hunting;++w.seed){}
        std::uint64_t stream=0;std::uint32_t die=0;
        for(;;++stream){Rng r{stream};r.bounded(1000,die);if(die==0)break;}
        w.streams[research].state=stream;
        ++w.tick;{project_labor::Scope projects;check(d::advance(w,k).kind==d::EventKind::started&&w.tiles[f.tile].food==0,"actual paid research admission");}
        for(unsigned i=0;i<d::work_required;++i){++w.tick;actor.action=Action::idle;project_labor::Scope projects;work_accident::Capture work;
            (void)d::advance(w,k);check(work.pending().work.size()==1&&work.pending().work[0].role==3,"actual paid research time");}
        check(k.first[d::cooperative_hunting].founder==actor.id&&d::actor_knows(k,actor,d::cooperative_hunting),"actual D1000 discovery");
    }
    for(unsigned level=1;level<=5;++level){
        auto f=fixture(level);auto& s=*f.state;auto& w=s.world;auto& k=s.knowledge;
        auto& a=w.descendants[0];auto& b=w.descendants[1];auto& recipient=w.descendants[2];
        const auto tile=f.tile;auto& stock=s.wild.raw_hides;auto& prey=s.wild.tiles[tile];
        const auto before_count=prey.count;const auto before_meat=s.ecology.meat_created,before_meals=s.ecology.meals;
        const auto offer=[&](const Citizen& c){return cooperative_hunting::offer(w,k,s.sites,s.reserve,s.farms,s.wild,c,nullptr);};
        check(offer(a).pressure&&offer(b).pressure&&technology_effects::local_work_factor(100,level)==100+level,"real paired vacancy and retained level");
        b.action=Action::rest;check(!offer(a).pressure,"busy helper cannot be volunteered");b.action=Action::idle;
        const auto commit=[&](bool both){
            livestock::Work policy{{k,s.sites,s.reserve,s.farms,s.home,d::normal_cadence},s.wild,s.animals};
            check(policy(w,a)&&policy.hunting_workers.count==1,"first actual D100 selection");
            if(both)check(policy(w,b)&&policy.hunting_workers.count==2,"second independently selected");
            ++w.tick;work_accident::Capture work;project_labor::Scope projects;
            for(unsigned i=0;i<policy.hunting_workers.count;++i)projects.reserve(w,policy.hunting_workers.ids[i]);
            cooperative_hunting::commit(w,k,s.sites,s.reserve,s.farms,s.wild,s.ecology,policy.hunting_workers,nullptr);
            return work.pending().work.size();
        };
        check(commit(true)==1,"single actual paid preparation, not fake helper credit");
        check(!w.tiles[tile].stone&&stock.tools.remaining[tile]==construction::tools::durability&&stock.tools.crafted==1&&
              prey.count==before_count&&!prey.meat&&a.career_time.ticks[career::work_time::index(18)]==1&&
              !b.career_time.last_tick,"finite material, independent prep role");
        a.action=b.action=Action::idle;
        check(commit(false)==0&&prey.count==before_count&&stock.tools.remaining[tile]==construction::tools::durability,
              "one selected worker cannot claim unselected helper");
        a.action=b.action=Action::idle;
        check(commit(true)==2,"two actual selected paid workers");
        check(stock.cooperative_hunt_uses==1&&stock.tools.used==1&&stock.tools.remaining[tile]==construction::tools::durability-1&&
              prey.meat>0&&s.ecology.meat_created==before_meat+prey.meat&&s.ecology.meals==before_meals&&
              a.career_time.ticks[career::work_time::index(18)]==2&&b.career_time.ticks[career::work_time::index(18)]==1&&
              hides::valid(stock,w.tick),"real animal output conserved, no invented meal or helper");
        const auto total_before=std::uint64_t(prey.meat);recipient.action=Action::idle;
        check(wildlife::take_meat(prey,s.ecology,false),"ordinary survival consumes actual output");
        satisfy_need(recipient,false);
        check(prey.meat==total_before-1&&s.ecology.meals==before_meals+1,"one actual consumed portion only");
        a.action=b.action=Action::idle;
        check(!offer(a).pressure,"existing meat removes recruitment pressure");
        const auto bytes=storage::lab_biology::encode(w);
        auto restored=storage::lab_biology::decode(bytes,w.seed,w.tick);
        check(restored->descendants[0].career_time.occupation==18&&restored->descendants[1].career_time.occupation==18,
              "paired actual occupation survives checkpoint");
        const auto ctx=storage::lab_ecology::Context{w.seed,w.tick,0,0};
        const auto ecology=storage::lab_ecology::encode(s,ctx);
        auto decoded=storage::lab_ecology::decode(ecology,ctx);
        check(decoded->wild.raw_hides.cooperative_hunt_uses==1&&decoded->wild.tiles[tile].meat==prey.meat,
              "actual prey, meat, hides and tool wear survive ecology checkpoint");
        auto* h=d::holder_at(k,a.id);check(h!=nullptr,"actual holder");
        d::reserve_annual(k,h->community,d::cooperative_hunting)->level=0;
        check(!offer(a).level,"loss of retained knowledge blocks further paid work");
    }
}
int main(int argc,char** argv){
    try{
        test_owners();
        if(argc==2){
            namespace fs=std::filesystem;
            namespace full=genesis::lab::full_engine;
            namespace archive=storage::lab_full_archive_checkpoint;
            namespace run=full::run_storage;
            const auto root=fs::path(argv[1]);check(fs::is_directory(root)&&fs::is_empty(root),"empty evidence root");
            fs::create_directory(root/"checkpoint");fs::create_directory(root/"segments");
            auto f=fixture(5,false);const auto accepted=f.state->world.seed;const auto tile=f.tile;
            auto sim=std::make_unique<integrated::Simulation>();check(sim->restore(*f.state,{}),"actual controlled engine state");f.state.reset();
            archive::HostArchiveCheckpoint disk((root/"checkpoint").string());
            auto history=storage::lab_full_history::DiskIndex::load((root/"checkpoint").string(),accepted,0,
                    sim->state().world.next_citizen_id,archive::profile_identity());
            disk.save(sim->state(),history,true);
            run::immutable_text(root/"run.meta",run::run_meta(47,accepted,d::normal_cadence));
            for(std::uint64_t end:{1,2}){
                auto loaded=disk.load(47,d::normal_cadence);
                sim=std::make_unique<integrated::Simulation>();check(archive::install(*sim,*loaded.snapshot,loaded.history),"actual hunting checkpoint install");
                auto lineage=storage::ReplayLineage::build_verified(sim->state().world,loaded.history);
                const auto start=sim->state().world.tick;loaded.snapshot.reset();
                const auto folder=root/"segments"/(std::to_string(start)+"-"+std::to_string(end)+".segment");
                fs::create_directory(folder);
                full::LifetimeEvidence lifetime(sim->state().world,loaded.history,root.string());
                auto result=full::run_segment(*sim,loaded.history,lineage,47,d::normal_cadence,end,end,22,folder,lifetime);
                check(result.end_tick==end,"actual hunt engine progress");
                run::immutable_text(folder/"segment.meta",run::segment_meta(47,accepted,d::normal_cadence,start,end,result.peak,result.status,folder));
                disk.save(sim->state(),loaded.history);
                const auto& s=sim->state();
                check(s.wild.raw_hides.tools.crafted==1,"actual first paid preparation");
                if(end==1)check(!s.wild.tiles[tile].meat&&!s.wild.raw_hides.cooperative_hunt_uses,"no harvest during preparation");
                if(end==2)check(s.wild.tiles[tile].meat&&s.wild.raw_hides.cooperative_hunt_uses==1,"actual second paired production");
            }
        }
        std::cout<<"PASS actual cooperative research, paired admission, finite prey/material, distinct meals and restart\n";
    }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
}
