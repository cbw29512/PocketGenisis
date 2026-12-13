#define PG_LAB_MVP_WIRING_EXPERIMENT
#define PG_CONFLICT_GATE_FACES 500
#define PG_CONFLICT_ESCALATION_FACES 500
#define PG_CONFLICT_MAX_DAMAGE 100
#include "../tools/lab_full_profile.hpp"
#include "../storage/lab_infrastructure_component.hpp"
#include "../tools/lab_food_work_evidence.hpp"
#include "../tools/lab_food_stock_evidence.hpp"
#include <filesystem>
#include <fstream>
#include <iostream>
#include <memory>
#include <stdexcept>
using namespace genesis;
namespace d=discovery;
namespace codec=storage::lab_infrastructure;
static void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
inline constexpr auto quarter=calendar::year_ticks/4;
inline constexpr auto autumn=20*calendar::year_ticks+2*quarter;
inline constexpr auto winter=20*calendar::year_ticks+3*quarter;
static std::unique_ptr<integrated::State> fixture(unsigned level){
    auto sim=std::make_unique<integrated::Simulation>();check(sim->create(47)&&sim->configure_cadence(d::normal_cadence),"actual planet");
    auto s=std::make_unique<integrated::State>(sim->state());auto& w=s->world;auto& k=s->knowledge;
    w.tick=autumn-1;
    unsigned tile=width*height;
    for(unsigned i=0;i<w.tiles.size()/2;++i)
        if(land_walkable(w,i%width,i/width)&&!founder_policy::contains(s->garden.sanctuary,i%width,i/width)&&
           std::abs(int(i%width)-int(w.founders[0].x))+std::abs(int(i/width)-int(w.founders[0].y))>8){tile=i;break;}
    check(tile<w.tiles.size(),"actual northern land");
    for(auto& t:w.tiles)t.wood=t.stone=t.food=0;
    auto& c=w.descendants[0];c.x=tile%width;c.y=tile/width;c.health=100;c.hunger=c.thirst=c.fatigue=0;c.action=Action::idle;
    c.personality.fill(50);c.birth_personality=c.personality;
    auto* holder=d::insert_holder(k,c.id);check(holder&&d::ensure_community(w,k,*holder,c),"actual community");
    holder=&k.holders[d::holder_index(k,c.id)];
    if(level){holder->known=d::tech_bit(d::seasonal_observation);auto* a=d::reserve_annual(k,holder->community,d::seasonal_observation);
       check(a!=nullptr,"actual seasonal level");a->level=a->historical_max=level;}
    auto& site=s->sites.sites[construction::store];site.stage=construction::Stage::complete;
    site.tile=tile;site.work=construction::blueprints[construction::store].work;
    site.started=1;site.finished=site.last_work=2;
    k.last_opportunity=k.last_teaching=w.tick;
    return s;
}
static void observe(integrated::State& s,std::uint64_t before,unsigned food){
    auto& w=s.world;auto& k=s.knowledge;auto& c=w.descendants[0];
    w.tick=before;k.last_teaching=k.last_opportunity=w.tick;
    c.action=Action::idle;c.hunger=c.thirst=c.fatigue=0;
    w.tiles[construction::location(c)].food=food;
    livestock::Work policy{{k,s.sites,s.reserve,s.farms,s.home,d::normal_cadence},s.wild,s.animals};
    check(policy(w,c)&&policy.seasonal_workers[0]==c.id,"actual shared observation choice");
    ++w.tick;project_labor::Scope projects;projects.reserve(w,c.id);work_accident::Capture work;
    check(seasonal_observation::work(w,k,s.sites,s.reserve,c,0,nullptr)&&work.pending().work.size()==1&&
          work.pending().work[0].role==19,"actual paid observation");
    c.action=Action::idle;
    check(!seasonal_observation::work(w,k,s.sites,s.reserve,c,0,nullptr),"same season cannot earn duplicate work");
}
int main(int argc,char** argv){
 try{
    {
        auto s=fixture(0);auto& w=s->world;auto& k=s->knowledge;auto& actor=w.descendants[0];
        auto& stock=w.tiles[construction::location(actor)];stock.food=1;k.last_opportunity=w.tick-d::normal_cadence+1;
        const auto options=d::research_options(w,k,actor,w.tick+1);
        check(options.topics[d::seasonal_observation].available,"actual seasonal research offer");
        for(w.seed=1;d::select_topic(options,w,actor,w.tick+1)!=d::seasonal_observation;++w.seed){}
        std::uint64_t stream=0;std::uint32_t die=0;for(;;++stream){Rng r{stream};r.bounded(1000,die);if(die==0)break;}
        w.streams[research].state=stream;
        ++w.tick;{project_labor::Scope project;check(d::advance(w,k).kind==d::EventKind::started&&stock.food==0,"actual paid research input");}
        for(unsigned i=0;i<d::work_required;++i){++w.tick;actor.action=Action::idle;project_labor::Scope project;work_accident::Capture work;
            (void)d::advance(w,k);check(work.pending().work.size()==1&&work.pending().work[0].role==3,"actual paid research");}
        check(k.first[d::seasonal_observation].founder==actor.id&&d::actor_knows(k,actor,d::seasonal_observation),"actual D1000 discovery");
    }
    for(unsigned level=1;level<=5;++level){
        auto s=fixture(level);auto& w=s->world;auto& k=s->knowledge;auto& c=w.descendants[0];
        auto& site=s->sites.sites[construction::store];auto& stock=storage::local_state(s->reserve,0);
        check(seasonal_observation::planning_factor(w,k,site,stock,c,100)==100,"no magical future forecast");
        observe(*s,autumn-1,50);
        check(stock.seasonal.observed[2]==autumn&&stock.seasonal.food[2]==50&&
              seasonal_observation::planning_factor(w,k,site,stock,c,100)==100,"one actual season insufficient");
        observe(*s,winter-1,10);
        check(stock.seasonal.observed[3]==winter&&stock.seasonal.food[3]==10&&
              c.career_time.ticks[career::work_time::index(19)]==2&&c.career_time.occupation==19,
              "actual elapsed seasons and paid work");
        const auto bytes=codec::encode_external(*s);auto restored=codec::decode(bytes,w,k);codec::install(*s,*restored);
        check(codec::encode_external(*s)==bytes&&stock.seasonal.food[2]==50&&stock.seasonal.food[3]==10,"actual seasonal observations persist");
        w.tick=autumn+calendar::year_ticks;k.last_opportunity=k.last_teaching=w.tick;c.action=Action::idle;
        check(seasonal_observation::planning_factor(w,k,site,stock,c,100)==100+level,"past measured shortfall tilts autumn selection");
        if(level==5){
            auto* holder=&k.holders[d::holder_index(k,c.id)];holder->known=holder->known|d::tech_bit(d::food_storage);
            auto* a=d::reserve_annual(k,holder->community,d::food_storage);check(a!=nullptr,"actual local storage knowledge");a->level=a->historical_max=1;
            stock.target=6;stock.refilling=true;w.tiles[site.tile].food=50;
            std::array<career::LocalWorkOffer,17> boosted{};boosted[1]={career::scale,50,105,true};boosted[16]={career::scale,50,100,true};
            auto neutral=boosted;neutral[1].factor=100;
            constexpr auto domain=UINT64_C(0x464f4f4443415245);
            bool differs=false;
            for(unsigned seed=1;seed<1000;++seed){
                auto actual=career::choose_local_work(boosted,seed,c.id,w.tick+1,domain);
                auto baseline=career::choose_local_work(neutral,seed,c.id,w.tick+1,domain);
                if(actual==baseline)continue;
                w.seed=seed;livestock::Work policy{{k,s->sites,s->reserve,s->farms,s->home,d::normal_cadence},s->wild,s->animals};
                check(policy(w,c)&&((actual==1&&policy.store_workers[0].count==1&&!policy.seasonal_workers[0])||
                    (actual==16&&policy.seasonal_workers[0]==c.id&&!policy.store_workers[0].count)),
                    "actual D100 live choice uses recorded seasonal benefit");
                differs=true;break;
            }
            check(differs,"actual retained bonus can change shared choice");
        }
        auto* holder=d::holder_at(k,c.id);d::reserve_annual(k,holder->community,d::seasonal_observation)->level=0;
        check(seasonal_observation::planning_factor(w,k,site,stock,c,100)==100&&stock.seasonal.food[3]==10,"knowledge loss removes benefit without erasing observations");
    }
    if(argc==2){
        namespace fs=std::filesystem;const auto root=fs::path(argv[1]);
        auto s=fixture(5);
        for(unsigned i=0;i<2;++i){
            auto folder=root/(i?"b":"a");fs::create_directory(folder);
            lab::FoodWorkEvidence writer((folder/"seed-47").string());
            std::ofstream book(folder/"seed-47.food-stocks.csv");lab::food_stock_header(book);lab::food_stock_snapshot(book,*s);
            observe(*s,(i?winter:autumn)-1,i?10:50);writer.drain();writer.flush();
            lab::food_stock_snapshot(book,*s);book.flush();
        }
    }
    std::cout<<"PASS actual seasonal research, paid elapsed observations, observed refill benefit, loss and checkpoint\n";
 }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
}
