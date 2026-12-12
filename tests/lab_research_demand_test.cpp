#define PG_LAB_MVP_WIRING_EXPERIMENT
#define PG_CONFLICT_GATE_FACES 500
#define PG_CONFLICT_ESCALATION_FACES 500
#define PG_CONFLICT_MAX_DAMAGE 100
#include "../tools/lab_full_profile.hpp"
#include "../core/integrated_world.hpp"
#include "../storage/lab_full_checkpoint.hpp"
#include <iostream>
#include <memory>
#include <stdexcept>
#include <vector>
using namespace genesis;
namespace d=discovery;
static void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
struct Evidence {
    std::vector<d::ResearchReceipt> research;
    unsigned surveys{};
    static void research_row(void* ctx,const d::ResearchReceipt& row) noexcept {
        static_cast<Evidence*>(ctx)->research.push_back(row);
    }
    static bool survey_row(void* ctx,const prospecting::Receipt&) noexcept {
        ++static_cast<Evidence*>(ctx)->surveys;return true;
    }
    Evidence(){d::research_sink=research_row;d::research_context=this;
        prospecting::sink=survey_row;prospecting::context=this;}
    ~Evidence(){d::research_sink=nullptr;d::research_context=nullptr;
        prospecting::sink=nullptr;prospecting::context=nullptr;}
};
static std::unique_ptr<integrated::State> fixture(std::uint64_t seed){
    auto s=std::make_unique<integrated::State>();auto& w=s->world;
    initialize(w,seed);w.tick=20*ticks_per_year;
    w.descendant_count=1;w.next_citizen_id=4;
    auto& c=w.descendants[0];c=Citizen{};c.id=3;c.birth_tick=1;c.x=10;c.y=10;
    c.health=100;c.personality.fill(50);c.birth_personality=c.personality;
    auto* holder=d::insert_holder(s->knowledge,c.id);
    check(holder!=nullptr,"actual knowledge holder");holder->community=0;
    s->knowledge.community_count=1;s->knowledge.communities[0].id=1;
    s->knowledge.next_community=2;
    for(auto tech:{d::stone_tools,d::ore_recognition}){
        holder->known=holder->known|d::tech_bit(tech);
        auto* annual=d::reserve_annual(s->knowledge,0,tech);
        check(annual!=nullptr,"retained knowledge");annual->level=annual->historical_max=1;
    }
    s->knowledge.last_opportunity=w.tick-d::normal_cadence+1;
    s->knowledge.last_teaching=w.tick;
    for(auto& tile:w.tiles){tile.wood=0;tile.stone=0;tile.food=0;}
    const auto place=construction::location(c);w.tiles[place].wood=2;w.tiles[place].stone=3;
    s->minerals.deposits[place]={10,terrain_resources::Mineral::clay,0,0};
    return s;
}
int main(){
    try{
        Evidence evidence;
        bool did_research=false,did_survey=false;
        for(unsigned seed=1;seed<=40&&!(did_research&&did_survey);++seed){
            auto s=fixture(seed);auto& w=s->world;auto& c=w.descendants[0];
            const auto tile=construction::location(c);
            const auto options=d::research_options(w,s->knowledge,c,w.tick+1);
            check(options.count==2&&options.topics[d::fire].available&&
                  options.topics[d::stone_tools].available,"actual affordable topics only");
            check(d::new_research_pressure(w,s->knowledge,c,d::normal_cadence,nullptr)==career::scale&&
                  !d::new_research_pressure(w,s->knowledge,c,d::normal_cadence+1,nullptr),
                  "research offer follows actual cadence");
            const auto prior=d::select_topic(options,w,c,w.tick+1);
            check(prior==d::fire||prior==d::stone_tools,"D100 topic choice is real and eligible");
            std::array<career::LocalWorkOffer,9> offers{};
            offers[4]={career::scale,50,100,true};
            offers[8]={career::scale,50,100,true};
            const auto choice=career::choose_local_work(offers,seed,c.id,w.tick+1,
                UINT64_C(0x464f4f4443415245));
            prospecting::Scope geology(w.tick+1);work_accident::Capture work;
            livestock::Work policy{{s->knowledge,s->sites,s->reserve,s->farms,s->home,d::normal_cadence},s->wild,s->animals};
            policy.geology=&s->minerals;
            check(policy(w,c),"actual competing local roles");
            ++w.tick;
            project_labor::Scope projects;
            if(choice==4){
                check(c.action==Action::prospect&&work.pending().work.size()==1&&
                      c.career_time.ticks[career::work_time::index(11)]==1,
                      "selected survey earns only its own actual paid work");
                projects.reserve(w,c.id);
                check(d::advance(w,s->knowledge).kind==d::EventKind::none&&!s->knowledge.attempts&&
                      w.tiles[tile].wood==2&&w.tiles[tile].stone==3,
                      "worker already paid in survey cannot fund a second project");
                did_survey=true;
            }else{
                check(choice==8&&c.action==Action::idle&&work.pending().work.empty()&&
                      !c.career_time.last_tick&&s->minerals.deposits[tile].survey_progress==0,
                      "research reservation has no invented work or discovery");
                auto started=d::advance(w,s->knowledge);
                check(started.kind==d::EventKind::started&&started.founder==c.id&&started.tech==prior&&
                      s->knowledge.attempts==1&&s->knowledge.experiment_count==1&&
                      w.tiles[tile].wood==2-d::rules[prior].wood&&w.tiles[tile].stone==3-d::rules[prior].stone,
                      "actual admission rechecks and pays the selected topic");
                const auto wood=w.tiles[tile].wood,stone=w.tiles[tile].stone;
                for(unsigned step=0;step<d::work_required;++step){
                    ++w.tick;c.action=Action::idle;
                    project_labor::Scope next_project;work_accident::Capture next_work;
                    (void)d::advance(w,s->knowledge);
                    check(next_work.pending().work.size()==1&&next_work.pending().work[0].role==3,
                          "each actual subsequent paid research action");
                    if(step==9){
                        const auto bytes=storage::lab_research_state::encode(w,s->knowledge,d::normal_cadence);
                        auto recovered=storage::lab_research_state::decode(bytes,w,d::normal_cadence);
                        check(storage::lab_research_state::encode(w,recovered->knowledge,d::normal_cadence)==bytes&&
                              recovered->knowledge.experiments[0].work==10,"actual paid research checkpoint roundtrip");
                        s->knowledge=std::move(recovered->knowledge);
                    }
                }
                check(s->knowledge.attempts==1&&!s->knowledge.experiment_count&&
                      c.career_time.ticks[career::work_time::index(3)]==d::work_required&&
                      w.tiles[tile].wood==wood&&w.tiles[tile].stone==stone&&
                      evidence.research.back().drawn&&evidence.research.back().admitted&&
                      evidence.research.back().roll<1000&&evidence.research.back().work==d::work_required,
                      "actual paid experiment completes one existing D1000 resolution without double cost");
                did_research=true;
            }
        }
        check(did_research&&did_survey,"both actual roles selectable");
        {
            auto s=fixture(47);auto& w=s->world;auto& c=w.descendants[0];auto& k=s->knowledge;
            auto& newcomer=w.descendants[1];newcomer=Citizen{};newcomer.id=4;newcomer.birth_tick=1;
            newcomer.x=c.x;newcomer.y=c.y;newcomer.health=100;newcomer.personality.fill(50);
            newcomer.birth_personality=newcomer.personality;w.descendant_count=2;w.next_citizen_id=5;
            for(auto tech:{d::fire,d::stone_tools}){
                auto* a=d::reserve_annual(k,0,tech);check(a!=nullptr,"annual slot");
                a->checked=true;a->last_year=(w.tick+1)/d::normal_cadence;
            }
            check(!d::new_research_pressure(w,k,newcomer,d::normal_cadence,nullptr),
                  "newcomer does not advertise already used annual community topics");
            auto& stock=w.tiles[construction::location(c)];
            stock.wood=stock.stone=0;
            check(!d::new_research_pressure(w,k,c,d::normal_cadence,nullptr),"unfunded tech is not a job");
        }
        std::cout<<"PASS actual shared research work demand, D100 topic choice, paid D1000 completion and annual constraints\n";
    }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
}
