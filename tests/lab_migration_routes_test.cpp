#define PG_LAB_MVP_WIRING_EXPERIMENT
#define PG_CONFLICT_GATE_FACES 500
#define PG_CONFLICT_ESCALATION_FACES 500
#define PG_CONFLICT_MAX_DAMAGE 100
#include "../tools/lab_full_profile.hpp"
#include "../storage/lab_full_checkpoint.hpp"
#include "../tools/lab_food_work_evidence.hpp"
#include "../tools/lab_full_runner.hpp"
#include "../tools/lab_full_archive_retirement.hpp"
#include <filesystem>
#include <iostream>
#include <memory>
#include <stdexcept>
using namespace genesis;
namespace d=discovery;
static void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
static std::unique_ptr<integrated::State> fixture(unsigned level){
    auto sim=std::make_unique<integrated::Simulation>();check(sim->create(47),"actual planet");
    auto s=std::make_unique<integrated::State>(sim->state());auto& w=s->world;auto& k=s->knowledge;
    w.tick=20*ticks_per_year;
    unsigned source=width*height;
    for(unsigned i=0;i<w.tiles.size();++i){
        if(i%width+12>=unsigned(width))continue;
        bool good=true;
        for(unsigned j=i;j<=i+12;++j)
            good=good&&land_walkable(w,j%width,j/width)&&!founder_policy::contains(s->garden.sanctuary,j%width,j/width);
        if(good){source=i;break;}
    }
    check(source<w.tiles.size(),"actual contiguous land route");
    for(auto& t:w.tiles)t.food=t.wood=t.stone=t.water=0;
    for(unsigned i=0;i<w.descendant_count;++i){
        auto& c=w.descendants[i];c.x=w.founders[0].x;c.y=w.founders[0].y;
        c.action=Action::idle;c.hunger=c.thirst=c.fatigue=0;c.health=100;c.personality.fill(50);c.birth_personality=c.personality;
    }
    auto& guide=w.descendants[0];auto& recipient=w.descendants[1];
    guide.x=source%width;guide.y=source/width;
    recipient.x=(source+1)%width;recipient.y=(source+1)/width;recipient.thirst=60;
    w.tiles[source].water=40;w.tiles[source].food=30;
    resource_memory::observe(w,guide);
    check(guide.remembered.water==source+1,"observed water in person");
    for(unsigned j=0;j<12;++j){
        guide.action=Action::idle;
        check(move_toward(w,guide,(source+12)%width,(source+12)/width),"actual travel");
    }
    recipient.x=(source+11)%width;recipient.y=(source+11)/width;guide.action=Action::idle;
    auto* h=d::insert_holder(k,guide.id);check(h&&d::ensure_community(w,k,*h,guide),"actual community");
    h=&k.holders[d::holder_index(k,guide.id)];
    h->known=d::tech_bit(d::seasonal_observation)|d::tech_bit(d::water_sources);
    for(auto t:{d::seasonal_observation,d::water_sources}){
        auto* a=d::reserve_annual(k,h->community,t);check(a,"prerequisite level");a->level=a->historical_max=1;
    }
    if(level){h->known=h->known|d::tech_bit(d::migration_routes);auto* a=d::reserve_annual(k,h->community,d::migration_routes);
       check(a,"route level");a->level=a->historical_max=level;}
    k.last_opportunity=k.last_teaching=w.tick;
    return s;
}
static void test_owners(int argc,char** argv){
    {
        auto s=fixture(0);auto& w=s->world;auto& k=s->knowledge;auto& c=w.descendants[0];
        auto& stock=w.tiles[construction::location(c)];stock.food=1;k.last_opportunity=w.tick-d::normal_cadence+1;
        auto options=d::research_options(w,k,c,w.tick+1);
        check(options.topics[d::migration_routes].available,"actual research after both prerequisites");
        for(w.seed=1;d::select_topic(options,w,c,w.tick+1)!=d::migration_routes;++w.seed){}
        std::uint64_t stream=0;std::uint32_t die=0;for(;;++stream){Rng r{stream};r.bounded(1000,die);if(die==0)break;}
        w.streams[research].state=stream;++w.tick;
        {project_labor::Scope p;check(d::advance(w,k).kind==d::EventKind::started&&stock.food==0,"actual paid research");}
        for(unsigned i=0;i<d::work_required;++i){++w.tick;c.action=Action::idle;project_labor::Scope p;work_accident::Capture x;
            (void)d::advance(w,k);check(x.pending().work.size()==1&&x.pending().work[0].role==3,"actual research work");}
        check(k.first[d::migration_routes].founder==c.id&&d::actor_knows(k,c,d::migration_routes),"actual D1000 discovery");
    }
    for(unsigned level=1;level<=5;++level){
        auto s=fixture(level);auto& w=s->world;auto& k=s->knowledge;auto& guide=w.descendants[0];auto& recipient=w.descendants[1];
        const unsigned dest=guide.remembered.water-1;
        const auto offer=[&](){return migration_routes::offer(w,k,s->sites,s->reserve,s->wild,guide,nullptr);};
        check(offer().recipient==recipient.id&&offer().destination==dest&&offer().level==level,"known route outside local perception");
        check(technology_effects::local_work_factor(100,offer().level)==100+level,"shared five-level weight");
        w.tiles[construction::location(recipient)].water=1;check(!offer().recipient,"actual visible water removes demand");
        w.tiles[construction::location(recipient)].water=0;
        const auto before=construction::location(recipient);
        {
            std::unique_ptr<lab::FoodWorkEvidence> writer;
            if(argc==2&&level==5)writer=std::make_unique<lab::FoodWorkEvidence>((std::filesystem::path(argv[1])/"seed-47").string());
            work_accident::Capture work;
            // Use the shared live selector; choose a seed favoring the route
            // if another real opportunity exists.
            bool done=false;
            for(unsigned seed=1;seed<200&&!done;++seed){
                w.seed=seed;
                livestock::Work policy{{k,s->sites,s->reserve,s->farms,s->home,d::normal_cadence},s->wild,s->animals};
                done=policy(w,guide);
                if(done)check(recipient.remembered.water==dest+1,"actual shared selector admitted route");
            }
            check(done&&guide.action==Action::prospect&&work.pending().work.size()==1&&work.pending().work[0].role==20&&
                guide.career_time.ticks[career::work_time::index(20)]==1&&construction::location(recipient)==before&&
                w.tiles[dest].water==40&&!w.supplies.gathered_water,"paid guide not teleportation or stock creation");
            if(writer)writer->flush();
        }
        ++w.tick;guide.action=Action::idle;recipient.action=Action::idle;
        check(!offer().recipient,"no repeated paid route");
        const auto bytes=storage::lab_biology::encode(w);auto restored=storage::lab_biology::decode(bytes,w.seed,w.tick);
        check(storage::lab_biology::encode(*restored)==bytes&&restored->descendants[1].remembered.water==dest+1&&
              restored->descendants[0].career_time.occupation==20,"actual route and paid role persisted");
        auto& r=restored->descendants[1];
        const auto first=resource_memory::recall(r,true);check(first.found,"existing recall uses shared route");
        for(unsigned i=0;i<11;++i){
            r.action=Action::idle;
            act_survival_with_work(*restored,r,nullptr,NoDiscretionaryWork{});
            check(r.action==Action::move,"ordinary survival follows route");
            ++restored->tick;
        }
        check(construction::location(r)==dest&&restored->tiles[dest].water==40,"actual arrival without invented water");
        recipient.remembered.water=0;
        auto* h=d::holder_at(k,guide.id);d::reserve_annual(k,h->community,d::migration_routes)->level=0;
        check(!offer().recipient,"lost knowledge removes guide opportunity");
    }
    {
        auto s=fixture(5);auto& w=s->world;auto& k=s->knowledge;auto& guide=w.descendants[0];auto& recipient=w.descendants[1];
        const unsigned dest=guide.remembered.water-1;
        check(guide.remembered.food==dest+1,"actual prior food observation");
        guide.remembered.water=0;recipient.thirst=0;recipient.hunger=60;
        for(auto& t:s->wild.tiles){t.count.fill(0);t.meat=0;}
        const auto offer=[&](){return migration_routes::offer(w,k,s->sites,s->reserve,s->wild,guide,nullptr);};
        check(offer().recipient==recipient.id&&!offer().water&&offer().destination==dest,"actual food route");
        auto& local=s->wild.tiles[construction::location(recipient)];
        local.meat=1;check(!offer().recipient,"actual local meat removes food route demand");local.meat=0;
        work_accident::Capture work;
        check(migration_routes::work(w,k,s->sites,s->reserve,s->wild,guide,nullptr)&&
              recipient.remembered.food==dest+1&&w.tiles[dest].food==30&&work.pending().work.size()==1,
              "paid food guidance preserves actual stock");
    }
}
static void test_engine(const char* path){
        namespace fs=std::filesystem;
        namespace full=genesis::lab::full_engine;
        namespace archive=storage::lab_full_archive_checkpoint;
        namespace run=full::run_storage;
        const auto root=fs::path(path)/"engine";
        fs::create_directory(root);fs::create_directory(root/"checkpoint");fs::create_directory(root/"segments");
        auto sim=std::make_unique<integrated::Simulation>();
        check(sim->create(47)&&sim->configure_cadence(d::normal_cadence),"actual engine origin");
        auto s=std::make_unique<integrated::State>(sim->state());auto& w=s->world;auto& k=s->knowledge;
        auto& guide=w.descendants[0];auto& recipient=w.descendants[1];
        unsigned source=width*height;
        for(unsigned i=0;i<w.tiles.size();++i){
            if(i%width+12>=unsigned(width))continue;
            bool good=true;
            for(unsigned j=i;j<=i+12;++j)
                good=good&&land_walkable(w,j%width,j/width)&&!founder_policy::contains(s->garden.sanctuary,j%width,j/width);
            if(good){source=i;break;}
        }
        check(source<w.tiles.size(),"actual contiguous land");
        for(unsigned i=0;i<w.tiles.size();++i)
            if(std::abs(int(i%width)-int((source+11)%width))+std::abs(int(i/width)-int((source+11)/width))<=10)
                w.tiles[i].water=0;
        w.tiles[source].water=40;guide.x=source%width;guide.y=source/width;
        resource_memory::observe(w,guide);
        for(unsigned i=0;i<12;++i){guide.action=Action::idle;check(move_toward(w,guide,(source+12)%width,(source+12)/width),"actual guide route travel");}
        guide.action=Action::idle;guide.hunger=guide.thirst=guide.fatigue=0;
        recipient.x=(source+11)%width;recipient.y=(source+11)/width;recipient.thirst=60;recipient.hunger=recipient.fatigue=0;
        auto* h=d::insert_holder(k,guide.id);check(h&&d::ensure_community(w,k,*h,guide),"actual community");
        h=&k.holders[d::holder_index(k,guide.id)];
        for(auto t:{d::seasonal_observation,d::water_sources,d::migration_routes}){
            h->known=h->known|d::tech_bit(t);
            auto* a=d::reserve_annual(k,h->community,t);check(a,"actual route knowledge");a->level=a->historical_max=5;
        }
        const auto accepted=w.seed;
        sim=std::make_unique<integrated::Simulation>();check(sim->restore(*s,{}),"restore actual route origin");s.reset();
        archive::HostArchiveCheckpoint disk((root/"checkpoint").string());
        auto history=storage::lab_full_history::DiskIndex::load((root/"checkpoint").string(),accepted,0,
            sim->state().world.next_citizen_id,archive::profile_identity());
        disk.save(sim->state(),history,true);
        run::immutable_text(root/"run.meta",run::run_meta(47,accepted,d::normal_cadence));
        for(std::uint64_t end:{1,2}){
            auto loaded=disk.load(47,d::normal_cadence);
            sim=std::make_unique<integrated::Simulation>();
            check(archive::install(*sim,*loaded.snapshot,loaded.history),"actual route checkpoint install");
            auto lineage=storage::ReplayLineage::build_verified(sim->state().world,loaded.history);
            const auto start=sim->state().world.tick;loaded.snapshot.reset();
            const auto folder=root/"segments"/(std::to_string(start)+"-"+std::to_string(end)+".segment");
            fs::create_directory(folder);
            full::LifetimeEvidence lifetime(sim->state().world,loaded.history,root.string());
            auto result=full::run_segment(*sim,loaded.history,lineage,47,d::normal_cadence,end,end,22,folder,lifetime);
            check(result.end_tick==end,"actual engine step");
            run::immutable_text(folder/"segment.meta",run::segment_meta(47,accepted,d::normal_cadence,start,end,result.peak,result.status,folder));
            disk.save(sim->state(),loaded.history);
            const auto* worker=live_citizen(sim->state().world,3);
            check(worker&&worker->career_time.ticks[career::work_time::index(20)]==1,"actual integrated guide paid action");
        }
}
int main(int argc,char** argv){
 try{
    test_owners(argc,argv);
    if(argc==2)test_engine(argv[1]);
    std::cout<<"migration routes: actual paid discovery, all five levels, guide, existing movement, and replay passed\n";
 }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
}
