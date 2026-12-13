#define PG_LAB_MVP_WIRING_EXPERIMENT
#define PG_CONFLICT_GATE_FACES 500
#define PG_CONFLICT_ESCALATION_FACES 500
#define PG_CONFLICT_MAX_DAMAGE 100
#include "../tools/lab_full_profile.hpp"
#include "../storage/lab_full_checkpoint.hpp"
#include "../tools/lab_carrying_evidence.hpp"
#include "../tools/lab_cordage_evidence.hpp"
#include "../tools/lab_full_runner.hpp"
#include "../tools/lab_full_archive_retirement.hpp"
#include <filesystem>
#include <fstream>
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
    for(unsigned i=0;i+1<w.tiles.size();++i)
        if(i%width+1<unsigned(width)&&land_walkable(w,i%width,i/width)&&land_walkable(w,(i+1)%width,(i+1)/width)&&
           !s->wild.developed[i]&&!founder_policy::contains(s->garden.sanctuary,i%width,i/width)&&
           !founder_policy::contains(s->garden.sanctuary,(i+1)%width,(i+1)/width)){source=i;break;}
    check(source<w.tiles.size(),"actual adjacent source");
    for(auto& t:w.tiles)t.food=t.wood=t.stone=t.water=0;
    for(unsigned i=0;i<w.descendant_count;++i){
        auto& c=w.descendants[i];c.x=w.founders[0].x;c.y=w.founders[0].y;c.action=Action::idle;
        c.hunger=c.thirst=c.fatigue=0;c.health=100;c.personality.fill(50);c.birth_personality=c.personality;
    }
    auto& c=w.descendants[0];auto& r=w.descendants[1];
    c.x=source%width;c.y=source/width;r.x=(source+1)%width;r.y=(source+1)/width;r.hunger=60;
    // Use an actual ordinary two-portion recipient capability, not free capacity.
    r.strength=50;
    w.tiles[source].food=30;w.tiles[source].wood=10;
    s->wild.tiles[source+1].meat=0;
    auto* h=d::insert_holder(k,c.id);check(h&&d::ensure_community(w,k,*h,c),"actual community");h=&k.holders[d::holder_index(k,c.id)];
    h->known=d::tech_bit(d::cordage);
    auto* a=d::reserve_annual(k,h->community,d::cordage);check(a,"actual cordage knowledge");a->level=a->historical_max=1;
    if(level){h->known=h->known|d::tech_bit(d::carrying);a=d::reserve_annual(k,h->community,d::carrying);check(a,"actual carrying level");a->level=a->historical_max=level;}
    k.last_teaching=k.last_opportunity=w.tick;
    return s;
}
static void test_research(){
    auto s=fixture(0);auto& w=s->world;auto& k=s->knowledge;auto& c=w.descendants[0];
    const auto source=construction::location(c);auto& stock=w.tiles[source];
    stock.food=1;stock.wood=1;k.last_opportunity=w.tick-d::normal_cadence+1;
    auto options=d::research_options(w,k,c,w.tick+1);check(options.topics[d::carrying].available,"actual research offer");
    for(w.seed=1;d::select_topic(options,w,c,w.tick+1)!=d::carrying;++w.seed){}
    std::uint64_t stream=0;std::uint32_t die=0;for(;;++stream){Rng r{stream};r.bounded(1000,die);if(die==0)break;}
    w.streams[research].state=stream;++w.tick;
    {project_labor::Scope p;check(d::advance(w,k).kind==d::EventKind::started&&!stock.food&&!stock.wood,"actual paid research materials");}
    for(unsigned i=0;i<d::work_required;++i){++w.tick;c.action=Action::idle;project_labor::Scope p;work_accident::Capture x;(void)d::advance(w,k);
        check(x.pending().work.size()==1&&x.pending().work[0].role==3,"actual research work");}
    check(k.first[d::carrying].founder==c.id&&d::actor_knows(k,c,d::carrying),"actual D1000 discovery");
}
static void levels(const char* path){
    for(unsigned level=1;level<=5;++level){
        auto s=fixture(level);auto& w=s->world;auto& k=s->knowledge;auto& c=w.descendants[0];auto& r=w.descendants[1];
        w.tick=0;k.last_teaching=k.last_opportunity=0;
        auto& stock=s->wild.raw_hides;auto& assets=stock.baskets;
        const unsigned source=construction::location(c),dest=construction::location(r);
        auto& food=w.tiles[source].food;auto& biomass=s->wild.tiles[source].forage_stock;biomass=10;
        const auto offer=[&](){return carrying::offer(w,k,s->sites,s->reserve,s->wild,c,nullptr);};
        check(offer().kind==carrying::Kind::none,"knowledge creates no basket or binding");
        material_demand::Index demand;
        std::unique_ptr<lab::CarryingEvidence> writer;
        const auto origin=w.tick;
        std::ofstream services;
        if(path&&level==5){const auto prefix=(std::filesystem::path(path)/"seed-47").string();
            writer=std::make_unique<lab::CarryingEvidence>(prefix,assets);
            services.open(prefix+".services.csv");services<<"tick,portable_gathered_food\n";
            writer->snapshot(assets,origin);services<<origin<<",0\n";}
        ++w.tick;{work_accident::Capture x;
            check(cordage::runtime::commit(s->wild,w,k,c,nullptr,demand)&&biomass==9&&stock.bindings.produced==1,"actual paid binding from rooted biomass");}
        c.action=Action::idle;
        if(writer){writer->drain(assets,w.tick);writer->snapshot(assets,w.tick);services<<w.tick<<",0\n";}
        check(offer().kind==carrying::Kind::make&&technology_effects::local_work_factor(100,offer().level)==100+level,"actual recipe and five levels");
        const auto choose=[&](){
            const auto seed=w.seed;
            bool chosen=false;
            for(unsigned candidate=1;candidate<1000&&!chosen;++candidate){
                w.seed=candidate;
                livestock::Work policy{{k,s->sites,s->reserve,s->farms,s->home,d::normal_cadence},s->wild,s->animals};
                if(policy(w,c)&&c.action==Action::process_material)chosen=true;
                else if(c.action!=Action::idle)return false;
            }
            w.seed=seed;return chosen;
        };
        {work_accident::Capture x;
            check(choose()&&assets.made==1&&assets.remaining[source]==8&&
                stock.bindings.consumed==1&&w.tiles[source].wood==9&&food==30&&!r.carried.food&&x.pending().work[0].role==21,
                "actual separate assembly costs material and labor");}
        ++w.tick;c.action=Action::idle;
        if(writer){writer->drain(assets,w.tick);writer->snapshot(assets,w.tick);services<<w.tick<<",0\n";}
        check(hides::valid(stock,w.tick),"basket and binding reconcile");
        // Full ecology codec retains physical asset identity and wear.
        const auto ctx=storage::lab_ecology::Context{w.seed,w.tick,0,0}; const auto e=storage::lab_ecology::encode(*s,ctx);auto decoded=storage::lab_ecology::decode(e,ctx);
        check(decoded->wild.raw_hides.baskets.remaining[source]==8&&decoded->wild.raw_hides.baskets.made==1,"actual basket checkpoint");
        storage::lab_ecology::install(*s,*decoded);
        check(offer().kind==carrying::Kind::deliver,"actual asset unlocks two-portion trip");
        food=13;check(offer().kind==carrying::Kind::none,"cannot take second portion below reserve");food=30;
        {work_accident::Capture x;
            check(choose()&&construction::location(c)==dest&&
                assets.remaining[dest]==7&&!assets.remaining[source]&&assets.trips==1&&r.carried.food==2&&food==28&&
                w.supplies.gathered_food==2&&x.pending().work[0].role==21,"real transport and two-portions conserved");}
        ++w.tick;c.action=Action::idle;
        if(writer){writer->drain(assets,w.tick);writer->snapshot(assets,w.tick);services<<w.tick<<",2\n";}
        check(portable::valid_ledger(w)&&hides::valid(stock,w.tick),"real portable and basket stock conserved");
        auto bytes=storage::lab_biology::encode(w);auto restored=storage::lab_biology::decode(bytes,w.seed,w.tick);
        check(storage::lab_biology::encode(*restored)==bytes&&restored->descendants[1].carried.food==2&&
            restored->descendants[0].career_time.ticks[career::work_time::index(21)]==2,"paid carrier and portable stock checkpoint");
        // Consume actual stock; basket is still at the recipient tile.
        r.action=Action::idle;check(portable::take(w,r,r,false)&&portable::take(w,r,r,false),"actual recipient uses delivered portions");
        check(offer().kind==carrying::Kind::return_empty,"real new shortage makes empty return useful");
        {work_accident::Capture x;check(choose()&&construction::location(c)==source&&
            assets.remaining[source]==7&&!assets.remaining[dest]&&assets.trips==1,"empty return physically relocates asset, no food credit");}
        ++w.tick;c.action=Action::idle;
        if(writer){writer->drain(assets,w.tick);writer->snapshot(assets,w.tick);services<<w.tick<<",2\n";}
        auto* h=d::holder_at(k,c.id);d::reserve_annual(k,h->community,d::carrying)->level=0;
        check(offer().kind==carrying::Kind::none&&assets.remaining[source]==7,"loss disables work without erasing real basket");
        check(portable::valid_ledger(w)&&hides::valid(stock,w.tick),"final conserved custody");
    }
}
static void engine(const char* path){
    namespace fs=std::filesystem;
    namespace full=genesis::lab::full_engine;
    namespace archive=storage::lab_full_archive_checkpoint;
    namespace run=full::run_storage;
    const auto root=fs::path(path)/"engine";
    fs::create_directory(root);fs::create_directory(root/"checkpoint");fs::create_directory(root/"segments");
    auto sim=std::make_unique<integrated::Simulation>();
    check(sim->create(47)&&sim->configure_cadence(d::normal_cadence),"actual engine origin");
    auto s=std::make_unique<integrated::State>(sim->state());auto& w=s->world;auto& k=s->knowledge;
    auto& c=w.descendants[0];auto& r=w.descendants[1];
    unsigned source=width*height;
    for(unsigned i=0;i+1<w.tiles.size();++i)
        if(i%width+1<unsigned(width)&&land_walkable(w,i%width,i/width)&&land_walkable(w,(i+1)%width,(i+1)/width)&&
           !s->wild.developed[i]&&!founder_policy::contains(s->garden.sanctuary,i%width,i/width)&&
           !founder_policy::contains(s->garden.sanctuary,(i+1)%width,(i+1)/width)&&
           std::abs(int(i%width)-int(w.founders[0].x))+std::abs(int(i/width)-int(w.founders[0].y))>8){source=i;break;}
    check(source<w.tiles.size(),"actual engine accessible source");
    const unsigned target=source+1;
    c.x=source%width;c.y=source/width;r.x=target%width;r.y=target/width;
    c.hunger=c.thirst=c.fatigue=0;r.hunger=30;r.thirst=95;r.fatigue=0;r.strength=50;
    w.tiles[source].food=30;w.tiles[source].wood=10;
    w.tiles[target].food=0;w.tiles[target].water=100;
    check(!s->wild.tiles[target].meat,"actual empty recipient meat");
    s->wild.tiles[source].forage_stock=10;
    auto* h=d::insert_holder(k,c.id);check(h&&d::ensure_community(w,k,*h,c),"actual community");
    h=&k.holders[d::holder_index(k,c.id)];
    for(auto tech:{d::cordage,d::carrying}){
        h->known=h->known|d::tech_bit(tech);auto* a=d::reserve_annual(k,h->community,tech);
        check(a,"actual retained level");a->level=a->historical_max=5;
    }
    const auto accepted=w.seed;
    sim=std::make_unique<integrated::Simulation>();check(sim->restore(*s,{}),"restore actual carrier origin");s.reset();
    archive::HostArchiveCheckpoint disk((root/"checkpoint").string());
    auto history=storage::lab_full_history::DiskIndex::load((root/"checkpoint").string(),accepted,0,
        sim->state().world.next_citizen_id,archive::profile_identity());
    disk.save(sim->state(),history,true);
    run::immutable_text(root/"run.meta",run::run_meta(47,accepted,d::normal_cadence));
    for(std::uint64_t end=1;end<=5;++end){
        auto loaded=disk.load(47,d::normal_cadence);
        sim=std::make_unique<integrated::Simulation>();
        check(archive::install(*sim,*loaded.snapshot,loaded.history),"actual carrier checkpoint install");
        auto lineage=storage::ReplayLineage::build_verified(sim->state().world,loaded.history);
        const auto start=sim->state().world.tick;loaded.snapshot.reset();
        const auto folder=root/"segments"/(std::to_string(start)+"-"+std::to_string(end)+".segment");
        fs::create_directory(folder);
        full::LifetimeEvidence lifetime(sim->state().world,loaded.history,root.string());
        auto result=full::run_segment(*sim,loaded.history,lineage,47,d::normal_cadence,end,end,22,folder,lifetime);
        check(result.end_tick==end,"actual engine step");
        run::immutable_text(folder/"segment.meta",run::segment_meta(47,accepted,d::normal_cadence,start,end,result.peak,result.status,folder));
        disk.save(sim->state(),loaded.history);
    }
    const auto& final=sim->state();
    check(final.wild.raw_hides.baskets.made==1&&final.wild.raw_hides.baskets.trips>=1&&
        live_citizen(final.world,3)->career_time.ticks[career::work_time::index(21)]>=2,
        "actual integrated basket assembly and loaded trip");
}
int main(int argc,char** argv){try{test_research();levels(argc==2?argv[1]:nullptr);if(argc==2)engine(argv[1]);std::cout<<"PASS actual basket research, finite assembly, two-portion travel, return, all five levels and persistence\n";}
catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
