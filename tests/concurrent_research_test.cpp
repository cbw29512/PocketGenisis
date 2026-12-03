#define PG_D1000_RESEARCH_PROBE
#include "../core/discovery_work.hpp"
#include <iostream>
#include <memory>
#include <stdexcept>
using namespace genesis;
using namespace genesis::discovery;
static void check(bool ok,const char* why) {
    if(!ok) throw std::runtime_error(why);
}
static Citizen adult(std::uint64_t id,std::uint16_t x,std::uint16_t y) {
    Citizen c{};
    c.id=id;c.x=x;c.y=y;c.health=100;c.birth_tick=1;c.parent1=1;c.parent2=2;
    c.action=Action::idle;c.personality[0]=c.personality[3]=50;c.lifespan_years=70;
    return c;
}
static void stock(World& w,std::uint16_t x,std::uint16_t y,unsigned wood,unsigned stone,unsigned food) {
    auto& tile=w.tiles[std::size_t(y)*width+x];
    tile.wood=static_cast<std::uint16_t>(wood);
    tile.stone=static_cast<std::uint16_t>(stone);
    tile.food=static_cast<std::uint16_t>(food);
}
static unsigned assigned(const State& s,std::uint64_t id) {
    unsigned n=0;
    for(std::uint32_t i=0;i<s.experiment_count;++i)
        if(s.experiments[i].researcher==id) ++n;
    return n;
}
int main() {
    try {
        // One researcher, two affordable technologies: only one assignment.
        {
            auto w=std::make_unique<World>();
            initialize(*w,7);
            State s{};
            w->tick=20*ticks_per_year;
            w->descendants[0]=adult(3,0,0);
            w->descendant_count=1;
            stock(*w,0,0,40,20,0);
            const auto started=advance(*w,s,probe_cadence);
            check(started.kind==EventKind::started&&started.founder==3,"single researcher did not start");
            check(s.experiment_count==1&&assigned(s,3)==1,"researcher has two experiments");
            const auto wood=local(*w,w->descendants[0]).wood;
            const auto materials=s.material_wood+s.material_stone+s.material_food;
            ++w->tick;
            check(advance(*w,s,probe_cadence).kind==EventKind::none,"second experiment opened");
            check(s.experiment_count==1&&assigned(s,3)==1,"assignment duplicated after another tick");
            check(local(*w,w->descendants[0]).wood==wood,"second experiment debited the same stock");
            check(s.material_wood+s.material_stone+s.material_food==materials,"material ledger grew twice");
            w->tick+=probe_cadence;
            check(advance(*w,s,probe_cadence).kind==EventKind::none,"cadence opened a second experiment");
            check(assigned(s,3)==1&&s.experiment_count==1,"parallel self-assignment");
        }
        // Two experiments pay their own stock once. A shared pile cannot be paid twice.
        {
            auto w=std::make_unique<World>();
            initialize(*w,11);
            State s{};
            w->tick=20*ticks_per_year;
            w->descendants[0]=adult(3,0,0);
            w->descendants[1]=adult(4,1,0);
            w->descendant_count=2;
            stock(*w,0,0,rules[fire].wood,rules[fire].stone,0);
            stock(*w,1,0,rules[fire].wood,rules[fire].stone,0);
            const auto first=w->tiles[0].wood;
            const auto second=w->tiles[1].wood;
            check(advance(*w,s,probe_cadence).kind==EventKind::started,"separate experiments did not start");
            check(s.experiment_count==2,"two experiments were collapsed");
            check(assigned(s,3)==1&&assigned(s,4)==1,"one researcher was copied onto both");
            check(w->tiles[0].wood==first-rules[fire].wood&&w->tiles[1].wood==second-rules[fire].wood,
                  "a tile paid for both experiments");
            check(s.material_wood==2*rules[fire].wood&&s.material_stone==2*rules[fire].stone,
                  "material ledger is not the sum of the two debits");
            const auto paid=s.material_wood;
            ++w->tick;
            advance(*w,s,probe_cadence);
            check(s.material_wood==paid&&w->tiles[0].wood==first-rules[fire].wood,
                  "labor tick debited materials again");
            check(s.experiments[0].work+s.experiments[1].work==2,"labor was credited twice");
        }
        {
            auto w=std::make_unique<World>();
            initialize(*w,13);
            State s{};
            w->tick=20*ticks_per_year;
            w->descendants[0]=adult(3,0,0);
            w->descendants[1]=adult(4,0,0);
            w->descendant_count=2;
            stock(*w,0,0,rules[fire].wood,rules[fire].stone,0);
            check(advance(*w,s,probe_cadence).kind==EventKind::started,"shared stock did not start");
            check(s.experiment_count==1&&s.material_wood==rules[fire].wood&&w->tiles[0].wood==0,
                  "shared stock was consumed twice");
            w->tick+=probe_cadence;
            const auto attempts=s.attempts;
            check(advance(*w,s,probe_cadence).kind==EventKind::none&&s.attempts==attempts,
                  "empty stock started another experiment");
        }
        // Death and interrupted work each release the assignment once.
        {
            auto w=std::make_unique<World>();
            initialize(*w,17);
            State s{};
            w->tick=20*ticks_per_year;
            w->descendants[0]=adult(3,0,0);
            w->descendant_count=1;
            stock(*w,0,0,40,20,0);
            check(advance(*w,s,probe_cadence).kind==EventKind::started,"death fixture did not start");
            s.experiments[0].work=4;s.job.work=4;
            const auto labor=s.abandoned_labor;
            w->descendant_count=0;++w->archive_count;
            const auto dropped=advance(*w,s,probe_cadence);
            check(dropped.kind==EventKind::abandoned&&dropped.founder==3,"death kept the researcher");
            check(s.experiment_count==0&&assigned(s,3)==0,"death left the assignment");
            check(s.abandoned==1&&s.abandoned_labor==labor+4,"death credited the partial labor twice");
            const auto again=s.abandoned_labor;
            check(advance(*w,s,probe_cadence).kind==EventKind::none&&s.abandoned_labor==again,
                  "a second tick abandoned the released experiment");
        }
        {
            auto w=std::make_unique<World>();
            initialize(*w,19);
            State s{};
            w->tick=20*ticks_per_year;
            w->descendants[0]=adult(3,0,0);
            w->descendant_count=1;
            stock(*w,0,0,40,20,0);
            check(advance(*w,s,probe_cadence).kind==EventKind::started,"interrupt fixture did not start");
            ++w->tick;
            advance(*w,s,probe_cadence);
            check(s.experiments[0].work==1,"interrupted researcher did no work");
            stock(*w,0,0,0,0,0);
            w->descendants[0].action=Action::move;
            w->tick=s.experiments[0].last_work_tick+stall_limit;
            const auto dropped=advance(*w,s,probe_cadence);
            check(dropped.kind==EventKind::abandoned&&s.experiment_count==0&&assigned(s,3)==0,
                  "interrupted work kept the assignment");
            check(s.abandoned_labor==1,"interrupt dropped the completed labor");
            w->descendants[0].action=Action::idle;
            check(advance(*w,s,probe_cadence).kind==EventKind::none&&s.experiment_count==0,
                  "released researcher restarted without materials");
        }
        // The same community cannot run one technology twice in a year.
        // Another community still can.
        {
            auto w=std::make_unique<World>();
            initialize(*w,23);
            State s{};
            w->tick=20*ticks_per_year;
            w->descendants[0]=adult(3,0,0);
            w->descendants[1]=adult(4,0,0);
            w->descendant_count=2;
            stock(*w,0,0,rules[fire].wood,rules[fire].stone,0);
            check(advance(*w,s,probe_cadence).kind==EventKind::started,"eligibility fixture did not start");
            check(s.experiment_count==1,"same community started fire twice");
            stock(*w,0,0,rules[fire].wood,rules[fire].stone,0);
            w->tick+=probe_cadence;
            const auto attempts=s.attempts;
            const auto wood=s.material_wood;
            check(advance(*w,s,probe_cadence).kind==EventKind::none&&s.attempts==attempts&&
                  s.material_wood==wood&&s.experiment_count==1,
                  "parallel experiment bypassed the annual technology");
            w->descendants[1].x=2;w->descendants[1].y=0;
            stock(*w,2,0,rules[fire].wood,rules[fire].stone,0);
            check(advance(*w,s,probe_cadence).kind==EventKind::started,"other community was capped");
            check(s.experiment_count==2&&s.attempts==attempts+1,"other community did not get its own experiment");
            bool shared=false;
            for(std::uint32_t i=0;i<s.experiment_count;++i)
                for(std::uint32_t j=i+1;j<s.experiment_count;++j)
                    if(s.experiments[i].community==s.experiments[j].community&&
                       s.experiments[i].tech==s.experiments[j].tech) shared=true;
            check(!shared,"two experiments share a community technology");
            check(s.experiments[0].tech==fire&&s.experiments[1].tech==fire,"communities researched different technologies");
        }
        // Distinct contributors are counted once per community-year, and
        // every same-tick completion sees the same workforce count.
        {
            auto w=std::make_unique<World>();
            initialize(*w,37);
            auto state=std::make_unique<State>();
            auto& s=*state;
            w->tick=20*ticks_per_year;
            for(unsigned i=0;i<4;++i)
                w->descendants[i]=adult(3+i,0,0);
            w->descendant_count=4;
            w->next_citizen_id=7;
            s.community_count=1;
            s.communities[0].id=1;
            s.next_community=2;
            s.holder_count=4;
            const auto prerequisites=static_cast<Mask>(tech_bit(fire)|tech_bit(stone_tools));
            const Tech technologies[3]={shelter,cooking,food_storage};
            s.experiment_count=3;
            for(unsigned i=0;i<4;++i) {
                auto& holder=s.holders[i];
                holder.id=3+i;
                holder.known=prerequisites;
                holder.community=0;
                if(i==3) continue; // Resident without paid research work.
                auto& experiment=s.experiments[i];
                experiment.active=true;
                experiment.tech=static_cast<std::uint8_t>(technologies[i]);
                experiment.last_work_tick=w->tick;
                experiment.researcher=3+i;
                experiment.community=0;
            }
            s.job=s.experiments[0];
            s.attempts=3;
            s.last_opportunity=w->tick;
            s.last_teaching=w->tick;
            for(unsigned tick=0;tick<work_required;++tick) {
                ++w->tick;
                advance(*w,s,probe_cadence);
                if(tick==0)
                    check(s.communities[0].contributors==3,
                          "same-tick workers were not all counted before resolution");
            }
            const auto year=w->tick/normal_cadence+1;
            check(s.experiment_count==0&&s.successes+s.failures==3,
                  "concurrent contributor experiments did not resolve");
            check(s.communities[0].contributors_year==year&&
                  s.communities[0].contributors==3,
                  "community contributor total is not three unique mortals");
            check(s.holders[3].contributed_year==0,
                  "resident without paid research work was counted as a contributor");
            check(records_valid(*w,s),"research state invalid after contributor aggregation");
            for(unsigned i=0;i<3;++i) {
                const auto& holder=s.holders[i];
                check(holder.contributed_year==year,
                      "mortal contribution year was not persisted in holder state");
                const auto tech=technologies[i];
                const auto base=static_cast<probability::BasisPoints>(
                    chance(w->descendants[i],tech,w->tick)*100u);
                const auto winning=probability::annual_research_threshold(
                    {base,annual_research::research_complexity_modifier(0,5),3,true,true});
                check(s.communities[0].annual[tech].attempts==1&&
                      s.communities[0].annual[tech].effective_ppm==
                          annual_research::effective_probability_ppm(winning),
                      "annual probability did not use the unique contributor count");
                mark_contributor(s,s.holders[i],w->tick);
                mark_contributor(s,s.holders[i],w->tick);
            }
            check(s.communities[0].contributors==3,
                  "one mortal was counted twice after repeated research work");
            w->tick+=normal_cadence;
            for(unsigned i=0;i<3;++i) mark_contributor(s,s.holders[i],w->tick);
            check(s.communities[0].contributors_year==w->tick/normal_cadence+1&&
                  s.communities[0].contributors==3,
                  "contributor totals did not roll forward to a new year");
            check(records_valid(*w,s),"research state invalid after contributor-year rollover");
        }
        // A newcomer joining an existing community inherits its annual
        // per-technology limit; a different community may still try the same tech.
        {
            auto w=std::make_unique<World>();
            initialize(*w,31);
            State s{};
            w->tick=20*ticks_per_year;
            w->descendants[0]=adult(3,0,0);
            w->descendants[1]=adult(4,0,0);
            w->descendants[2]=adult(5,2,0);
            w->descendant_count=3;
            w->next_citizen_id=6;
            s.communities[0].id=1;
            s.community_count=1;
            s.next_community=2;
            auto* incumbent=insert_holder(s,3);
            check(incumbent!=nullptr,"incumbent holder allocation");
            incumbent->community=0;
            const auto prior=annual_research::resolve(
                s.communities[0].annual[fire],w->tick/normal_cadence,5,
                {5000,0,1,true,true},999);
            check(prior.outcome==annual_research::Outcome::failed,"prior annual attempt fixture");
            s.attempts=1;
            s.failures=1;
            s.material_wood=rules[fire].wood;
            s.material_stone=rules[fire].stone;
            stock(*w,0,0,rules[fire].wood,rules[fire].stone,0);
            stock(*w,2,0,rules[fire].wood,rules[fire].stone,0);
            const auto same_wood=w->tiles[0].wood;
            const auto same_stone=w->tiles[0].stone;
            const auto separate_wood=w->tiles[2].wood;
            const auto separate_stone=w->tiles[2].stone;
            const auto event=advance(*w,s,probe_cadence);
            check(event.kind==EventKind::started&&event.founder==5,
                  "newcomer bypassed the existing community's annual limit");
            check(s.experiment_count==1&&s.experiments[0].researcher==5&&
                  s.experiments[0].community==1,
                  "the independent community did not retain its own experiment");
            const auto* newcomer=holder_at(s,4);
            check(newcomer&&newcomer->community==0,
                  "newcomer was not assigned to the co-located community");
            check(w->tiles[0].wood==same_wood&&w->tiles[0].stone==same_stone,
                  "blocked newcomer consumed community materials");
            check(w->tiles[2].wood==separate_wood-rules[fire].wood&&
                  w->tiles[2].stone==separate_stone-rules[fire].stone,
                  "independent community did not pay its own materials");
            check(s.attempts==2&&s.failures==1,
                  "annual limit rejection changed research accounting");
            check(records_valid(*w,s),"post-admission research records invalid");
        }
        // Identical seeds reproduce the same assignments, stock, and stream.
        {
            auto run=[&](World& w,State& s) {
                initialize(w,29);
                w.tick=20*ticks_per_year;
                w.descendants[0]=adult(3,0,0);
                w.descendants[1]=adult(4,1,0);
                w.descendant_count=2;
                stock(w,0,0,30,20,0);
                stock(w,1,0,30,20,0);
                for(unsigned i=0;i<40;++i) {++w.tick;advance(w,s,probe_cadence);}
            };
            auto left_w=std::make_unique<World>();
            auto right_w=std::make_unique<World>();
            State left{},right{};
            run(*left_w,left);run(*right_w,right);
            check(left_w->streams[research].state==right_w->streams[research].state,"seed changed the research stream");
            check(left.attempts==right.attempts&&left.successes==right.successes&&
                  left.failures==right.failures&&left.abandoned==right.abandoned,"seed changed the research totals");
            check(left.material_wood==right.material_wood&&left.material_stone==right.material_stone&&
                  left.material_food==right.material_food,"seed changed the material ledger");
            check(left.experiment_count==right.experiment_count,"seed changed the experiment count");
            for(std::uint32_t i=0;i<left.experiment_count;++i) {
                check(left.experiments[i].researcher==right.experiments[i].researcher&&
                      left.experiments[i].tech==right.experiments[i].tech&&
                      left.experiments[i].work==right.experiments[i].work&&
                      left.experiments[i].community==right.experiments[i].community,
                      "seed changed an experiment");
            }
            check(left_w->tiles[0].wood==right_w->tiles[0].wood&&
                  left_w->tiles[1].wood==right_w->tiles[1].wood,"seed changed the remaining stock");
        }
        std::cout<<"PASS concurrent research assignments\n";
        return 0;
    } catch(const std::exception& e) {
        std::cerr<<"FAIL concurrent research: "<<e.what()<<'\n';
        return 1;
    }
}
