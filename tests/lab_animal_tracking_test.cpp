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
    auto sim=std::make_unique<integrated::Simulation>();check(sim->create(47),"create actual planet");
    auto s=std::make_unique<integrated::State>(sim->state());auto& w=s->world;
    w.tick=20*ticks_per_year;
    unsigned source=width*height;
    for(unsigned i=0;i+1<w.tiles.size();++i)
        if(i%width+1<unsigned(width)&&land_walkable(w,i%width,i/width)&&land_walkable(w,(i+1)%width,(i+1)/width)&&
           !s->wild.developed[i]&&wildlife::prey_available(s->wild.tiles[i])&&!wildlife::prey_available(s->wild.tiles[i+1])&&
           !founder_policy::contains(s->garden.sanctuary,i%width,i/width)&&
           !founder_policy::contains(s->garden.sanctuary,(i+1)%width,(i+1)/width)&&
           std::abs(int(i%width)-int(w.founders[0].x))+std::abs(int(i/width)-int(w.founders[0].y))>5){
            source=i;break;
        }
    check(source<w.tiles.size(),"actual accessible source and receiver");
    for(auto& t:w.tiles)t.food=t.wood=t.stone=t.water=0;
    for(unsigned i=0;i<w.descendant_count;++i){
        auto& c=w.descendants[i];c.x=w.founders[0].x;c.y=w.founders[0].y;
        c.action=Action::idle;c.hunger=c.thirst=c.fatigue=0;c.health=100;c.personality.fill(50);c.birth_personality=c.personality;
    }
    auto& worker=w.descendants[0];auto& recipient=w.descendants[1];
    worker.x=source%width;worker.y=source/width;recipient.x=(source+1)%width;recipient.y=(source+1)/width;
    recipient.hunger=60;recipient.thirst=0;
    auto* h=d::insert_holder(s->knowledge,worker.id);
    check(h!=nullptr,"tracker holder");h->community=0;
    s->knowledge.community_count=1;s->knowledge.communities[0].id=1;s->knowledge.next_community=2;
    if(level){
        h->known=d::tech_bit(d::animal_tracking);
        auto* annual=d::reserve_annual(s->knowledge,0,d::animal_tracking);check(annual!=nullptr,"level slot");
        annual->level=annual->historical_max=level;
    }
    s->knowledge.last_opportunity=w.tick;s->knowledge.last_teaching=w.tick;
    return s;
}
static void test_owners(){
        // Primitive genuinely enters the shared research admission and D1000 draw.
        {
            auto s=fixture(0);auto& w=s->world;auto& k=s->knowledge;auto& actor=w.descendants[0];
            auto& stock=w.tiles[construction::location(actor)];stock.food=1;w.descendants[1].health=0;
            k.last_opportunity=w.tick-d::normal_cadence+1;
            const auto options=d::research_options(w,k,actor,w.tick+1);
            check(options.topics[d::animal_tracking].available,"actual animal tracking research offer");
            for(w.seed=1;d::select_topic(options,w,actor,w.tick+1)!=d::animal_tracking;++w.seed){}
            std::uint64_t stream=0;std::uint32_t die=0;
            for(;;++stream){Rng r{stream};r.bounded(1000,die);if(die==0)break;}
            w.streams[research].state=stream;
            ++w.tick;{project_labor::Scope project;
            check(d::advance(w,k).kind==d::EventKind::started&&stock.food==0,"actual paid research admission");}
            for(unsigned i=0;i<d::work_required;++i){
                ++w.tick;actor.action=Action::idle;project_labor::Scope project;work_accident::Capture work;
                (void)d::advance(w,k);
                check(work.pending().work.size()==1&&work.pending().work[0].role==3,"research action");
            }
            check(k.first[d::animal_tracking].founder==actor.id&&k.successes==1&&d::actor_knows(k,actor,d::animal_tracking),"actual discovery");
        }
        for(unsigned level=1;level<=5;++level){
            auto s=fixture(level);auto& w=s->world;auto& k=s->knowledge;
            auto& worker=w.descendants[0];auto& recipient=w.descendants[1];
            const auto source=construction::location(worker),target=construction::location(recipient);
            s->wild.tiles[target].meat=0;
            const auto actual_before=s->wild.tiles[source].count;
            const auto offer=[&](){return animal_tracking::offer(w,k,s->sites,s->reserve,s->wild,worker,nullptr);};
            check(offer().recipient==recipient.id,"actual prey and food shortage");
            w.tiles[target].food=1;check(!offer().recipient,"local food removes tracking demand");w.tiles[target].food=0;
            s->wild.developed[source]=1;check(!offer().recipient,"developed land not tracking source");s->wild.developed[source]=0;
            const auto expiry=w.tick+1+100+level;
            {
                work_accident::Capture work;
                livestock::Work policy{{k,s->sites,s->reserve,s->farms,s->home,d::normal_cadence},s->wild,s->animals};
                check(policy(w,worker)&&worker.action==Action::prospect,"actual shared paid tracker work");
                check(recipient.remembered.prey==source+1&&recipient.remembered.prey_until==expiry&&
                      s->wild.tiles[source].count==actual_before&&!s->wild.tiles[source].meat&&!w.supplies.gathered_food&&
                      worker.career_time.ticks[career::work_time::index(17)]==1&&worker.career_time.occupation==17&&
                      work.pending().work.size()==1&&work.pending().work[0].role==17,
                      "actual observation is paid time, never created animals or food");
            }
            ++w.tick;worker.action=Action::idle;recipient.action=Action::idle;
            check(!offer().recipient,"active observation suppresses redundant paid tracker");
            const auto bytes=storage::lab_biology::encode(w);
            auto restored=storage::lab_biology::decode(bytes,w.seed,w.tick);
            check(storage::lab_biology::encode(*restored)==bytes&&restored->descendants[1].remembered.prey==source+1&&
                  restored->descendants[1].remembered.prey_until==expiry&&restored->descendants[0].career_time.occupation==17,
                  "both location and expiry persist with paid occupation");
            // The actual reported prey can guide a Pixel that moved beyond
            // ordinary perception. Isolate the source from unrelated game
            // resources; no remote live-stock peek is allowed.
            unsigned far=width*height;
            for(unsigned i=0;i<w.tiles.size();++i)
                if(land_walkable(w,i%width,i/width)&&std::abs(int(i%width)-int(source%width))+
                    std::abs(int(i/width)-int(source/width))>maximum_search_radius+1){far=i;break;}
            check(far<w.tiles.size(),"actual remote accessible test location");
            recipient.x=far%width;recipient.y=far/width;
            auto isolated=std::make_unique<wildlife::Wildlife>();
            isolated->tiles[source]=s->wild.tiles[source];
            wildlife::MealPolicy food{{k,s->sites,s->reserve,s->cooked},*isolated,s->ecology,nullptr};
            const auto found=wildlife::seek_food(w,recipient,food);
            check(found.found&&unsigned(found.y)*width+found.x==source,"actual survival uses remembered remote observation");
            isolated->tiles[source].count={};
            const auto stale=wildlife::seek_food(w,recipient,food);
            check(stale.found&&stale.x==found.x&&stale.y==found.y,"no magical remote stock lookup");
            if(level==5){
                w.tick=expiry;resource_memory::observe(w,recipient);
                check(!recipient.remembered.prey&&!wildlife::seek_food(w,recipient,food).found,"stale remembered track expires");
            }else{
                recipient.x=source%width;recipient.y=source/width;resource_memory::observe(w,recipient);
                check(!recipient.remembered.prey&&!wildlife::seek_food(w,recipient,food).found,"arrival clears stale track");
            }
            recipient.x=target%width;recipient.y=target/width;
            d::reserve_annual(k,0,d::animal_tracking)->level=0;
            check(!offer().recipient,"knowledge loss denies future paid observation");
        }
}
int main(int argc,char** argv){
    try{
        test_owners();
        if(argc==2){
            // Actual full engine and checkpoint transaction in addition to
            // the isolated work owner. No long horizon or calibration.
            namespace fs=std::filesystem;
            namespace full=genesis::lab::full_engine;
            namespace archive=storage::lab_full_archive_checkpoint;
            namespace run=full::run_storage;
            const auto root=fs::path(argv[1])/"engine";
            fs::create_directory(root);fs::create_directory(root/"checkpoint");fs::create_directory(root/"segments");
            auto sim=std::make_unique<integrated::Simulation>();
            check(sim->create(47)&&sim->configure_cadence(d::normal_cadence),"actual engine initial world");
            auto s=std::make_unique<integrated::State>(sim->state());auto& w=s->world;auto& k=s->knowledge;
            auto& worker=w.descendants[0];auto& recipient=w.descendants[1];
            unsigned source=width*height;
            for(unsigned i=0;i+1<w.tiles.size();++i)
                if(i%width+1<unsigned(width)&&land_walkable(w,i%width,i/width)&&land_walkable(w,(i+1)%width,(i+1)/width)&&
           !s->wild.developed[i]&&wildlife::prey_available(s->wild.tiles[i])&&!wildlife::prey_available(s->wild.tiles[i+1])&&
                   !founder_policy::contains(s->garden.sanctuary,i%width,i/width)&&
                   !founder_policy::contains(s->garden.sanctuary,(i+1)%width,(i+1)/width)&&
                   std::abs(int(i%width)-int(w.founders[0].x))+std::abs(int(i/width)-int(w.founders[0].y))>8){
                    source=i;break;
                }
            check(source<w.tiles.size(),"actual prey source and hungry receiver");
            worker.x=source%width;worker.y=source/width;recipient.x=(source+1)%width;recipient.y=(source+1)/width;
            worker.hunger=worker.thirst=worker.fatigue=0;recipient.fatigue=0;recipient.hunger=60;recipient.thirst=0;
            w.tiles[source].food=0;w.tiles[source+1].food=0;s->wild.tiles[source+1].meat=0;
            auto* holder=d::insert_holder(k,worker.id);check(holder&&d::ensure_community(w,k,*holder,worker),"actual community");
            holder=&k.holders[d::holder_index(k,worker.id)];holder->known=d::tech_bit(d::animal_tracking);
            auto* annual=d::reserve_annual(k,holder->community,d::animal_tracking);
            check(annual!=nullptr,"actual tracker level");annual->level=annual->historical_max=5;
            const auto accepted=w.seed;
            sim=std::make_unique<integrated::Simulation>();check(sim->restore(*s,{}),"restore actual controlled tracking origin");s.reset();
            archive::HostArchiveCheckpoint disk((root/"checkpoint").string());
            auto history=storage::lab_full_history::DiskIndex::load((root/"checkpoint").string(),accepted,0,
                    sim->state().world.next_citizen_id,archive::profile_identity());
            disk.save(sim->state(),history,true);
            run::immutable_text(root/"run.meta",run::run_meta(47,accepted,d::normal_cadence));
            for(std::uint64_t end:{1,2}){
                auto loaded=disk.load(47,d::normal_cadence);
                sim=std::make_unique<integrated::Simulation>();check(archive::install(*sim,*loaded.snapshot,loaded.history),"actual tracking checkpoint install");
                auto lineage=storage::ReplayLineage::build_verified(sim->state().world,loaded.history);
                const auto start=sim->state().world.tick;loaded.snapshot.reset();
                const auto folder=root/"segments"/(std::to_string(start)+"-"+std::to_string(end)+".segment");
                fs::create_directory(folder);
                full::LifetimeEvidence lifetime(sim->state().world,loaded.history,root.string());
                auto result=full::run_segment(*sim,loaded.history,lineage,47,d::normal_cadence,end,end,22,folder,lifetime);
                check(result.end_tick==end,"actual tracking engine progression");
                run::immutable_text(folder/"segment.meta",run::segment_meta(47,accepted,d::normal_cadence,start,end,result.peak,result.status,folder));
                disk.save(sim->state(),loaded.history);
                const auto* paid=live_citizen(sim->state().world,3);
                check(paid&&paid->career_time.ticks[career::work_time::index(17)]>=1,"actual integrated tracker paid action");
            }
        }
        if(argc==2){
            auto s=fixture(5);auto& w=s->world;auto& k=s->knowledge;
            auto& worker=w.descendants[0];auto& recipient=w.descendants[1];
            s->wild.tiles[construction::location(recipient)].meat=0;
            lab::FoodWorkEvidence writer((std::filesystem::path(argv[1])/"seed-47").string());
            {work_accident::Capture work;
             check(animal_tracking::work(w,k,s->sites,s->reserve,s->wild,worker,nullptr),"actual tracked observation writer");}
            ++w.tick;writer.drain();writer.flush();
        }
        std::cout<<"PASS actual animal tracking discovery, paid observations, five-level expiry, remembered survival search, loss and checkpoint\n";
    }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
}
