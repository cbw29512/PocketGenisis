#include "../tools/lab_full_profile.hpp"
#include "../storage/lab_economy_component.hpp"
#include "../storage/lab_citizen_fields.hpp"
#include "../tools/lab_spectrum_evidence.hpp"
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
#include "../core/military_labor.hpp"
#include "../core/military_recruitment.hpp"
#include "../core/military_authority.hpp"
#include "../core/military_protective_prototype.hpp"
#include "../core/military_manufacturing_scheduler.hpp"
#include "../core/military_equipment_custody.hpp"
#include "../core/military_service_runtime.hpp"
#include "../core/military_merit_review.hpp"
#include "../core/military_exit_review.hpp"
#include "../core/military_command.hpp"
#include "../core/military_logistics.hpp"
#include "../core/military_service_scheduler.hpp"
#include "../core/military_campaign_scheduler.hpp"
#include "../tools/lab_personality_parenthood_audit.hpp"
#include "../tools/lab_military_compaction.hpp"
#include "../tools/lab_military_individual_history.hpp"
#include <sstream>
#endif
#include <iostream>
#include <memory>
#include <stdexcept>
using namespace genesis;
namespace c=genesis::storage::lab_economy;
static void check(bool ok,const char* why){
    if(!ok)throw std::runtime_error(why);
}
template<class F>static void rejects(F f,const char* why){
    try{f();}catch(const std::exception&){return;}
    throw std::runtime_error(why);
}
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
static void check_equipment_stock(){
    namespace equipment=military::equipment;
    auto state=std::make_unique<integrated::State>();
    auto& w=state->world;
    w.tick=20*ticks_per_year;w.descendant_count=1;w.next_citizen_id=4;
    auto& worker=w.descendants[0];
    worker.id=3;worker.birth_tick=1;worker.health=100;worker.x=2;worker.y=1;
    worker.personality.fill(50);
    w.surface_rules=physical_surface_rules_id;
    w.tiles[width+2].surface=Surface::land;
    const founder_policy::Sanctuary eden{0,0,1,1};
    auto& stock=state->military_stock;
    project_labor::Scope labor;
    work_accident::Capture exposures;
    check(equipment::valid(stock,w.tick,w.next_citizen_id),"empty equipment stock");
    unsigned calls=0;
    check(!equipment::complete(stock,w,1,worker,equipment::Kind::protective,10,&eden,
          [&]() noexcept {++calls;return false;})&&calls==1&&!stock.produced&&
          !worker.career_time.last_tick&&exposures.pending().work.empty(),
          "failed input transaction cannot mint stock or charge labor");
    // Controlled input callback only; real material provenance and local
    // authorization must be wired before canonical production can start.
    check(equipment::complete(stock,w,1,worker,equipment::Kind::protective,10,&eden,
          [&]() noexcept {++calls;return true;})&&stock.count==1&&stock.produced==1&&
          equipment::find(stock,1)&&equipment::valid(stock,w.tick,w.next_citizen_id)&&
          worker.career_time.last_tick==w.tick&&
          worker.career_time.ticks[career::work_time::index(10)]==1&&
          exposures.pending().work.size()==1&&
          project_labor::blocked(w,worker.id),
          "finished custody consumes one actual shared paid action");
    worker.action=Action::idle;
    check(!equipment::complete(stock,w,1,worker,equipment::Kind::primitive,10,&eden,
          [&]() noexcept {++calls;return true;})&&calls==2&&stock.count==1,
          "same-tick second production refused even if action reset");
    ++w.tick;
    check(!equipment::complete(stock,w,1,worker,equipment::Kind::primitive,0,&eden,
          [&]() noexcept {++calls;return true;})&&calls==2,
          "invalid condition rejected before producer");
    storage::Writer out;c::fields(out,*state);
    auto saved=std::make_unique<c::Snapshot>();
    storage::Reader in{out.bytes,0,out.bytes.size()};c::fields(in,*saved);
    check(in.pos==out.bytes.size()&&saved->military_stock.produced==1&&
          equipment::find(saved->military_stock,1)&&
          equipment::valid(saved->military_stock,w.tick,w.next_citizen_id),
          "finished equipment fields round-trip");
    saved->military_stock.assets[0].condition=11;
    check(!equipment::valid(saved->military_stock,w.tick,w.next_citizen_id),
          "forged condition refused");
    saved->military_stock.assets[0].condition=10;
    saved->military_stock.produced=2;
    check(!equipment::valid(saved->military_stock,w.tick,w.next_citizen_id),
          "unreconciled stock refused");
    // Test the canonical closure on a separately valid founded world
    // below, rather than rely on this deliberately partial fixture.
}
static void check_council_jurisdiction(){
    std::unique_ptr<integrated::State> effect_fixture;
    auto state=std::make_unique<integrated::State>();
    auto& w=state->world;auto& sites=state->sites;auto& farms=state->farms;
    w.tick=20*ticks_per_year;w.descendant_count=5;w.next_citizen_id=8;
    w.surface_rules=physical_surface_rules_id;
    for(unsigned i=0;i<5;++i){
        auto& worker=w.descendants[i];
        worker.id=3+i;worker.birth_tick=1;worker.x=2+i;worker.y=1;
        worker.health=100;worker.personality.fill(50);
        auto* holder=discovery::insert_holder(state->knowledge,worker.id);
        check(holder!=nullptr,"council member holder");holder->community=0;
    }
    state->knowledge.community_count=1;state->knowledge.communities[0].id=7;
    auto* tech=discovery::reserve_annual(state->knowledge,0,discovery::food_storage);
    check(tech!=nullptr,"store knowledge");tech->level=1;tech->historical_max=1;
    auto place=[&](unsigned slot,unsigned tile,std::uint64_t id){
        auto& s=sites.sites[slot];s.stage=construction::Stage::complete;
        s.tile=tile;s.started=id;s.finished=id+1;w.tiles[tile].surface=Surface::land;
    };
    place(construction::store,width+2,1);
    place(construction::field_slot(0),width+3,3);
    place(construction::field_slot(1),width+40,5);
    farms.storekeeper.manager=3;farms.roles[0].manager=4;farms.roles[1].manager=5;
    w.descendants[1].farming_lessons=7;w.descendants[2].farming_lessons=7;
    w.descendants[2].x=40;
    check(food_council::reconcile(w,state->knowledge,sites,farms,nullptr)&&
          farms.council.chair==3&&farms.council.store==1&&farms.council.fields==1,
          "authority limited to actual nearby staffed field");
    const auto retained=farms.council;
    check(!food_council::transition(farms.council,{retained.chair,retained.store,0},w.tick)&&
          farms.council.fields==retained.fields&&farms.council.chair==retained.chair&&
          farms.council.formed==retained.formed&&farms.council.ended==retained.ended,
          "invalid same-chair transition is atomic");
    check(!food_council::transition(farms.council,{2,retained.store,retained.fields},w.tick)&&
          farms.council.chair==retained.chair&&farms.council.since==retained.since&&
          farms.council.formed==retained.formed&&farms.council.ended==retained.ended,
          "invalid successor leaves original authority unchanged");
    check(!food_council::record(farms.council,w.tick,5,1,agriculture::Task::harvest),
          "remote field not governed");
    check(food_council::record(farms.council,w.tick,4,0,agriculture::Task::harvest)&&
          farms.council.last_store==1,"actual local authority receipt");
    ++w.tick;
    place(construction::store_slot(1),width+41,7);
    farms.extra_storekeepers[0].manager=6;w.descendants[3].x=41;
    check(food_council::reconcile(w,state->knowledge,sites,farms,nullptr)&&
          farms.council.fields==1&&farms.extra_councils[0].chair==6&&
          farms.extra_councils[0].store==7&&farms.extra_councils[0].fields==2,
          "two simultaneous independent local councils");
    check(food_council::record(farms.council,w.tick,4,0,agriculture::Task::harvest)&&
          food_council::record(farms.extra_councils[0],w.tick,5,1,agriculture::Task::harvest)&&
          !food_council::record(farms.extra_councils[0],w.tick,5,1,agriculture::Task::harvest),
          "independent service budgets, one action per local council");
    auto& second=farms.extra_councils[0];
    second.fields=3;
    check(!food_council::valid_all(farms,w.tick),"overlapping field authority rejected");
    second.fields=2;
    std::array<food_council::State,construction::store_count> invalid{};
    for(unsigned i=0;i<invalid.size();++i)invalid[i]=food_council::at(farms,i);
    invalid[1].chair=invalid[0].chair;
    check(!food_council::valid_authorities(w.tick,[&](unsigned i) noexcept -> const food_council::State& {
        return invalid[i];}),"staged duplicate offices rejected");
    const auto bilateral=food_council::trade_authority(w,state->knowledge,sites,farms,0,1,nullptr);
    check(bilateral.source==1&&bilateral.destination==7&&bilateral.source_chair==3&&
          bilateral.destination_chair==6&&
          !food_council::trade_authority(w,state->knowledge,sites,farms,0,0,nullptr).source,
          "two independent standing trade authorities");
    // Separate remote settlements were verified above. For an adjacent
    // fixture, move the second store and its field into a real border
    // arrangement. The equidistant first field belongs to the first store.
    place(construction::store_slot(1),width+4,7);
    place(construction::field_slot(1),width+5,5);
    w.descendants[2].x=5;w.descendants[3].x=4;
    check(food_council::reconcile(w,state->knowledge,sites,farms,nullptr)&&
          farms.council.fields==1&&second.fields==2,"adjacent independent councils");
    const auto source=width+3,destination=width+4;
    w.tiles[source].food=50;w.tiles[source].water=4;
    w.tiles[width+2].food=80;
    w.tiles[3].food=80;w.tiles[2*width+3].food=80;
    w.tiles[destination].food=20;w.tiles[destination].water=50;
    food_barter::State market{};
    const auto offer=food_barter::plan(w,state->knowledge,sites,w.descendants[1],
        construction::field_slot(0),4,6,nullptr,construction::store_slot(1),
        food_council::trade_authority(w,state->knowledge,sites,farms,0,1,nullptr));
    check(offer.units==4&&offer.authority.source==1&&offer.authority.destination==7,
          "actual adjacent stock and both current chair terms authorize exchange");
    check(food_barter::exchange(w,market,source,offer)==4&&
          w.tiles[source].food==46&&w.tiles[source].water==8&&
          w.tiles[destination].food==24&&w.tiles[destination].water==46&&
          market.negotiated==1&&market.negotiated_units==4&&
          market.relations[food_barter::pair_index(0,1)].exchanges==1&&
          market.relations[food_barter::pair_index(0,1)].second==7&&food_barter::valid(market,w.tick)&&
          !food_barter::exchange(w,market,source,offer),
          "one conserved exchange with actual bilateral receipt");
    farms.market=market;
    check(food_council::active_compact(w,state->knowledge,sites,farms,0,1,nullptr),
          "real accepted reciprocal compact active under both chair terms");
    const auto census=polity::census(w,sites,farms,state->residences);
    check(census[0].id==3&&census[1].id==4&&census[2].id==5&&census[3].id==6&&
          !census[4].id,"bounded census includes only actual affiliated people");
    // Membership uses existing staffed workplaces and residence claims.
    check(polity::membership(w,sites,farms,state->residences,w.descendants[0]).polity==1&&
          polity::membership(w,sites,farms,state->residences,w.descendants[2]).polity==7&&
          polity::authorizes(w,sites,farms,state->residences,w.descendants[3],7)&&
          !polity::authorizes(w,sites,farms,state->residences,w.descendants[3],1),
          "exclusive membership and local authority");
    // Recruitment preflight uses a real housing admission, current
    // staffed council and explicit test-only thresholds. No enlistment.
    // A shelter completed at tick 12 would already be ruined by year
    // twenty. The fixture needs a recently completed, serviceable hut.
    place(construction::hut,width+6,w.tick-100);
    auto& recruit=w.descendants[4];
    recruit.combat_inclination=90;recruit.strength=90;
    check(infrastructure::sync_shelters(state->shelter_conditions,sites,w.tick),
          "recruit shelter condition initialized");
    check(state->shelter_conditions[construction::hut].remaining==
              infrastructure::maximum_condition,
          "recent shelter has actual usable fabric");
    check(housing::admit(w,sites,state->shelter_conditions,state->residences,
                         construction::hut,recruit),"actual recruit residence");
    const founder_policy::Sanctuary eden{0,0,1,1};
    const military::recruitment::Policy policy{1,1,1};
    const auto candidate=military::recruitment::strongest(w,state->knowledge,sites,farms,
        state->residences,1,policy,&eden);
    check(candidate.actor==7&&candidate.organization==7&&candidate.chair==6&&
          !candidate.ration_ready&&military::service::runtime_admitted(recruit.military_service)&&
          recruit.military_service.status==military::service::Status::never,
          "actual affiliated resident assessed without creating service or rations");
    const auto assess=[&]() noexcept {
        return military::recruitment::assess(w,state->knowledge,sites,farms,
            state->residences,recruit,1,policy,&eden);
    };
    recruit.combat_inclination=0;
    check(!assess().actor,"strength does not substitute for inclination");
    recruit.combat_inclination=90;
    check(!military::recruitment::strongest(w,state->knowledge,sites,farms,
              state->residences,1,{1,0,1},&eden).actor,
          "no implicit default recruitment threshold");
    check(!military::recruitment::assess(w,state->knowledge,sites,farms,
              state->residences,recruit,0,policy,&eden).actor,
          "unrelated authority cannot recruit resident");
    const auto birth=recruit.birth_tick;recruit.birth_tick=w.tick;
    check(!assess().actor,"minor cannot enter the candidate pool");recruit.birth_tick=birth;
    {
        project_labor::Scope scope;scope.reserve(w,recruit.id);
        check(!assess().actor,"reserved civilian time cannot be recruited");
    }
    const auto retained_second=second;
    const auto manager=farms.roles[1].manager;farms.roles[1].manager=0;
    check(!assess().actor,"stale chair without actual staffed jurisdiction refused");
    farms.roles[1].manager=manager;
    // Actual authority decision uses the existing second council. A
    // controlled seeded threshold tests approval without setting a
    // production recruitment frequency or forcing a winning face.
    namespace mandate=military::mandate;
    auto& leader=w.descendants[3];
    check(!mandate::authorized(w,state->knowledge,sites,farms,state->residences,leader,1,&eden)&&
          !mandate::decide(w,state->knowledge,sites,farms,state->residences,leader,0,500,&eden)&&
          !mandate::decide(w,state->knowledge,sites,farms,state->residences,leader,1,1000,&eden),
          "no implied military authority or certain vote");
    // Select a seed with an approving decision for this real term.
    const auto previous_seed=w.seed;
    unsigned winning=500;
    for(std::uint64_t seed=1;seed<10000;++seed){
        if(mandate::draw(seed,second.store,second.chair,second.since,second.formed)<winning&&
           mandate::draw(seed,farms.council.store,farms.council.chair,
                         farms.council.since,farms.council.formed)>0){
            w.seed=seed;break;
        }
    }
    {
        auto scheduled=std::make_unique<integrated::State>(*state);
        const mandate::Policy config{1,winning};
        const auto run=[&](const mandate::Policy* p) noexcept {
            return mandate::schedule(scheduled->world,scheduled->knowledge,scheduled->sites,
                scheduled->farms,scheduled->residences,p,&eden);
        };
        check(!run(nullptr)&&!scheduled->military_stock.produced&&run(&config)==2&&
              !run(&config)&&mandate::authorized(scheduled->world,scheduled->knowledge,
                  scheduled->sites,scheduled->farms,scheduled->residences,
                  scheduled->world.descendants[3],1,&eden),
              "actual councils decide once without preexisting equipment");
    }
    check(mandate::decide(w,state->knowledge,sites,farms,state->residences,leader,1,winning,&eden)&&
          mandate::authorized(w,state->knowledge,sites,farms,state->residences,leader,1,&eden)&&
          !mandate::decide(w,state->knowledge,sites,farms,state->residences,leader,1,winning,&eden),
          "recorded voluntary institutional decision only once per term");
    {
        namespace individual=genesis::lab::military_individual;
        auto next=std::make_unique<integrated::State>(*state);
        std::ostringstream journal;
        individual::Recorder evidence(journal,*state);
        ++next->world.tick;
        auto& actor=next->world.descendants[4];
        check(military::service::enlist(actor.military_service,actor.id,actor.birth_tick,
            next->world.tick,7,0,[]() noexcept{return true;}),"controlled individual service fixture");
        // Evidence must not assume that service equipment was produced locally.
        // This controlled book exercises observation, not canonical admission.
        check(!next->military_stock.produced,"individual evidence without local production");
        evidence.step(*next);evidence.finish(*next);
        individual::Proof proof{individual::capture(*state),0};
        std::istringstream in(journal.str());
        individual::read_segment(in,w.tick,next->world.tick,w.seed,next->world.next_citizen_id,
            proof,[](std::uint64_t)->const DeathRecord*{return nullptr;});
        check(proof.matches(*next)&&!proof.deaths&&proof.current.living.count(actor.id),
              "individual service and mandate evidence reconstructs exact current books");
        auto altered=journal.str();
        const auto record=altered.find(",service,");
        check(record!=std::string::npos,"individual military journal records real service change");
        altered[altered.size()-3]=altered[altered.size()-3]=='0'?'1':'0';
        rejects([&]{
            individual::Proof bad{individual::capture(*state),0};
            std::istringstream stream(altered);
            individual::read_segment(stream,w.tick,next->world.tick,w.seed,next->world.next_citizen_id,
                bad,[](std::uint64_t)->const DeathRecord*{return nullptr;});
        },"forged individual military boundary rejected");
    }
    {
        namespace eq=military::equipment;
        auto prototype=std::make_unique<integrated::State>(*state);
        auto& pw=prototype->world;
        auto& worker=pw.descendants[4];
        auto& inputs=prototype->wild.raw_hides;
        auto& stock=prototype->military_stock;
        const unsigned tile=unsigned(worker.y)*width+worker.x;
        // Controlled abstract inventory, not historical cost or durability.
        const production_trial::LossTable fixture_loss{{0,0,2,3,4,5,6,7,9,10}};
        check(production_trial::valid(fixture_loss)&&
              production_trial::lost(10,0)==0&&production_trial::lost(10,5)==5&&
              production_trial::lost(10,10)==10,"controlled D10 loss policy endpoints");
        eq::ProtectivePolicy fixture{2,2,10,5000,0,fixture_loss};
        // Choose controlled test thresholds from an interior seeded face;
        // these are not defaults or proposed balance coefficients.
        auto roll=production_trial::draw(pw.seed,pw.tick,worker.id,7);
        while(!roll||roll==999||
              production_trial::draw_loss(pw.seed,pw.tick,worker.id,7)!=1){
            ++pw.tick;roll=production_trial::draw(pw.seed,pw.tick,worker.id,7);
        }
        fixture.baseline=static_cast<probability::BasisPoints>(10*(roll+1));
        inputs.produced=inputs.converted=inputs.water_used=inputs.stone_used=inputs.work_used=2;
        inputs.prepared[0]={static_cast<std::uint16_t>(tile),2};inputs.prepared_count=1;
        inputs.bindings.produced=2;inputs.bindings.count=1;
        inputs.bindings.lots[0]={static_cast<std::uint16_t>(tile),2};
        inputs.tools.crafted=1;
        inputs.tools.remaining[tile]=construction::tools::durability;
        auto produce=[&](unsigned office,const eq::ProtectivePolicy& policy) noexcept {
            return eq::protective_prototype(stock,inputs,pw,prototype->knowledge,
                prototype->sites,prototype->farms,prototype->residences,worker,office,&eden,policy);
        };
        {
            project_labor::Scope scope;
            work_accident::Capture exposure;
            check(hides::valid(inputs,pw.tick)&&!produce(1,fixture)&&!stock.produced,
                  "absent retained knowledge refuses production");
        }
        for(auto tech:{discovery::stone_tools,discovery::hide_processing,
                       discovery::cordage,discovery::sewing}){
            auto* record=discovery::reserve_annual(prototype->knowledge,0,tech);
            check(record!=nullptr,"controlled prerequisite record");
            record->level=record->historical_max=1;
        }
        {
            project_labor::Scope scope;
            work_accident::Capture exposure;
            check(!produce(0,fixture)&&!produce(1,{3,2,10,5000,0,fixture_loss})&&
                  !stock.produced&&!worker.career_time.last_tick&&inputs.prepared[0].units==2,
                  "wrong jurisdiction or insufficient material cannot spend labor or stock");
            auto failure=fixture;
            failure.baseline=static_cast<probability::BasisPoints>(10*roll);
            check(produce(1,failure)&&!stock.count&&!stock.produced&&
                  inputs.protective_attempts==1&&!inputs.protective_assemblies&&
                  inputs.prepared[0].units==2&&inputs.bindings.lots[0].units==2&&
                  inputs.tools.used==1&&hides::valid(inputs,pw.tick)&&
                  stock.last_protective.loss_roll==1&&
                  stock.protective_trials.failures_by_face[0]==1&&
                  !inputs.protective_hide_scrap&&!inputs.protective_binding_scrap&&
                  eq::reconciles_protective(stock,inputs)&&
                  stock.protective_trials.effective_ppm==std::uint64_t(roll)*1000&&
                  !production_trial::succeeded(stock.last_protective)&&
                  production_trial::replay(stock.last_protective,pw.seed)&&
                  worker.career_time.last_tick==pw.tick&&exposure.pending().work.size()==1,
                  "failed statistical attempt charges time and tool wear without minting inventory");
            worker.action=Action::idle;
            check(!produce(1,fixture)&&inputs.protective_attempts==1,
                  "failed attempt cannot be rerolled in same tick");
        }
        struct ProtectiveCapture {
            clothing::runtime::Sink prior{clothing::runtime::sink};
            void* context{clothing::runtime::context};
            unsigned count{};clothing::runtime::Receipt row{};
            static void collect(void* self,const clothing::runtime::Receipt& receipt) noexcept {
                auto& x=*static_cast<ProtectiveCapture*>(self);
                ++x.count;x.row=receipt;
            }
            ProtectiveCapture(){clothing::runtime::sink=collect;clothing::runtime::context=this;}
            ~ProtectiveCapture(){clothing::runtime::sink=prior;clothing::runtime::context=context;}
        } captured;
        const auto prior_exposure=stock.protective_trials.effective_ppm;
        do{++pw.tick;roll=production_trial::draw(pw.seed,pw.tick,worker.id,7);}while(roll==999);
        fixture.baseline=static_cast<probability::BasisPoints>(10*(roll+1));
        {
            project_labor::Scope scope;
            work_accident::Capture exposure;
            check(produce(1,fixture)&&stock.count==1&&stock.produced==1&&
                  stock.assets[0].organization==7&&inputs.protective_assemblies==1&&
                  inputs.protective_attempts==2&&inputs.tools.used==2&&
                  inputs.protective_hide==2&&inputs.protective_binding==2&&
                  !inputs.prepared_count&&!inputs.bindings.count&&!inputs.garments_made&&
                  hides::valid(inputs,pw.tick)&&worker.career_time.last_tick==pw.tick&&
                  eq::reconciles_protective(stock,inputs)&&
                  stock.protective_trials.attempts==2&&stock.protective_trials.successes==1&&
                  stock.protective_trials.effective_ppm==prior_exposure+std::uint64_t(roll+1)*1000&&
                  production_trial::succeeded(stock.last_protective)&&
                  production_trial::replay(stock.last_protective,pw.seed)&&
                  exposure.pending().work.size()==1,
                  "one authorized controlled assembly conserves actual material and paid labor");
            check(!produce(1,fixture)&&stock.count==1,"no duplicated equipment");
            {
                // Mixed stock is a controlled fixture, not qualified
                // primitive production. Protective evidence remains exact.
                auto mixed=stock;
                mixed.assets[mixed.count++]={2,7,worker.id,pw.tick,
                    static_cast<std::uint16_t>(tile),2,2,eq::Kind::primitive};
                ++mixed.produced;
                check(eq::reconciles_protective_subset(mixed,inputs)&&
                      !eq::reconciles_protective(mixed,inputs),
                      "independent protective proof cannot authorize primitive production");
                mixed.assets[1].kind=eq::Kind::protective;
                check(!eq::reconciles_protective_subset(mixed,inputs),
                      "unproved protective asset rejected in mixed stock");
            }
            check(captured.count==1&&captured.row.protective&&
                  captured.row.actor==worker.id&&captured.row.made==0&&
                  captured.row.production.asset==1&&
                  captured.row.tool_after==inputs.tools.remaining[tile]&&
                  captured.row.production.paid_after==
                    worker.career_time.ticks[career::work_time::index(10)],
                  "protective assembly emits one shared tool receipt, not a garment");
            auto forged=stock.last_protective;forged.roll=(forged.roll+1)%1000;
            check(!production_trial::replay(forged,pw.seed),"forged manufacturing roll rejected");
            storage::Writer out;c::fields(out,*prototype);
            auto saved=std::make_unique<c::Snapshot>();
            storage::Reader in{out.bytes,0,out.bytes.size()};c::fields(in,*saved);
            check(in.pos==out.bytes.size()&&
                  eq::reconciles_protective(saved->military_stock,inputs)&&
                  saved->military_stock.protective_trials.effective_ppm==
                      stock.protective_trials.effective_ppm,
                  "statistical production exposure round-trips");
            const auto& history=saved->military_stock.protective_history;
            check(history.size()==2&&!history[0].asset&&history[1].asset==1&&
                  history[0].paid_after==history[1].paid_before&&
                  history[0].tool_after==history[1].tool_before&&
                  eq::replay_production(saved->military_stock,pw.seed),
                  "every paid manufacturing attempt round-trips with actual work and asset");
            {
                // The old failed attempt can retire; the successful live
                // asset's receipt and newest tick must remain available.
                namespace history=genesis::lab::military_history;
                const auto prefix=history::write(nullptr,*prototype);
                std::ostringstream journal;
                journal<<"tick,kind,event,index,hash,payload\n";
                const history::Prefix empty{};
                for(unsigned i=0;i<history::kinds;++i)
                    journal<<0<<','<<history::names[i]<<",boundary,0,"<<empty[i].hash<<",\n";
                (void)history::write(&journal,*prototype);
                auto compacted=std::make_unique<integrated::State>(*prototype);
                check(history::compact_production(*compacted,prefix)==1&&
                      compacted->military_stock.protective_history.size()==1&&
                      compacted->military_stock.protective_history.front().asset==1&&
                      eq::reconciles_protective(compacted->military_stock,compacted->wild.raw_hides)&&
                      history::equal(history::write(nullptr,*compacted),prefix)&&
                      !history::compact_production(*compacted,prefix),
                      "retire only closed manufacturing prefix without losing live provenance");
                history::ProductionProof proof{1,pw.seed,pw.next_citizen_id,{}};
                std::istringstream input(journal.str());
                check(history::equal(history::read_segment(input,0,pw.tick,empty,&proof),prefix)&&
                      military::production::matches(proof.prefix,compacted->military_stock.protective_archived),
                      "actual archived bytes reconstruct compacted manufacturing totals");
                storage::Writer compact_out;c::fields(compact_out,*compacted);
                auto compact_saved=std::make_unique<c::Snapshot>();
                storage::Reader compact_in{compact_out.bytes,0,compact_out.bytes.size()};
                c::fields(compact_in,*compact_saved);
                check(compact_in.pos==compact_out.bytes.size()&&
                      military::production::matches(compact_saved->military_stock.protective_archived,proof.prefix)&&
                      eq::reconciles_protective(compact_saved->military_stock,compacted->wild.raw_hides),
                      "compacted manufacturing prefix survives checkpoint codec");
            }
            {
                // Controlled proposal archive fixture. No deployment or
                // ceasefire is fabricated. Absolute IDs and latest survive.
                namespace mh=genesis::lab::military_history;
                namespace st=military::strategic;
                auto state=std::make_unique<integrated::State>(*prototype);
                auto& book=state->strategic_decisions;
                st::Decision proposal{pw.tick-1,1,1,2,worker.id,1,1,1,0,{1,1,0,1,1},{}};
                proposal.roll=static_cast<std::uint16_t>(st::draw(pw.seed,proposal));
                book.history.push_back({1,proposal});book.latest[1]=proposal;book.decisions=1;
                const auto prefix=mh::write(nullptr,*state);
                std::ostringstream journal;
                journal<<"tick,kind,event,index,hash,payload\n";
                const mh::Prefix empty{};
                for(unsigned i=0;i<mh::kinds;++i)
                    journal<<0<<','<<mh::names[i]<<",boundary,0,"<<empty[i].hash<<",\n";
                (void)mh::write(&journal,*state);
                check(mh::compact_proposals(*state,prefix)==1&&book.history.empty()&&
                      book.decisions==1&&book.retired==1&&st::same(book.latest[1],proposal)&&
                      !st::entry(book,1)&&mh::equal(mh::write(nullptr,*state),prefix),
                      "closed strategic proposal retires without losing latest decision or lifetime ID");
                mh::ProposalProof proof{};proof.target=1;proof.seed=pw.seed;
                proof.next_id=pw.next_citizen_id;
                std::istringstream input(journal.str());
                check(mh::equal(mh::read_segment(input,0,pw.tick,empty,nullptr,&proof),prefix)&&
                      proof.matches(book),"durable proposals reconstruct latest decision cache");
                storage::Writer encoded;c::fields(encoded,*state);
                auto decoded=std::make_unique<c::Snapshot>();
                storage::Reader reader{encoded.bytes,0,encoded.bytes.size()};c::fields(reader,*decoded);
                check(reader.pos==encoded.bytes.size()&&proof.matches(decoded->strategic_decisions),
                      "retired strategic cursor survives checkpoint codec");
                ++decoded->strategic_decisions.retired_hash;
                check(!proof.matches(decoded->strategic_decisions),"forged archived proposal cursor rejected");
            }
            auto missing=saved->military_stock;missing.protective_history.erase(missing.protective_history.begin());
            check(!eq::reconciles_protective(missing,inputs),
                  "missing failed manufacturing evidence rejected");
            auto changed=saved->military_stock;++changed.protective_history.front().after_a;
            check(!eq::reconciles_protective(changed,inputs),
                  "manufacturing receipt cannot conceal a material debit");
            auto wrong=saved->military_stock;++wrong.assets[0].initial_condition;
            check(!eq::reconciles_protective(wrong,inputs),
                  "manufactured asset must match recorded initial condition");
            auto wrong_roll=saved->military_stock;
            wrong_roll.protective_history.front().trial.loss_roll=2;
            check(!eq::replay_production(wrong_roll,pw.seed),
                  "older failure roll must replay, not only latest trial");
            ++saved->military_stock.protective_trials.attempts;
            check(!eq::reconciles_protective(saved->military_stock,inputs),
                  "unmatched paid attempts rejected by cross-owner reconciliation");
            auto forged_loss=stock.last_protective;forged_loss.loss_roll=1;
            check(!production_trial::replay(forged_loss,pw.seed),"success cannot claim a loss draw");
            auto impossible=stock.protective_trials;impossible.effective_ppm=0;
            check(!production_trial::valid(impossible),"impossible statistical exposure refused");
            // Controlled active service fixture; actual enlistment consent
            // and primitive equipment qualification remain separate gates.
            ++pw.tick;worker.action=Action::idle;
            check(military::service::enlist(worker.military_service,worker.id,
                  worker.birth_tick,pw.tick,7,worker.career_time.occupation,
                  []() noexcept{return true;}),"controlled service record");
            const auto original_x=worker.x;
            ++worker.x;
            check(!eq::issue(stock,pw,prototype->knowledge,prototype->sites,
                  prototype->farms,prototype->residences,worker,1,1,&eden),
                  "equipment cannot teleport to the holder");
            worker.x=original_x;
            check(!eq::issue(stock,pw,prototype->knowledge,prototype->sites,
                  prototype->farms,prototype->residences,worker,0,1,&eden)&&
                  eq::issue(stock,pw,prototype->knowledge,prototype->sites,
                  prototype->farms,prototype->residences,worker,1,1,&eden)&&
                  eq::valid_custody(stock,pw)&&stock.assets[0].holder==worker.id&&
                  !eq::issue(stock,pw,prototype->knowledge,prototype->sites,
                  prototype->farms,prototype->residences,worker,1,1,&eden),
                  "actual local exclusive issue under current authority");
            storage::Writer custody_out;c::fields(custody_out,*prototype);
            auto custody_saved=std::make_unique<c::Snapshot>();
            storage::Reader custody_in{custody_out.bytes,0,custody_out.bytes.size()};
            c::fields(custody_in,*custody_saved);
            check(custody_in.pos==custody_out.bytes.size()&&
                  eq::valid_custody(custody_saved->military_stock,pw)&&
                  custody_saved->military_stock.assets[0].holder==worker.id,
                  "assigned physical custody survives codec");
            custody_saved->military_stock.assets[0].holder=999999;
            check(!eq::valid_custody(custody_saved->military_stock,pw),
                  "unknown custodian refused");
            ++pw.tick;++worker.x;
            pw.tiles[unsigned(worker.y)*width+worker.x].surface=Surface::land;
            check(eq::demobilize(stock,pw,worker,&eden)&&
                  worker.military_service.status==military::service::Status::demobilized&&
                  !stock.assets[0].holder&&!stock.assets[0].assigned&&
                  stock.assets[0].tile==unsigned(worker.y)*width+worker.x&&
                  eq::valid_custody(stock,pw)&&stock.count==1&&stock.produced==1,
                  "demobilization returns the same asset at actual location");
        }
    }
    // Separate controlled cases for every D10 failure face. The fixture
    // policy is not an approved runtime calibration.
    for(unsigned face=1;face<=10;++face){
        namespace eq=military::equipment;
        auto prototype=std::make_unique<integrated::State>(*state);
        auto& pw=prototype->world;auto& worker=pw.descendants[4];
        auto& inputs=prototype->wild.raw_hides;auto& stock=prototype->military_stock;
        const unsigned tile=unsigned(worker.y)*width+worker.x;
        unsigned roll{};
        do{++pw.tick;roll=production_trial::draw(pw.seed,pw.tick,worker.id,7);}
        while(!roll||production_trial::draw_loss(pw.seed,pw.tick,worker.id,7)!=face);
        const production_trial::LossTable losses{{0,1,2,3,4,5,6,7,8,10}};
        const eq::ProtectivePolicy policy{10,10,10,
            static_cast<probability::BasisPoints>(10*roll),0,losses};
        inputs.produced=inputs.converted=inputs.water_used=inputs.stone_used=inputs.work_used=10;
        inputs.prepared[0]={static_cast<std::uint16_t>(tile),10};inputs.prepared_count=1;
        inputs.bindings.produced=10;inputs.bindings.count=1;
        inputs.bindings.lots[0]={static_cast<std::uint16_t>(tile),10};
        inputs.tools.crafted=1;inputs.tools.remaining[tile]=construction::tools::durability;
        for(auto tech:{discovery::stone_tools,discovery::hide_processing,
                       discovery::cordage,discovery::sewing}){
            auto* record=discovery::reserve_annual(prototype->knowledge,0,tech);
            check(record!=nullptr,"controlled failure prerequisite");
            record->level=record->historical_max=1;
        }
        project_labor::Scope scope;work_accident::Capture exposure;
        check(eq::protective_prototype(stock,inputs,pw,prototype->knowledge,
            prototype->sites,prototype->farms,prototype->residences,worker,1,&eden,policy),
            "actual paid D10 failure transaction");
        const unsigned scrap=losses[face-1];
        check(!stock.produced&&stock.last_protective.loss_roll==face&&
              stock.protective_trials.failures_by_face[face-1]==1&&
              inputs.protective_hide_scrap==scrap&&inputs.protective_binding_scrap==scrap&&
              material_handoff::units(inputs.prepared,inputs.prepared_count,tile)==10-scrap&&
              material_handoff::units(inputs.bindings.lots,inputs.bindings.count,tile)==10-scrap&&
              inputs.tools.used==1&&hides::valid(inputs,pw.tick)&&
              eq::reconciles_protective(stock,inputs)&&
              production_trial::replay(stock.last_protective,pw.seed),
              "all ten failure faces conserve recovered and discarded inputs");
        auto forged=stock.last_protective;forged.loss_roll=face==10?1:face+1;
        check(!production_trial::replay(forged,pw.seed),"wrong D10 face refused");
    }
    // Admission uses the existing actual ration owner and a controlled
    // finished primitive asset. Primitive production is still closed.
    {
        namespace eq=military::equipment;
        namespace rt=military::runtime;
        auto prototype=std::make_unique<integrated::State>(*state);
        auto& pw=prototype->world;auto& person=pw.descendants[4];
        auto& stock=prototype->military_stock;
        const auto tile=unsigned(person.y)*width+person.x;
        pw.tiles[tile].surface=Surface::land;pw.tiles[tile].water_body_id=0;
        pw.tiles[tile].food=40;pw.tiles[tile].water=40;
        person.hunger=6;person.thirst=0;
        stock.count=1;stock.produced=1;
        stock.assets[0]={1,7,3,pw.tick,static_cast<std::uint16_t>(tile),2,2,eq::Kind::primitive};
        auto policy=rt::ConsentPolicy{{1,1,1},5000,0};
        const auto roll=military::service::consent_draw(pw.seed,person.id,7,second.since);
        auto offer=[&]() noexcept {
            return rt::offer(stock,pw,prototype->knowledge,prototype->sites,
                prototype->farms,prototype->residences,person,1,1,policy,&eden);
        };
        {
            project_labor::Scope scope;
            check(offer()==rt::Admission::ineligible&&!person.military_service.offered,
                  "no consent draw without actual ration readiness");
        }
        auto pollution=std::make_unique<genesis::pollution::Ledger>();
        // Controlled existing waste deposit; collecting the actual portion
        // preserves its provenance but does not cause an infection yet.
        genesis::pollution::deposit_reserved(*pollution,tile,1);
        {
            pollution_exposure::Scope scope{pw,*pollution,nullptr};
            check(portable::gather(pw,person)&&person.carried.water_source_burden==1&&
                  !person.pending_water.tick&&!is_ill(person),"real recruitment water ration");
        }
        ++pw.tick;person.action=Action::idle;
        {
            pollution_exposure::Scope scope{pw,*pollution,nullptr};
            check(portable::gather(pw,person),"real recruitment food ration");
        }
        ++pw.tick;person.action=Action::idle;
        if(roll>0){
            auto refused=std::make_unique<integrated::State>(*prototype);
            auto& candidate=refused->world.descendants[4];
            auto reject=policy;reject.baseline=static_cast<probability::BasisPoints>(roll*10);
            project_labor::Scope scope;
            check(rt::offer(refused->military_stock,refused->world,refused->knowledge,
                  refused->sites,refused->farms,refused->residences,candidate,1,1,reject,&eden)
                  ==rt::Admission::refused&&!refused->military_stock.assets[0].holder&&
                  candidate.military_service.status==military::service::Status::never&&
                  candidate.military_service.offered==refused->world.tick,
                  "refusal persists without creating soldier or equipment assignment");
            ++refused->world.tick;
            project_labor::Scope later;
            check(rt::offer(refused->military_stock,refused->world,refused->knowledge,
                  refused->sites,refused->farms,refused->residences,candidate,1,1,policy,&eden)
                  ==rt::Admission::ineligible,"same-term refusal cannot reroll");
        }
        if(roll<999){
            policy.baseline=static_cast<probability::BasisPoints>((roll+1)*10);
            {
                project_labor::Scope scope;
                check(offer()==rt::Admission::enlisted&&stock.assets[0].holder==person.id&&
                      eq::valid_custody(stock,pw)&&!civilian_work_available(person,pw.tick)&&
                      military::service::consent_replay(person.military_service,pw.seed,person.id),
                      "actual consent atomically assigns existing equipment and service");
                check(!rt::duty(stock,pw,prototype->knowledge,prototype->sites,
                      prototype->farms,prototype->residences,person,1,1,true,1,&eden),
                      "enlistment cannot also consume duty in same action");
            }
            {
                // Test actual local service resupply without changing the
                // main service fixture or manufacturing new portions.
                auto supplied=std::make_unique<integrated::State>(*prototype);
                auto& sw=supplied->world;
                auto& donor=sw.descendants[3];auto& soldier=sw.descendants[4];
                ++sw.tick;donor.x=soldier.x;donor.y=soldier.y;
                donor.action=soldier.action=Action::idle;
                donor.hunger=6;donor.thirst=0;
                auto local_waste=std::make_unique<genesis::pollution::Ledger>();
                local_waste->burden[tile]=9;
                {
                    pollution_exposure::Scope exposure{sw,*local_waste,&eden};
                    check(portable::take(sw,soldier,soldier,true)==false,
                          "no consumption without actual thirst");
                    soldier.thirst=12;
                    check(portable::take(sw,soldier,soldier,true),"ordinary ration consumption");
                    satisfy_need(soldier,true);
                    check(portable::gather(sw,donor),"civilian collects actual replacement portion");
                }
                ++sw.tick;donor.action=soldier.action=Action::idle;
                auto deliver=[&](bool water) noexcept {
                    return military::logistics::supply(sw,supplied->knowledge,supplied->sites,
                        supplied->farms,supplied->residences,donor,soldier,1,water,&eden);
                };
                const auto gathered=sw.supplies.gathered_water,consumed=sw.supplies.consumed_water;
                {
                    auto scheduled=std::make_unique<integrated::State>(*supplied);
                    auto& lw=scheduled->world;
                    auto& chair=lw.descendants[3];auto& recipient=lw.descendants[4];
                    auto& resident=lw.descendants[lw.descendant_count++];
                    resident=Citizen{};resident.id=lw.next_citizen_id++;
                    resident.birth_tick=1;resident.health=100;resident.personality.fill(50);
                    resident.x=recipient.x;resident.y=recipient.y;
                    // Use an actual newly admitted resident and collect
                    // their own portion. The standing chair retains theirs.
                    check(housing::admit(lw,scheduled->sites,scheduled->shelter_conditions,
                          scheduled->residences,construction::hut,resident),
                          "actual civilian donor residence");
                    resident.thirst=0;resident.hunger=6;
                    {
                        pollution_exposure::Scope exposure{lw,*local_waste,&eden};
                        check(portable::gather(lw,resident),"resident gathers actual water");
                    }
                    ++lw.tick;resident.action=recipient.action=chair.action=Action::idle;
                    const auto before=lw.supplies.gathered_water;
                    const auto run=[&]() noexcept {
                        return military::logistics::schedule(scheduled->military_stock,lw,
                            scheduled->knowledge,scheduled->sites,scheduled->farms,
                            scheduled->residences,&eden);
                    };
                    pollution_exposure::Scope exposure{lw,*local_waste,&eden};
                    {
                        // A real donor one tile away must walk first.
                        // The water stays in the original vessel until a
                        // later co-located action, with no new exposure.
                        const auto original_x=resident.x,original_y=resident.y;
                        resident.x=static_cast<std::uint16_t>(original_x+1);
                        const auto adjacent=unsigned(resident.y)*width+resident.x;
                        lw.tiles[adjacent].surface=Surface::land;
                        lw.tiles[adjacent].water_body_id=0;
                        const auto consumed_before=lw.supplies.consumed_water;
                        unsigned traveled=0;
                        auto travel=[&]() noexcept {
                            return military::logistics::schedule(scheduled->military_stock,lw,
                                scheduled->knowledge,scheduled->sites,scheduled->farms,
                                scheduled->residences,&eden,true,&traveled);
                        };
                        {
                            project_labor::Scope claims;
                            claims.reserve(lw,resident.id);
                            check(!travel()&&!traveled&&resident.x==original_x+1,
                                  "reserved donor cannot travel");
                        }
                        {
                            project_labor::Scope claims;
                            check(!travel()&&traveled==1&&resident.x==original_x&&
                                  resident.y==original_y&&resident.action==Action::move&&
                                  resident.carried.water==1&&!recipient.carried.water&&
                                  recipient.action==Action::idle&&
                                  lw.supplies.consumed_water==consumed_before&&
                                  lw.supplies.gathered_water==before&&portable::valid_ledger(lw)&&
                                  !travel()&&traveled==1,
                                  "ordinary approach preserves custody and uses only one donor action");
                        }
                        // Restore the action to exercise the existing
                        // local handoff fixture at a distinct tick.
                        ++lw.tick;resident.action=Action::idle;
                    }
                    {
                        project_labor::Scope claims;
                        claims.reserve(lw,resident.id);
                        check(!run()&&chair.carried.water==1&&resident.carried.water==1,
                              "automatic resupply respects reservations and standing chairs");
                    }
                    {
                        project_labor::Scope claims;
                        check(run()==1&&!run()&&chair.carried.water==1&&!resident.carried.water&&
                              recipient.carried.water==1&&recipient.carried.water_source_burden==9&&
                              lw.supplies.gathered_water==before&&portable::valid_ledger(lw),
                              "automatic local resupply uses actual civilian donor once");
                    }
                }
                {
                    pollution_exposure::Scope exposure{sw,*local_waste,&eden};
                    project_labor::Scope scope;
                    scope.reserve(sw,donor.id);
                    check(!deliver(true)&&donor.carried.water==1&&!soldier.carried.water,
                          "reserved civilian cannot spend another action");
                }
                {
                    pollution_exposure::Scope exposure{sw,*local_waste,&eden};
                    project_labor::Scope scope;
                    check(deliver(true)&&!donor.carried.water&&soldier.carried.water==1&&
                          soldier.carried.water_source_burden==9&&
                          soldier.carried.water_source_plus_one==tile+1&&
                          sw.supplies.gathered_water==gathered&&sw.supplies.consumed_water==consumed&&
                          portable::valid_ledger(sw)&&!deliver(true)&&
                          !military::labor::eligible(sw,soldier,&eden),
                          "local supply changes actual custody and spends both actions");
                }
                ++sw.tick;donor.action=soldier.action=Action::idle;
                // Supply is not a meal: consume ordinary food first.
                soldier.hunger=12;
                check(portable::take(sw,soldier,soldier,false),"ordinary food consumption");
                satisfy_need(soldier,false);
                {
                    pollution_exposure::Scope exposure{sw,*local_waste,&eden};
                    check(portable::gather(sw,donor),"donor gathers water first");
                }
                ++sw.tick;donor.action=soldier.action=Action::idle;
                {
                    pollution_exposure::Scope exposure{sw,*local_waste,&eden};
                    check(portable::gather(sw,donor),"actual replacement food");
                }
                ++sw.tick;donor.action=soldier.action=Action::idle;
                const auto expiry=donor.carried.food_until;
                {
                    project_labor::Scope scope;
                    check(deliver(false)&&!donor.carried.food&&soldier.carried.food==1&&
                          soldier.carried.food_until==expiry&&portable::valid_ledger(sw),
                          "food handoff preserves original expiry");
                }
            }
            {
                auto scheduled=std::make_unique<integrated::State>(*prototype);
                auto& lw=scheduled->world;
                auto& recruit=lw.descendants[4];
                auto& equipment=scheduled->military_stock;
                const military::scheduler::Policy config{2,1,1,policy,
                    {100,100,0},{1,0,1,5000,0}};
                check(military::scheduler::valid(config),"explicit service schedule");
                auto commands=config;
                commands.command_reviews[3]={{1,1,1,5000,0},2};
                commands.command_reviews[4]={{1,2,1,5000,0},3};
                check(military::scheduler::valid(commands),"increasing command roster policy");
                commands.command_reviews[4].minimum_roster=2;
                check(!military::scheduler::valid(commands),"undersized higher command rejected");
                military::service::Book later{};
                later.last_training=1;later.last_action=2;later.duty=1;
                check(military::scheduler::review_training(later,3,{1,1,1,5000,0})&&
                      !military::scheduler::review_training(later,3,{1,2,1,5000,0}),
                      "continued training requires actual intervening duty");
                const auto run=[&](const military::scheduler::Policy* p) noexcept {
                    return military::scheduler::advance(equipment,lw,scheduled->knowledge,
                        scheduled->sites,scheduled->farms,scheduled->residences,p,&eden);
                };
                ++lw.tick;recruit.action=Action::idle;
                {
                    project_labor::Scope claims;
                    check(!run(nullptr).training&&!run(&config).training&&
                          equipment.assets[0].condition==2&&!recruit.military_service.training,
                          "absent policy and early cadence cannot spend actual service");
                }
                ++lw.tick;
                {
                    project_labor::Scope claims;
                    claims.reserve(lw,recruit.id);
                    check(!run(&config).training&&equipment.assets[0].condition==2,
                          "service dispatcher respects existing civilian claims");
                }
                {
                    project_labor::Scope claims;
                    const auto report=run(&config);
                    check(report.training==1&&!report.duty&&
                          recruit.military_service.training==1&&equipment.assets[0].condition==1&&
                          !run(&config).training,"dispatcher trains exactly once");
                }
                lw.tick+=2;recruit.action=Action::idle;
                {
                    project_labor::Scope claims;
                    const auto report=run(&config);
                    check(report.duty==1&&!report.training&&
                          recruit.military_service.duty==1&&equipment.count==0&&equipment.retired==1&&
                          military::equipment::valid_custody(equipment,lw),
                          "dispatcher uses real duty and retires exhausted equipment");
                }
                // A distinct finished item arrives in this controlled
                // fixture; primitive manufacturing remains unqualified.
                ++lw.tick;recruit.action=Action::idle;
                const auto terms=recruit.military_service.terms;
                const auto training=recruit.military_service.training;
                const auto duty=recruit.military_service.duty;
                equipment.assets[0]={2,7,3,lw.tick,
                    static_cast<std::uint16_t>(unsigned(recruit.y)*width+recruit.x),
                    3,3,eq::Kind::primitive};
                ++equipment.produced;++equipment.count;
                {
                    project_labor::Scope claims;
                    claims.reserve(lw,recruit.id);
                    check(!run(&config).reissued&&!equipment.assets[0].holder,
                          "reserved member cannot receive replacement");
                }
                {
                    project_labor::Scope claims;
                    const auto report=run(&config);
                    check(report.reissued==1&&!report.enlisted&&!report.training&&!report.duty&&
                          equipment.assets[0].id==2&&equipment.assets[0].holder==recruit.id&&
                          equipment.retired==1&&equipment.produced==2&&
                          recruit.military_service.terms==terms&&
                          recruit.military_service.training==training&&
                          recruit.military_service.duty==duty&&
                          !run(&config).reissued&&eq::valid_custody(equipment,lw),
                          "existing service resumes with real replacement, never free new term");
                    military::service::Book staged{};
                    check(!military::labor::prepare(lw,recruit,false,&eden,staged),
                          "replacement spends existing action");
                }
            }
            for(unsigned i=0;i<2;++i){
                ++pw.tick;person.action=Action::idle;project_labor::Scope scope;
                check(rt::duty(stock,pw,prototype->knowledge,prototype->sites,
                      prototype->farms,prototype->residences,person,1,1,true,1,&eden),
                      "actual trained service wears existing equipment");
                check(person.military_service.training==i+1&&portable::valid_ledger(pw)&&
                      person.carried.food==1&&person.carried.water==1&&eq::valid_custody(stock,pw),
                      "shared labor and actual ration custody preserved");
                if(i==0){
                    const auto review_roll=military::service::review_draw(
                        pw.seed,person.id,7,second.since,pw.tick);
                    rt::MeritPolicy merit{1,0,1,5000,0};
                    if(review_roll<99)merit.baseline=100*(review_roll+1);
                    else merit.baseline=9900;
                    const auto result=rt::review(stock,pw,prototype->knowledge,prototype->sites,
                        prototype->farms,prototype->residences,person,1,merit,&eden);
                    check(result==(review_roll<99?rt::Review::promoted:rt::Review::failed)&&
                          military::service::review_replay(person.military_service,pw.seed,person.id)&&
                          rt::review(stock,pw,prototype->knowledge,prototype->sites,
                            prototype->farms,prototype->residences,person,1,merit,&eden)==rt::Review::ineligible,
                          "actual trained D100 merit review cannot reroll");
                    // Separate controlled command fixture retains the
                    // actual paid service and material custody owners.
                    {
                        namespace cmd=military::command;
                        namespace svc=military::service;
                        auto command=std::make_unique<integrated::State>(*prototype);
                        auto& cw=command->world;auto& cs=command->military_stock;
                        auto& officer=cw.descendants[4];
                        officer.military_service.grade=svc::Grade::veteran;
                        officer.military_service.last_promotion=officer.military_service.last_action;
                        cs.assets[0].initial_condition=cs.assets[0].condition=10;
                        cmd::Policy appointment{{1,0,1,5000,0},2};
                        check(cmd::minimum_supported_roster(unsigned(military::service::Grade::band_leader))==2&&
                              cmd::minimum_supported_roster(military::service::grade_count-1)>2,
                              "higher military ranks cannot use a two-person roster");
                        check(cmd::review(cs,cw,command->knowledge,command->sites,command->farms,
                              command->residences,officer,1,svc::Grade::band_leader,appointment,&eden)
                              ==rt::Review::ineligible,"one person cannot command an invented roster");
                        check(cw.descendant_count<descendant_capacity,"controlled roster capacity");
                        auto& subordinate=cw.descendants[cw.descendant_count++];
                        subordinate=officer;subordinate.id=cw.next_citizen_id++;
                        subordinate.military_service={};subordinate.carried={};
                        subordinate.action=Action::idle;subordinate.hunger=6;subordinate.thirst=0;
                        ++cw.tick;
                        check(svc::enlist(subordinate.military_service,subordinate.id,subordinate.birth_tick,
                              cw.tick,7,0,[]() noexcept{return true;}),"controlled subordinate service");
                        cs.assets[1]={2,7,3,cw.tick,static_cast<std::uint16_t>(tile),10,10,
                            eq::Kind::primitive,subordinate.id,cw.tick};
                        ++cs.count;++cs.produced;
                        auto waste=std::make_unique<genesis::pollution::Ledger>();
                        {
                            pollution_exposure::Scope ration{cw,*waste,nullptr};
                            check(portable::gather(cw,subordinate),"actual subordinate water");
                        }
                        ++cw.tick;subordinate.action=Action::idle;
                        {
                            pollution_exposure::Scope ration{cw,*waste,nullptr};
                            check(portable::gather(cw,subordinate),"actual subordinate food");
                        }
                        unsigned command_roll{};
                        do{++cw.tick;command_roll=svc::review_draw(cw.seed,officer.id,7,
                            second.since,cw.tick);}while(command_roll==99);
                        officer.action=subordinate.action=Action::idle;
                        {
                            project_labor::Scope training;
                            check(rt::duty(cs,cw,command->knowledge,command->sites,command->farms,
                                  command->residences,officer,1,1,true,1,&eden)&&
                                  rt::duty(cs,cw,command->knowledge,command->sites,command->farms,
                                  command->residences,subordinate,1,2,true,1,&eden),
                                  "actual trained two-person service roster");
                            appointment.merit.baseline=100*(command_roll+1);
                            check(cmd::review(cs,cw,command->knowledge,command->sites,command->farms,
                                  command->residences,officer,1,svc::Grade::band_leader,appointment,&eden)
                                  ==rt::Review::promoted&&officer.military_service.command_since==cw.tick&&
                                  officer.military_service.grade==svc::Grade::band_leader&&
                                  svc::review_replay(officer.military_service,cw.seed,officer.id),
                                  "qualified command appointment uses actual roster");
                        }
                        check(cmd::reconcile(cs,cw,command->knowledge,command->sites,command->farms,
                              command->residences,&eden)&&officer.military_service.command_since,
                              "valid command persists");
                        namespace st=military::strategic;
                        auto& ledger=command->strategic_decisions;
                        const auto actual=st::snapshot(cs,cw,7,eden);
                        check(actual.ready==2&&actual.food==2&&actual.water==2&&
                              actual.condition==18&&!actual.protection,
                              "actual readiness snapshot counts each physical member once");
                        check(!st::decide(ledger,cs,cw,command->knowledge,command->sites,
                              command->farms,command->residences,1,1,5000,0,&eden),
                              "same polity cannot admit strategic decision");
                        check(!st::decide(ledger,cs,cw,command->knowledge,command->sites,
                              command->farms,command->residences,1,0,5000,0,&eden)&&
                              !ledger.decisions,"actual trade compact prevents strategic proposal");
                        // End the target's old term using its actual staffed
                        // jurisdiction, not a fabricated deletion of trade.
                        const auto target_manager=command->farms.roles[0].manager;
                        ++cw.tick;command->farms.roles[0].manager=0;
                        check(food_council::reconcile(cw,command->knowledge,command->sites,
                              command->farms,&eden),"actual target vacancy");
                        ++cw.tick;command->farms.roles[0].manager=target_manager;
                        check(food_council::reconcile(cw,command->knowledge,command->sites,
                              command->farms,&eden)&&
                              !food_council::active_compact(cw,command->knowledge,command->sites,
                                command->farms,1,0,&eden),"old compact does not survive a new chair term");
                        st::Decision draw_fixture{};draw_fixture.initiator=7;draw_fixture.defender=1;
                        draw_fixture.chair=second.chair;draw_fixture.term=second.since;draw_fixture.serial=second.formed;
                        const auto proposal_roll=st::draw(cw.seed,draw_fixture);
                        const auto proposal_bp=static_cast<probability::BasisPoints>(
                            10*std::min(999u,proposal_roll+1));
                        {
                            namespace campaign=military::campaign;
                            // This is an independent copied world. The
                            // surrounding fixture has its own active scope.
                            struct IsolatedClaims {
                                project_labor::Claims* prior{project_labor::active};
                                IsolatedClaims(){project_labor::active=nullptr;}
                                ~IsolatedClaims(){project_labor::active=prior;}
                            } isolated;
                            auto scheduled=std::make_unique<integrated::State>(*command);
                            auto& sw=scheduled->world;auto& stock=scheduled->military_stock;
                            const auto from=scheduled->sites.sites[construction::store_slot(1)].tile;
                            const auto to=scheduled->sites.sites[construction::store_slot(0)].tile;
                            sw.tiles[from].food=0;sw.tiles[to].food=farm_distribution::target;
                            campaign::Policy config{};
                            config.interval=1;config.baseline=proposal_bp;
                            config.deployment={1,1,1};
                            config.consequences.winning_harm=1;config.consequences.losing_harm=1;
                            config.consequences.damage.fill(100); // controlled fixture only
                            config.peace={5000,5000,0,0,60};
                            campaign::Phase phase{};
                            check(campaign::valid(config)&&campaign::pressure(sw,scheduled->sites,
                                  scheduled->reserve,scheduled->farms,1,0),
                                  "actual local reserve imbalance required");
                            {
                                project_labor::Scope claims;
                                claims.reserve(sw,subordinate.id);
                                check(campaign::capture(phase,stock,sw,nullptr,&eden)&&!phase.tick&&
                                      campaign::reserve_opportunity(phase,stock,sw,scheduled->sites,
                                          scheduled->reserve,scheduled->farms,&config,&eden,claims)&&
                                      phase.eligible.size()==1&&phase.eligible.front()==officer.id,
                                      "capture real unclaimed stable service IDs");
                                military::service::Book staged{};
                                const auto officer_slot=live_slot(sw,officer.id);
                                check(officer_slot>=2&&officer_slot<live_capacity&&
                                      !military::labor::prepare(sw,sw.descendants[officer_slot-2],
                                          false,&eden,staged),
                                      "routine duty cannot consume reserved strategic availability");
                                check(claims.close()&&!project_labor::active,
                                      "close economic claims before late mortality");
                            }
                            check(campaign::finish(phase,&config,scheduled->strategic_decisions,
                                  scheduled->deployments,scheduled->war_effects,stock,sw,
                                  scheduled->knowledge,scheduled->sites,scheduled->reserve,
                                  scheduled->farms,scheduled->residences,scheduled->wounds,&eden)&&
                                  scheduled->strategic_decisions.history.size()==1&&
                                  scheduled->deployments.records.size()==scheduled->war_effects.records.size(),
                                  "controlled strategic dispatcher resolves every paid deployment");
                            if(proposal_roll<999)
                                check(scheduled->deployments.members.size()==1&&
                                      scheduled->deployments.members.front().actor==officer.id&&
                                      scheduled->war_effects.rows.size()==1,
                                      "reserved stable ID excluded from strategic consequences");
                        }
                        check(st::decide(ledger,cs,cw,command->knowledge,command->sites,
                              command->farms,command->residences,1,0,proposal_bp,0,&eden)&&
                              ledger.decisions==1&&ledger.history.size()==1&&
                              st::valid(ledger,cw.seed,cw.tick,cw.next_citizen_id),
                              "authorized decision snapshots both real polities");
                        const auto& decision=ledger.latest[st::offices];
                        check(decision.attacking.ready==2&&!decision.defending.ready&&
                              !st::decide(ledger,cs,cw,command->knowledge,command->sites,
                              command->farms,command->residences,1,0,9990,0,&eden),
                              "no fictitious defender or free repeat");
                        if(st::approved(decision)){
                            const auto preview=st::preview(decision,cw.seed);
                            check(preview.outcome==military::contest::Outcome::uncontested&&
                                  preview.winner==7,"controlled count-only uncontested preview");
                            namespace dep=military::deployment;
                            {
                                auto protected_fixture=std::make_unique<integrated::State>(*command);
                                auto& aw=protected_fixture->world;auto& as=protected_fixture->military_stock;
                                auto& actor=aw.descendants[4];
                                const auto item_tile=static_cast<std::uint16_t>(unsigned(actor.y)*width+actor.x);
                                as.assets[as.count++]={as.produced+1,7,3,aw.tick,item_tile,2,2,eq::Kind::protective};
                                ++as.produced;
                                {
                                    namespace manufacturing=military::manufacturing;
                                    auto issuance=std::make_unique<integrated::State>(*protected_fixture);
                                    auto& iw=issuance->world;auto& inventory=issuance->military_stock;
                                    const auto needed=manufacturing::demand(inventory,7);
                                    check(needed.missing==2&&needed.unassigned==1,
                                          "actual outstanding protection demand");
                                    auto run=[&]() noexcept {
                                        return manufacturing::issue(inventory,iw,issuance->knowledge,
                                            issuance->sites,issuance->farms,issuance->residences,&eden);
                                    };
                                    {
                                        project_labor::Scope claims;
                                        claims.reserve(iw,actor.id);claims.reserve(iw,subordinate.id);
                                        check(!run(),"automatic issue respects existing reservations");
                                    }
                                    {
                                        project_labor::Scope claims;
                                        claims.reserve(iw,subordinate.id);
                                        check(run()==1&&!run()&&inventory.assets[inventory.count-1].holder==actor.id&&
                                              manufacturing::demand(inventory,7).missing==1&&
                                              manufacturing::demand(inventory,7).unassigned==0,
                                              "actual automatic local protective issue is exclusive");
                                        military::service::Book staged{};
                                        check(!military::labor::prepare(iw,iw.descendants[4],false,&eden,staged),
                                              "protective issue spends the shared action");
                                    }
                                }
                                check(eq::issue(as,aw,protected_fixture->knowledge,protected_fixture->sites,
                                    protected_fixture->farms,protected_fixture->residences,actor,1,as.produced,&eden),
                                    "actual protective item issued to existing service member");
                                project_labor::Scope actions;
                                actions.reserve(aw,subordinate.id);
                                const dep::Policy coefficients{1,1,1,1,1,10,1};
                                auto& paid=protected_fixture->deployments;
                                check(dep::commit(paid,protected_fixture->strategic_decisions,as,aw,
                                    protected_fixture->knowledge,protected_fixture->sites,
                                    protected_fixture->farms,protected_fixture->residences,1,0,coefficients,&eden),
                                    "actual paid protective deployment");
                                const auto& m=paid.members.front();
                                const auto& event=paid.records.front();
                                check(m.training==actor.military_service.training&&
                                      m.strength==effective_score(actor,actor.strength,aw.tick,Capability::strength)&&
                                      m.endurance==effective_score(actor,actor.endurance,aw.tick,Capability::endurance)&&
                                      m.protection_before==2&&m.protection_after==1&&
                                      eq::find(as,m.protection_asset)&&eq::find(as,m.protection_asset)->condition==1&&
                                      event.strength_a==1u+m.before+m.strength+m.endurance+
                                        std::min(m.training,std::uint64_t(10))&&
                                      dep::valid(paid,protected_fixture->strategic_decisions,aw.seed,aw.tick,aw.next_citizen_id),
                                      "actual capability, training and protection condition contribute");
                                military::consequences::Policy harm{};
                                harm.winning_harm=harm.losing_harm=500;harm.damage.fill(1);
                                const auto unmodified=military::consequences::outcome(aw.seed,event,m,actor.health,harm);
                                harm.protection_bp=10000; // boundary fixture, not game balance
                                const auto bounded=military::consequences::outcome(aw.seed,event,m,actor.health,harm);
                                check(unmodified.harm_faces==500&&bounded.harm_faces==1,
                                      "protection benefit cannot eliminate uncertain injury");
                            }
                            auto& deployed=command->deployments;
                            const dep::Policy policy{1,1,1}; // fixture, not calibrated strength
                            project_labor::Scope actions;
                            const auto paid_before=officer.military_service.duty;
                            actions.reserve(cw,subordinate.id);
                            // One reserved member cannot be counted as deployed.
                            check(dep::commit(deployed,ledger,cs,cw,command->knowledge,command->sites,
                                  command->farms,command->residences,1,0,policy,&eden)&&
                                  deployed.records.size()==1&&deployed.members.size()==1&&
                                  deployed.members[0].actor==officer.id&&
                                  officer.military_service.duty==paid_before+1&&
                                  subordinate.military_service.duty==0&&
                                  deployed.members[0].before==9&&deployed.members[0].after==8&&
                                  dep::valid(deployed,ledger,cw.seed,cw.tick,cw.next_citizen_id)&&
                                  !dep::commit(deployed,ledger,cs,cw,command->knowledge,command->sites,
                                  command->farms,command->residences,1,0,policy,&eden),
                                  "real deployment pays service and condition once; excludes reserved member");
                            effect_fixture=std::make_unique<integrated::State>(*command);
                        }
                        storage::Writer decision_out;c::fields(decision_out,*command);
                        auto decision_saved=std::make_unique<c::Snapshot>();
                        storage::Reader decision_in{decision_out.bytes,0,decision_out.bytes.size()};
                        c::fields(decision_in,*decision_saved);
                        check(decision_in.pos==decision_out.bytes.size()&&
                              st::valid(decision_saved->strategic_decisions,cw.seed,cw.tick,cw.next_citizen_id)&&
                              military::deployment::valid(decision_saved->deployments,
                                decision_saved->strategic_decisions,cw.seed,cw.tick,cw.next_citizen_id)&&
                              decision_saved->deployments.members.size()==command->deployments.members.size(),
                              "strategic decision and paid deployment fields round-trip");
                        auto& forged=decision_saved->strategic_decisions.latest[st::offices];
                        forged.roll=(forged.roll+1)%1000;
                        check(!st::valid(decision_saved->strategic_decisions,cw.seed,cw.tick,cw.next_citizen_id),
                              "forged strategic decision roll rejected");
                        forged=decision;
                        decision_saved->strategic_decisions.history.clear();
                        check(!st::valid(decision_saved->strategic_decisions,cw.seed,cw.tick,cw.next_citizen_id),
                              "missing append-only proposal history rejected");
                        ++cw.tick;command->farms.roles[1].manager=0;
                        check(food_council::reconcile(cw,command->knowledge,command->sites,
                              command->farms,&eden)&&cmd::reconcile(cs,cw,command->knowledge,command->sites,
                              command->farms,command->residences,&eden)&&
                              !officer.military_service.command_since&&
                              officer.military_service.grade==svc::Grade::band_leader,
                              "authority loss revokes appointment without erasing earned rank");
                    }
                    // A copy exercises actual shared mortality archive
                    // while retaining the original wear-out fixture.
                    auto dead=std::make_unique<integrated::State>(*prototype);
                    auto& dw=dead->world;auto& casualty=dw.descendants[4];
                    archive_death(dw,casualty,DeathCause::accident);
                    --dw.descendant_count;
                    check(eq::reconcile_deaths(dead->military_stock,dw,&eden)&&
                          dead->military_stock.count==1&&!dead->military_stock.assets[0].holder&&
                          dead->military_stock.assets[0].tile==tile&&
                          eq::valid_custody(dead->military_stock,dw),
                          "shared archive death releases conserved equipment at actual position");
                    // Exercise a bounded voluntary departure without
                    // altering the original service and wear fixture.
                    auto leaving=std::make_unique<integrated::State>(*prototype);
                    auto& lw=leaving->world;auto& lp=lw.descendants[4];
                    auto& ls=leaving->military_stock;
                    unsigned exit_roll{};
                    do{++lw.tick;exit_roll=military::service::exit_draw(
                        lw.seed,lp.id,lp.military_service.organization,
                        lp.military_service.enlisted,lw.tick);}while(!exit_roll||exit_roll==99);
                    lp.action=Action::idle;
                    rt::ExitPolicy stay{1,static_cast<probability::BasisPoints>(100*exit_roll),0};
                    {
                        project_labor::Scope departure;
                        check(rt::consider_exit(ls,lw,lp,stay,&eden)==rt::Departure::remained&&
                              lp.military_service.status==military::service::Status::active&&
                              ls.assets[0].holder==lp.id&&
                              rt::consider_exit(ls,lw,lp,stay,&eden)==rt::Departure::ineligible,
                              "failed departure review persists without free retry or loss");
                    }
                    do{++lw.tick;exit_roll=military::service::exit_draw(
                        lw.seed,lp.id,lp.military_service.organization,
                        lp.military_service.enlisted,lw.tick);}while(exit_roll==99);
                    rt::ExitPolicy leave{1,static_cast<probability::BasisPoints>(100*(exit_roll+1)),0};
                    {
                        project_labor::Scope departure;
                        check(rt::consider_exit(ls,lw,lp,leave,&eden)==rt::Departure::deserted&&
                              lp.military_service.status==military::service::Status::deserted&&
                              lp.military_service.training==1&&
                              !ls.assets[0].holder&&ls.assets[0].tile==tile&&
                              eq::valid_custody(ls,lw)&&
                              !civilian_work_available(lp,lw.tick)&&
                              civilian_work_available(lp,lw.tick+1)&&
                              military::service::exit_replay(lp.military_service,lw.seed,lp.id),
                              "actual desertion retains rank and releases local asset and future labor");
                    }
                }
            }
            check(!stock.count&&stock.retired==1&&stock.produced==1,
                  "exhausted equipment retires with conserved count");
            ++pw.tick;person.action=Action::idle;project_labor::Scope scope;
            check(!rt::duty(stock,pw,prototype->knowledge,prototype->sites,
                  prototype->farms,prototype->residences,person,1,1,true,1,&eden),
                  "missing equipment stops further duty");
        }
    }
    if(effect_fixture){
        namespace effects=military::consequences;
        auto& f=*effect_fixture;auto& ew=f.world;
        const auto& d=f.deployments.records.front();
        const auto& m=f.deployments.members.front();
        const auto dice=effects::draw(ew.seed,d.decision,m.actor);
        {
            auto exposed=std::make_unique<integrated::State>(f);
            auto& dw=exposed->world;
            const auto slot=live_slot(dw,m.actor);
            check(slot>=2&&slot<live_capacity&&m.water_burden==1&&
                  m.water_source_plus_one==dw.descendants[slot-2].carried.water_source_plus_one,
                  "deployment retains actual water source");
            auto& soldier=dw.descendants[slot-2];
            auto forged_supply=exposed->deployments;
            ++forged_supply.members.front().water_burden;
            check(!military::economy::reconciles_current(dw,forged_supply,exposed->war_effects),
                  "invented carried pollution burden rejected");
            // Ordinary disease pulses occur every sixty ticks. Move only
            // the controlled fixture clock to just before its next pulse.
            dw.tick+=59-dw.tick%60;
            soldier.action=Action::idle;soldier.thirst=12;
            auto waste=std::make_unique<genesis::pollution::Ledger>();
            const auto used=dw.supplies.consumed_water;
#ifdef PG_LAB_DISEASE_EVIDENCE
            struct ExposureCapture {
                DiseaseRollSink prior{disease_roll_sink};
                void* context{disease_roll_sink_context};
                unsigned count{};DiseaseRollEvidence row{};
                static void record(void* self,const DiseaseRollEvidence& e) noexcept {
                    if(e.kind==DiseaseRollKind::pollution_exposure){
                        auto& x=*static_cast<ExposureCapture*>(self);++x.count;x.row=e;
                    }
                }
                ExposureCapture(){disease_roll_sink=record;disease_roll_sink_context=this;}
                ~ExposureCapture(){disease_roll_sink=prior;disease_roll_sink_context=context;}
            } captured;
#endif
            {
                pollution_exposure::Scope scope{dw,*waste,&eden};
                check(consume_with_reserve(dw,soldier,soldier,true,NoReserveFood{})&&
                      soldier.action==Action::drink&&!soldier.carried.water&&
                      dw.supplies.consumed_water==used+1&&
                      soldier.pending_water.tick==dw.tick+1&&
                      soldier.pending_water.burden==m.water_burden,
                      "ordinary care consumes real ration and admits its existing source");
                ++dw.tick;DiseaseFatalities fatalities{};
                check(advance_diseases(dw,true,&fatalities,&eden)&&
                      !soldier.pending_water.tick&&!fatalities.any()&&portable::valid_ledger(dw),
                      "ordinary disease owner consumes the single exposure window");
            }
#ifdef PG_LAB_DISEASE_EVIDENCE
            check(captured.count==1&&captured.row.id==soldier.id&&
                  captured.row.drink.burden==m.water_burden&&
                  captured.row.drink.tile+1==m.water_source_plus_one&&
                  captured.row.resistance==m.resistance[0]&&
                  (!captured.row.success||soldier.diseases[0].illness==disease_rules[0].duration),
                  "actual ration follows one existing environmental disease draw");
#endif
            // Direct labor adapter cannot bypass the disease gate even
            // when an otherwise qualified actor has a real full ration.
            auto illness=std::make_unique<integrated::State>(f);
            auto& iw=illness->world;auto& patient=iw.descendants[slot-2];
            ++iw.tick;patient.action=Action::idle;
            check(military::labor::eligible(iw,patient,&eden),"healthy supplied service is eligible");
            patient.diseases[0].illness=1;
            check(!military::labor::eligible(iw,patient,&eden)&&
                  !military::command::ready(iw,patient,eden),
                  "actual illness blocks military labor and readiness");
        }
        effects::Policy policy{static_cast<std::uint16_t>(std::min(999u,dice.first+1)),
                               500,0,{}};
        if(dice.first<999){
            auto injured=std::make_unique<integrated::State>(f);
            auto& iw=injured->world;
            const auto slot=live_slot(iw,m.actor);
            check(slot>=2&&slot<live_capacity,"actual injured participant");
            auto& actor=iw.descendants[slot-2];
            const auto strength=effective_score(actor,actor.strength,iw.tick,Capability::strength);
            const auto endurance=effective_score(actor,actor.endurance,iw.tick,Capability::endurance);
            const auto intelligence=effective_score(actor,actor.intelligence,iw.tick,Capability::intelligence);
            const auto birth_strength=actor.strength;
            auto impairment_policy=policy;
            impairment_policy.damage.fill(1);impairment_policy.impairment.fill(20);
            struct Capture {
                injury::runtime::Sink previous{injury::runtime::sink};
                void* context{injury::runtime::context};
                unsigned admissions{};
                static bool record(void* p,const injury::runtime::Evidence& e) noexcept {
                    if(e.kind==injury::runtime::Kind::admitted)
                        ++static_cast<Capture*>(p)->admissions;
                    return true;
                }
                Capture(){injury::runtime::sink=record;injury::runtime::context=this;}
                ~Capture(){injury::runtime::sink=previous;injury::runtime::context=context;}
            } capture;
            check(effects::apply(injured->war_effects,injured->deployments,
                  injured->strategic_decisions,iw,injured->military_stock,injured->wounds,
                  impairment_policy,&eden)&&capture.admissions==1&&
                  injured->war_effects.rows.front().effect==effects::Effect::impaired&&
                  actor.impairment.percent==20&&actor.strength==birth_strength&&
                  effective_score(actor,actor.strength,iw.tick,Capability::strength)==strength*80/100&&
                  effective_score(actor,actor.endurance,iw.tick,Capability::endurance)==endurance*80/100&&
                  effective_score(actor,actor.intelligence,iw.tick,Capability::intelligence)==intelligence&&
                  injury::runtime::valid(injured->wounds,iw)&&
                  effects::valid(injured->war_effects,injured->deployments,iw.seed),
                  "actual wound and permanent physical penalty share one participant");
            const auto hp=actor.health;actor.health=100;
            check(effective_score(actor,actor.strength,iw.tick,Capability::strength)==strength*80/100,
                  "ordinary health restoration cannot erase permanent impairment");
            actor.health=hp;
            storage::Writer person_out;storage::lab_biology::citizen_fields(person_out,actor);
            Citizen decoded{};storage::Reader person_in{person_out.bytes,0,person_out.bytes.size()};
            storage::lab_biology::citizen_fields(person_in,decoded);
            check(person_in.pos==person_out.bytes.size()&&decoded.impairment.percent==20&&
                  decoded.impairment.event==actor.impairment.event&&decoded.impairment.tick==iw.tick&&
                  injury::valid_impairment(decoded.impairment,decoded.id,decoded.birth_tick,iw.tick)&&
                  !injury::valid_impairment(decoded.impairment,decoded.id,decoded.birth_tick,iw.tick-1),
                  "lasting impairment codec and chronology");
        }
        policy.damage.fill(100); // controlled archive test, not game balance
        const auto living=ew.descendant_count,dead=ew.archive_count;
        check(effects::apply(f.war_effects,f.deployments,f.strategic_decisions,ew,
                  f.military_stock,f.wounds,policy,&eden)&&
              effects::valid(f.war_effects,f.deployments,ew.seed)&&
              !effects::apply(f.war_effects,f.deployments,f.strategic_decisions,ew,
                  f.military_stock,f.wounds,policy,&eden),
              "one actual consequence application for paid deployment");
        if(dice.first<999){
            check(ew.descendant_count==living-1&&ew.archive_count==dead+1&&
                  ew.archive[dead].cause==DeathCause::warfare&&
                  ew.archive[dead].citizen.id==m.actor&&
                  ew.archive[dead].citizen.military_service.status==military::service::Status::deceased&&
                  military::equipment::valid_custody(f.military_stock,ew),
                  "actual warfare archive and equipment ownership reconciled");
        }else check(ew.descendant_count==living,"fit outcome preserves population");
        namespace economic=military::economy;
        const auto costs=economic::summarize(f.strategic_decisions,f.deployments,
            f.war_effects,ew.seed,ew.tick,ew.next_citizen_id,0);
        check(costs.accepted&&costs.a.duty==1&&costs.a.condition==1&&
              costs.a.food_held==m.food&&costs.a.water_held==m.water&&
              costs.a.burdened_water_held==1&&
              costs.a.deaths==(dice.first<999?1u:0u)&&
              costs.a.inaccessible_food==(dice.first<999?m.food:0u)&&
              costs.a.inaccessible_water==(dice.first<999?m.water:0u)&&
              !costs.b.duty&&economic::reconciles_current(ew,f.deployments,f.war_effects),
              "economic receipt matches actual paid service and archived supplies");
        // Archive exact checkpoint receipt bytes, with no inferred
        // history or rewrite of the already retained prefix.
        {
            namespace history=genesis::lab::military_history;
            std::ostringstream journal;
            const auto prefix=history::write(&journal,f);
            check(prefix[1].count==f.strategic_decisions.history.size()&&
                  prefix[3].count==1&&prefix[4].count==1&&
                  prefix[5].count==1&&prefix[6].count==1&&
                  journal.str().find(",member,record,1,")!=std::string::npos,
                  "military archive contains the actual resolved event");
            std::ostringstream unchanged;
            const auto next=history::write(&unchanged,f,prefix);
            check(next[4].hash==prefix[4].hash&&
                  unchanged.str().find(",record,")==std::string::npos,
                  "resumed archive exports only new records");
            // Reconstruct the actual segment framing with an empty
            // prior checkpoint, then replay against the resident owner.
            check(ew.tick>0,"archive fixture has a completed tick");
            std::ostringstream framed;
            framed<<"tick,kind,event,index,hash,payload\n";
            const history::Prefix empty{};
            for(unsigned i=0;i<history::kinds;++i)
                framed<<0<<','<<history::names[i]<<",boundary,0,"<<empty[i].hash<<",\n";
            framed<<journal.str();
            std::istringstream input(framed.str());
            check(history::equal(history::read_segment(input,0,ew.tick,empty),prefix),
                  "committed military history matches actual checkpoint prefix");
            auto altered=framed.str();
            const auto record=altered.find(",member,record,1,");
            check(record!=std::string::npos,"actual archive member row");
            const auto digest_end=altered.find(',',record+std::string(",member,record,1,").size());
            check(digest_end!=std::string::npos&&digest_end+1<altered.size(),
                  "actual archive member payload");
            altered[digest_end+1]=altered[digest_end+1]=='0'?'1':'0';
            rejects([&]{std::istringstream bad(altered);
                (void)history::read_segment(bad,0,ew.tick,empty);},
                "changed military archive payload cannot resume");
            auto wrong_start=empty;wrong_start[4].count=1;
            rejects([&]{std::istringstream bad(framed.str());
                (void)history::read_segment(bad,0,ew.tick,wrong_start);},
                "foreign military archive prefix cannot resume");
            auto forged=prefix;forged[4].hash^=1;
            rejects([&]{(void)history::write(nullptr,f,forged);},
                    "changed archived prefix cannot be silently replaced");
            forged=prefix;++forged[4].count;
            rejects([&]{(void)history::write(nullptr,f,forged);},
                    "truncated military history cannot be silently replaced");
        }
        auto forged_paid=f.deployments;
        ++forged_paid.members.front().duty_before;
        ++forged_paid.members.front().duty_after;
        check(!economic::reconciles_current(ew,forged_paid,f.war_effects),
              "internally consistent but invented paid labor rejected");
        namespace diplomacy=military::political;
        namespace strategic=military::strategic;
        const auto& proposal=f.strategic_decisions.history[d.decision-1];
        const auto source=proposal.pair/strategic::offices,target=proposal.pair%strategic::offices;
        check(food_council::reconcile(ew,f.knowledge,f.sites,f.farms,&eden),
              "actual governments reconciled after losses");
        const auto& first=food_council::at(f.farms,source);
        const auto& second=food_council::at(f.farms,target);
        const strategic::Consent ca{first.chair,first.since,first.formed,1,0};
        const strategic::Consent cb{second.chair,second.since,second.formed,1,0};
        const auto ra=strategic::peace_draw(ew.seed,d.decision,first.store,ca);
        const auto rb=strategic::peace_draw(ew.seed,d.decision,second.store,cb);
        diplomacy::Policy peace{
            static_cast<probability::BasisPoints>(10*std::min(999u,ra+1)),
            static_cast<probability::BasisPoints>(10*std::min(999u,rb+1)),0,0,60};
        military::consequences::Book missing{};
        check(!diplomacy::review(f.strategic_decisions,f.deployments,missing,
                  ew,f.knowledge,f.sites,f.farms,f.residences,0,peace,&eden),
              "no settlement from unapplied deployment");
        check(diplomacy::review(f.strategic_decisions,f.deployments,f.war_effects,
                  ew,f.knowledge,f.sites,f.farms,f.residences,0,peace,&eden)&&
              f.strategic_decisions.peace.size()==1&&
              diplomacy::valid(f.strategic_decisions,f.deployments,f.war_effects)&&
              strategic::valid(f.strategic_decisions,ew.seed,ew.tick,ew.next_citizen_id)&&
              !diplomacy::review(f.strategic_decisions,f.deployments,f.war_effects,
                  ew,f.knowledge,f.sites,f.farms,f.residences,0,peace,&eden),
              "one recorded bilateral decision for actual conflict");
        const bool agreed=ra<999&&rb<999;
        check(strategic::ceasefire(f.strategic_decisions,first.store,second.store,ew.tick)==agreed&&
              strategic::ceasefire(f.strategic_decisions,second.store,first.store,ew.tick)==agreed&&
              !strategic::ceasefire(f.strategic_decisions,first.store,second.store,ew.tick+60),
              "bilateral truce applies symmetrically and expires");
        {
            namespace mh=genesis::lab::military_history;
            auto retired=std::make_unique<integrated::State>(f);
            const auto prefix=mh::write(nullptr,*retired);
            check(!mh::retireable_proposals(*retired),
                  "same-tick strategic transaction cannot retire");
            ++retired->world.tick;
            if(agreed)check(!mh::retireable_proposals(*retired),
                            "active bilateral agreement pins complete transaction");
            retired->world.tick=ew.tick+60;
            std::ostringstream journal;
            journal<<"tick,kind,event,index,hash,payload\n";
            const mh::Prefix empty{};
            for(unsigned i=0;i<mh::kinds;++i)
                journal<<0<<','<<mh::names[i]<<",boundary,0,"<<empty[i].hash<<",\n";
            (void)mh::write(&journal,*retired);
            const auto outcome=static_cast<unsigned>(retired->war_effects.rows.front().effect);
            check(mh::compact_proposals(*retired,prefix)==1&&
                  retired->strategic_decisions.history.empty()&&retired->strategic_decisions.peace.empty()&&
                  retired->deployments.records.empty()&&retired->deployments.members.empty()&&
                  retired->war_effects.records.empty()&&retired->war_effects.rows.empty()&&
                  retired->war_effects.retired_outcomes[outcome]==1&&
                  mh::equal(mh::write(nullptr,*retired),prefix),
                  "complete expired strategic event retires all dependent series without digest loss");
            auto proof=std::make_unique<mh::EventProof>();
            proof->target=mh::retired_cursors(*retired);proof->seed=ew.seed;
            proof->next_id=ew.next_citizen_id;proof->checkpoint_tick=retired->world.tick;
            mh::ProposalProof proposals{};proposals.target=retired->strategic_decisions.retired;
            proposals.seed=ew.seed;proposals.next_id=ew.next_citizen_id;
            std::istringstream input(journal.str());
            check(mh::equal(mh::read_segment(input,0,retired->world.tick,empty,nullptr,&proposals,proof.get()),prefix)&&
                  proposals.matches(retired->strategic_decisions)&&proof->matches(*retired),
                  "retired paid event, consent and outcomes replay from exact archived bytes");
            storage::Writer encoded;c::fields(encoded,*retired);
            auto decoded=std::make_unique<c::Snapshot>();
            storage::Reader reader{encoded.bytes,0,encoded.bytes.size()};c::fields(reader,*decoded);
            check(reader.pos==encoded.bytes.size()&&proof->matches(*decoded),
                  "retired transaction cursors and outcome totals round-trip");
            ++decoded->war_effects.retired_outcomes[outcome];
            check(!proof->matches(*decoded),"forged lifetime outcome total rejected");
        }
        storage::Writer out;c::fields(out,f);
        auto saved=std::make_unique<c::Snapshot>();
        storage::Reader in{out.bytes,0,out.bytes.size()};c::fields(in,*saved);
        check(in.pos==out.bytes.size()&&effects::valid(saved->war_effects,saved->deployments,ew.seed),
              "actual consequence records round-trip");
        check(strategic::valid(saved->strategic_decisions,ew.seed,ew.tick,ew.next_citizen_id)&&
              diplomacy::valid(saved->strategic_decisions,saved->deployments,saved->war_effects)&&
              saved->strategic_decisions.peace.size()==1,"political settlement round-trip");
        saved->strategic_decisions.peace.front().a.roll=
            (saved->strategic_decisions.peace.front().a.roll+1)%1000;
        check(!strategic::valid(saved->strategic_decisions,ew.seed,ew.tick,ew.next_citizen_id),
              "forged political consent rejected");
        saved->war_effects.rows.front().roll=(saved->war_effects.rows.front().roll+1)%1000;
        check(!effects::valid(saved->war_effects,saved->deployments,ew.seed),"forged consequence rejected");
    }
    const auto retained_first=farms.council;
    auto& first_leader=w.descendants[0];
    check(mandate::decide(w,state->knowledge,sites,farms,state->residences,
                         first_leader,0,1,&eden)&&
          !mandate::authorized(w,state->knowledge,sites,farms,state->residences,
                               first_leader,0,&eden)&&
          !mandate::decide(w,state->knowledge,sites,farms,state->residences,
                           first_leader,0,999,&eden),
          "recorded refusal cannot reroll the same term");
    // A structurally valid and seed-consistent refusal cannot claim a
    // different chair in the current term, even though it grants no power.
    auto forged_refusal=farms.council;
    auto& forged_vote=forged_refusal.military;
    for(std::uint64_t id=4;id<100;++id){
        const auto roll=mandate::draw(w.seed,forged_vote.organization,id,
                                      forged_vote.term,forged_vote.serial);
        if(id!=farms.council.chair&&roll>=forged_vote.winning_faces){
            forged_vote.chair=id;forged_vote.roll=roll;break;
        }
    }
    check(forged_vote.chair!=farms.council.chair&&
          mandate::replay(forged_vote,w.seed)&&
          !mandate::approved(forged_vote)&&
          !food_council::valid(forged_refusal,w.tick),
          "seed-consistent refusal with forged current chair rejected");
    farms.council=retained_first;
    const auto issued=second.military;
    // Round-trip the actual shared economy field codec without needing
    // an unrelated artificial founding selection in this focused fixture.
    storage::Writer out;c::fields(out,*state);
    auto saved=std::make_unique<c::Snapshot>();
    storage::Reader in{out.bytes,0,out.bytes.size()};c::fields(in,*saved);
    const auto& decoded=saved->farms.extra_councils[0].military;
    check(in.pos==out.bytes.size()&&decoded.serial==issued.serial&&
          decoded.roll==issued.roll&&decoded.decided==issued.decided&&
          mandate::replay(decoded,w.seed),"actual mandate fields survive codec");
    auto forged=decoded;forged.roll=(forged.roll+1)%1000;
    check(!mandate::replay(forged,w.seed),"forged decision roll rejected");
    // Remove and restore the actual staffed field. This ends the council
    // term; its historical decision cannot authorize the new term.
    ++w.tick;farms.roles[1].manager=0;
    check(food_council::reconcile(w,state->knowledge,sites,farms,nullptr)&&
          !second.chair&&second.military.revoked==w.tick,"vacancy revokes military authority");
    ++w.tick;farms.roles[1].manager=manager;
    check(food_council::reconcile(w,state->knowledge,sites,farms,nullptr)&&
          second.chair==leader.id&&!mandate::authorized(w,state->knowledge,sites,farms,
              state->residences,leader,1,&eden),"returning chair cannot revive old mandate");
    // Return the controlled fixture to its prior institutional counters
    // for the already existing unrelated trade/succession assertions.
    second=retained_second;
    w.seed=previous_seed;
    // Release the temporary actual housing fixture before the existing
    // succession and collapse fixture moves the councils.
    state->residences.beds[construction::hut][0]={};
    ++state->residences.departed;
    sites.sites[construction::hut]={};
    state->shelter_conditions[construction::hut]={};
    // Restore the remote fixture before testing independent dissolution.
    place(construction::store_slot(1),width+41,7);
    place(construction::field_slot(1),width+40,5);
    w.descendants[2].x=40;w.descendants[3].x=41;
    ++w.tick;w.descendants[0].x=60;
    check(food_council::reconcile(w,state->knowledge,sites,farms,nullptr)&&
          !farms.council.chair&&!farms.council.store&&!farms.council.fields&&
          farms.council.ended==1&&farms.council.last_store==1&&
          second.chair==6&&second.coordinated==1&&second.ended==0,
          "one council dissolves without disturbing another");
    check(polity::identity(sites,farms,0)==1&&
          !polity::authorizes(w,sites,farms,state->residences,w.descendants[0],1)&&
          polity::authorizes(w,sites,farms,state->residences,w.descendants[3],7),
          "vacant leadership preserves settlement identity but not authority");
    check(!food_council::trade_authority(w,state->knowledge,sites,farms,0,1,nullptr).source,
          "vacancy cannot authorize bilateral exchange");
    check(!food_council::active_compact(w,state->knowledge,sites,farms,0,1,nullptr)&&
          farms.market.relations[food_barter::pair_index(0,1)].exchanges==1,
          "vacancy ends consent but preserves trade history");
    // A real qualified replacement at the same workplace inherits only
    // that office, never the previous chair's personal trade consent.
    ++w.tick;w.descendants[4].x=2;w.descendants[4].y=1;
    farms.storekeeper.manager=7;
    check(food_council::reconcile(w,state->knowledge,sites,farms,nullptr)&&
          farms.council.chair==7&&farms.council.store==1&&
          farms.council.formed==2&&farms.council.ended==1&&
          polity::authorizes(w,sites,farms,state->residences,w.descendants[4],1)&&
          !food_council::active_compact(w,state->knowledge,sites,farms,0,1,nullptr),
          "successor inherits stable settlement not expired personal agreement");
    // Test a real scheduled global collapse with the two staffed councils.
    event_spectrum::Proposal p{};
    for(std::uint64_t seed=1;seed<2000000;++seed){
        p=event_spectrum::schedule(seed,21);
        if(civilization_collapse::admitted(p)&&unsigned(p.severity)==10&&
           !civilization_collapse::admitted(event_spectrum::schedule(seed,20))&&
           !civilization_collapse::admitted(event_spectrum::schedule(seed,22))){
            w.seed=seed;break;
        }
    }
    check(civilization_collapse::admitted(p)&&unsigned(p.severity)==10&&
          event_spectrum::same(p,event_spectrum::schedule(w.seed,21)),
          "actual global collapse seed");
    w.tick=p.tick-1;
    check(food_council::reconcile(w,state->knowledge,sites,farms,nullptr)&&
          farms.council.chair==7&&second.chair==6,"councils active before event");
    const auto formed=farms.council.formed,ended=farms.council.ended;
    const auto trade_count=farms.market.relations[food_barter::pair_index(0,1)].exchanges;
    w.tick=p.tick;
    check(!polity::authorizes(w,sites,farms,state->residences,w.descendants[4],1)&&
          !food_council::trade_authority(w,state->knowledge,sites,farms,0,1,nullptr).source,
          "stale authority cannot act on the activation tick");
    check(food_council::reconcile(w,state->knowledge,sites,farms,nullptr)&&
          !farms.council.chair&&!second.chair&&farms.council.ended==ended+1&&
          farms.council.formed==formed&&polity::identity(sites,farms,0)==1,
          "actual council owners vacate but physical settlement identity survives");
    w.tick=p.tick+ticks_per_year-1;
    check(food_council::reconcile(w,state->knowledge,sites,farms,nullptr)&&
          !farms.council.chair&&!second.chair,"collapse survives annual rollover");
    ++w.tick;
    check(food_council::reconcile(w,state->knowledge,sites,farms,nullptr)&&
          farms.council.chair==7&&second.chair==6&&farms.council.formed==formed+1&&
          farms.market.relations[food_barter::pair_index(0,1)].exchanges==trade_count,
          "ordinary staffed-workplace authority reforms after expiry, history conserved");
    check(!food_council::active_compact(w,state->knowledge,sites,farms,0,1,nullptr),
          "expired trade consent cannot reactivate under new terms");
    // The original chair returns. Reuse the real earlier trade receipt,
    // rather than writing a synthetic consent record.
    ++w.tick;w.descendants[0].x=2;farms.storekeeper.manager=3;
    check(food_council::reconcile(w,state->knowledge,sites,farms,nullptr)&&
          farms.council.chair==3&&second.chair==6,
          "original two chair identities restored");
    const auto& prior=farms.market.relations[food_barter::pair_index(0,1)];
    check(prior.first_chair==farms.council.chair&&prior.second_chair==second.chair&&
          prior.last_tick<farms.council.since&&
          !food_council::active_compact(w,state->knowledge,sites,farms,0,1,nullptr),
          "identical chair IDs cannot revive a pre-collapse compact");
    for(unsigned level=1;level<=10;++level){
        auto local=event_spectrum::classify(10,10,level);local.year=21;local.tick=p.tick;
        const auto center=spectrum_impact::center(w.seed,21);
        unsigned covered=0;
        for(unsigned tile=0;tile<unsigned(width)*height;++tile)
            covered+=civilization_collapse::affects(local,w.seed,p.tick,tile);
        check(covered&&(level!=10||covered==unsigned(width)*height)&&
              civilization_collapse::affects(local,w.seed,p.tick,center)&&
              !civilization_collapse::affects(local,w.seed,p.tick+ticks_per_year,center),
              "every D10 magnitude has a bounded, expiring footprint");
    }
}
static void check_polluted_drink_exposure(){
    auto w=std::make_unique<World>();
    auto waste=std::make_unique<pollution::Ledger>();
    w->tick=59;w->descendant_count=1;w->next_citizen_id=4;
    w->surface_rules=physical_surface_rules_id;
    auto& c=w->descendants[0];c.id=3;c.health=100;c.x=1;c.y=1;
    c.thirst=20;c.diseases[0].resistance=0;
    const unsigned tile=width+1;
    auto& source=w->tiles[tile];source.surface=Surface::land;source.water_body_id=0;
    source.water=4;
    {
        pollution_exposure::Scope scope{*w,*waste,nullptr};
        check(consume_resource(*w,c,1,1,true),"clean drink debit");
        ++w->tick;
        check(!pollution_exposure::present(*w),"clean water must not create pollution exposure");
    }
    w->tick=59;waste->burden[tile]=3;
    {
        founder_policy::Sanctuary sanctuary{};
        sanctuary.x=1;sanctuary.y=1;sanctuary.columns=1;sanctuary.rows=1;
        pollution_exposure::Scope scope{*w,*waste,&sanctuary};
        check(consume_resource(*w,c,1,1,true),"sanctuary fixture debit");
        ++w->tick;
        check(!pollution_exposure::present(*w),"sanctuary exposure rejected");
    }
    w->tick=59;
    {
        pollution_exposure::Scope scope{*w,*waste,nullptr};
        check(consume_resource(*w,c,1,1,true),"actual polluted water debit");
        ++w->tick;
        const auto observed=pollution_exposure::get(*w,2,c);
        check(observed.actor==3&&observed.tile==tile&&observed.burden==3&&
              observed.before==2&&observed.after==1,"exact polluted drink provenance");
        bool seeded=false;
        for(std::uint64_t seed=0;seed<100000;++seed){
            Rng rng{seed};std::uint32_t roll{};
            rng.bounded(disease_introduction::faces,roll);
            if(roll<100){w->streams[disease_events].state=seed;seeded=true;break;}
        }
        check(seeded,"deterministic disease fixture roll");
        advance_diseases(*w,true);
        check(c.diseases[0].illness==disease_rules[0].duration&&
              !c.diseases[1].illness&&waste->burden[tile]==3&&source.water==1,
              "shared fictional water strain exposure without stock mutation");
    }
    check(!pollution_exposure::present(*w),"transient exposure cannot leak across ticks");
}
static void check_unified_food_preservation(){
    auto w=std::make_unique<World>();auto k=std::make_unique<discovery::State>();
    w->tick=20*ticks_per_year;w->descendant_count=1;w->next_citizen_id=4;
    auto& c=w->descendants[0];c.id=3;c.health=100;c.x=1;c.y=1;
    c.personality.fill(50);c.birth_personality=c.personality;
    w->surface_rules=physical_surface_rules_id;
    auto& tile=w->tiles[width+1];tile.surface=Surface::land;tile.food=100;
    auto* holder=discovery::insert_holder(*k,3);
    check(holder!=nullptr,"actual food worker");
    k->community_count=2;k->communities[0].id=1;k->communities[1].id=2;
    holder->community=0;holder->known=discovery::tech_bit(discovery::food_storage);
    auto* remote=discovery::reserve_annual(*k,1,discovery::food_storage);
    auto* local=discovery::reserve_annual(*k,0,discovery::food_storage);
    check(remote&&local,"food preservation retained records");
    remote->level=remote->historical_max=5;
    construction::State sites{};
    auto& site=sites.sites[construction::store];
    site.stage=construction::Stage::complete;site.tile=width+1;site.started=1;site.finished=2;
    storage::State reserve{};reserve.target=10;reserve.refilling=true;
    work_accident::Capture capture;
    const auto original=w->tick;
    check(storage::deposit(*w,sites,reserve,c,k.get())&&reserve.lots.expiry[0]==original+240,
          "remote knowledge cannot grant preservation");
    ++w->tick;local->level=local->historical_max=5;
    check(storage::deposit(*w,sites,reserve,c,k.get())&&reserve.lots.expiry[1]==w->tick+241&&
          reserve.lots.expiry[0]==original+240&&tile.food==98&&reserve.deposited==2,
          "actual local knowledge extends only new paid batch");
    local->level=0;
    ++w->tick;
    check(storage::deposit(*w,sites,reserve,c,k.get())&&reserve.lots.expiry[2]==w->tick+240&&
          tile.food==97&&storage::valid(reserve),
          "lost capability returns new deposits to baseline without resetting old food");
    storage::spoil(original+242,reserve);
    check(!reserve.balance&&reserve.spoiled==3&&storage::valid(reserve),
          "one compaction expires all actual due portions");
    auto corrupt=reserve;corrupt.deposited=0;corrupt.withdrawn=UINT64_MAX;corrupt.spoiled=1;
    check(!storage::valid(corrupt),"overflowing forged food ledger refused");
}
static void check_military_labor(){
    auto w=std::make_unique<World>();
    w->tick=20*ticks_per_year;w->descendant_count=1;w->next_citizen_id=4;
    auto& c=w->descendants[0];c.id=3;c.health=100;c.x=1;c.y=1;
    // Controlled service candidate only. Canonical admission stays closed.
    check(military::service::enlist(c.military_service,c.id,c.birth_tick,w->tick,1,0,
        []() noexcept{return true;}),"service candidate fixture");
    check(!military::service::runtime_admitted(c.military_service),"unqualified enlistment rejected");
    unsigned debits=0;
    const auto actual=[&]() noexcept{++debits;return true;};
    {
        project_labor::Scope scope;
        check(!military::labor::credit(*w,c,true,nullptr,actual)&&!debits,
              "duty without actual rations rejected");
    }
    // Collect both portions through the actual existing supply owner.
    auto waste=std::make_unique<pollution::Ledger>();
    auto& source=w->tiles[width+1];source.surface=Surface::land;
    w->surface_rules=physical_surface_rules_id;
    source.food=40;source.water=40;c.hunger=6;c.thirst=0;
    check(!founder_policy::may_work(c,w->tick),"active service cannot staff a civilian workplace");
    {
        pollution_exposure::Scope scope{*w,*waste,nullptr};
        source.surface=Surface::ocean;source.water_body_id=1;
        check(!portable::gather(*w,c,false)&&source.water==40&&!c.carried.water,
              "ocean stock cannot become a potable ration");
        source.surface=Surface::river;
        check(!portable::gather(*w,c,false)&&source.water==40&&!c.carried.water,
              "unqualified raw surface water cannot become a potable ration");
        source.surface=Surface::land;source.water_body_id=0;
    }
    {
        pollution_exposure::Scope scope{*w,*waste,nullptr};
        check(portable::gather(*w,c)&&c.carried.water==1&&source.water==39,
              "actual water ration debit");
    }
    ++w->tick;c.action=Action::idle;
    {
        pollution_exposure::Scope scope{*w,*waste,nullptr};
        check(portable::gather(*w,c)&&c.carried.food==1&&source.food==39,
              "actual food ration debit");
    }
    ++w->tick;c.action=Action::idle;
    check(portable::valid_ledger(*w)&&portable::ration_ready(c,w->tick)&&
          !portable::ration_ready(c,c.carried.food_until),
          "conserved ration readiness and expiry");
    check(!military::labor::credit(*w,c,true,nullptr,actual)&&!debits,
          "service outside action ownership rejected");
    {
        project_labor::Scope scope;
        check(project_labor::blocked(*w,c.id),"active service excludes civilian projects");
        scope.reserve(*w,c.id);
        check(!military::labor::credit(*w,c,true,nullptr,actual)&&!debits,
              "reserved action cannot be spent on duty");
    }
    {
        project_labor::Scope scope;
        check(!career::registry::admit_paid_task(career::registry::Role::farmer,c,w->tick,actual),
              "active service excludes paid civilian work");
        const auto prior=c.military_service.prior_occupation;
        c.military_service.prior_occupation=UINT16_MAX;
        check(!military::labor::credit(*w,c,true,nullptr,actual)&&!debits&&
              !c.military_service.training,"invalid prior occupation cannot spend physical duty");
        c.military_service.prior_occupation=prior;
        const auto first=c.military_service.first_enlisted;
        c.military_service.first_enlisted=w->tick+1;
        check(!military::labor::credit(*w,c,true,nullptr,actual)&&!debits,
              "future service origin refused before callback");
        c.military_service.first_enlisted=first;
        check(!military::labor::credit(*w,c,true,nullptr,[]() noexcept{return false;}),
              "failed duty does not credit time");
        check(military::labor::credit(*w,c,true,nullptr,actual)&&debits==1&&
              c.military_service.training==1&&valid_military_service(c,w->tick),
              "actual service spends one shared action");
        check(c.carried.food==1&&c.carried.water==1&&portable::valid_ledger(*w),
              "duty never duplicates ordinary consumption");
        check(!military::labor::credit(*w,c,false,nullptr,actual)&&debits==1,
              "no second duty this tick");
        check(military::service::end(c.military_service,w->tick,military::service::Status::demobilized)&&
              !civilian_work_available(c,w->tick)&&civilian_work_available(c,w->tick+1),
              "demobilization does not refund spent time");
    }
}
static void check_world_shattering_disaster(){
    auto w=std::make_unique<World>();
    auto batch=std::make_unique<spectrum_disaster::Batch>();
    event_spectrum::Proposal p{};
    for(std::uint64_t seed=1;seed<2000000;++seed){
        p=event_spectrum::schedule(seed,1);
        if(spectrum_disaster::admitted(p)){w->seed=seed;break;}
    }
    check(w->seed&&spectrum_disaster::admitted(p),"seeded global asteroid fixture");
    w->tick=p.tick;w->descendant_count=3;w->next_citizen_id=6;
    founder_policy::Sanctuary eden{0,0,1,1};
    for(unsigned i=0;i<3;++i){
        auto& c=w->descendants[i];c.id=i+3;c.health=80;c.x=1;c.y=1;
    }
    w->descendants[0].x=0;w->descendants[0].y=0;
    auto invalid_eden=eden;invalid_eden.columns=2;
    check(!spectrum_disaster::apply(*w,p,invalid_eden,*batch)&&
          !batch->tick&&!batch->size&&!w->archive_count&&w->descendant_count==3,
          "invalid expanded sanctuary must not suppress disaster exposure");
    const unsigned expected=unsigned(spectrum_disaster::draw(w->seed,1,4)<990)+
                            unsigned(spectrum_disaster::draw(w->seed,1,5)<990);
    check(spectrum_disaster::apply(*w,p,eden,*batch)&&batch->size==3&&
          batch->rows[0].protected_target&&batch->rows[0].roll==1000&&
          w->archive_count==expected&&w->descendant_count==3-expected&&
          w->descendants[0].id==3&&w->descendants[0].health==80&&
          !batch->rows[0].experience.valid&&!w->descendants[0].personality_sequence,
          "actual disaster mortality and sanctuary protection");
    for(std::size_t i=0;i<w->archive_count;++i)
        check(w->archive[i].cause==DeathCause::disaster&&
              w->archive[i].death_tick==w->tick&&!w->archive[i].citizen.health,
              "shared attributed archive");
    check(!spectrum_disaster::apply(*w,p,eden,*batch),"duplicate batch rejected");
}
static void check_late_parenthood_archive(){
    namespace d=personality_development;
    auto w=std::make_unique<World>();
    w->tick=20*ticks_per_year;w->seed=42;w->descendant_count=3;w->next_citizen_id=6;
    for(unsigned i=0;i<3;++i){
        auto& c=w->descendants[i];c.id=3+i;c.health=100;
        c.personality.fill(50);c.birth_personality=c.personality;
    }
    auto& child=w->descendants[2];child.birth_tick=w->tick;child.parent1=3;child.parent2=4;
    d::parenthood::Batch receipts{};
    for(unsigned i=0;i<2;++i){
        auto& parent=w->descendants[i];
        const d::Exposure source{parent.id,d::parenthood::source_tag|child.id,w->tick,1,
            d::Experience::parenthood,d::parenthood::significance,true,d::Impact::personal};
        receipts[i]=d::resolve(d::project(parent),source,d::event_roll(w->seed,parent.id,source.event_id));
        check(receipts[i].valid,"actual shared personality resolver");
        parent.personality=receipts[i].after;parent.personality_tick=w->tick;parent.personality_sequence=1;
    }
    auto& dead=w->descendants[0];
    dead.health=0;archive_death(*w,dead,DeathCause::accident);
    w->descendants[0]=w->descendants[1];w->descendants[1]=child;
    w->descendants[2]={};--w->descendant_count;
    check(lab::parenthood_audit::complete(*w,5,receipts.data(),2),
          "late archived parent retains committed experience");
    check(!lab::parenthood_audit::complete(*w,5,receipts.data()+1,1),
          "missing late parent receipt refused");
    w->archive[0].cause=DeathCause::parental_childbirth;
    check(!lab::parenthood_audit::complete(*w,5,receipts.data(),2)&&
          lab::parenthood_audit::complete(*w,5,receipts.data()+1,1),
          "pre-parenthood mortality is not a late experience");
}
static void check_disaster_personality(){
    auto w=std::make_unique<World>();
    auto batch=std::make_unique<spectrum_disaster::Batch>();
    event_spectrum::Proposal proposal{};
    for(std::uint64_t seed=1;seed<2000000;++seed){
        auto p=event_spectrum::schedule(seed,1);
        if(spectrum_disaster::admitted(p)){w->seed=seed;proposal=p;break;}
    }
    check(w->seed!=0,"no admitted disaster fixture");
    std::uint64_t survivor=3;
    while(survivor<10000&&spectrum_disaster::draw(w->seed,1,survivor)<990)++survivor;
    check(survivor<10000,"no seeded survivor in fixture bound");
    w->tick=proposal.tick;w->descendant_count=1;w->next_citizen_id=survivor+1;
    auto& c=w->descendants[0];c.id=survivor;c.health=100;c.x=1;c.y=1;
    c.personality.fill(50);c.birth_personality=c.personality;
    const auto natal=c.birth_personality;
    founder_policy::Sanctuary eden{0,0,1,1};
    check(spectrum_disaster::apply(*w,proposal,eden,*batch)&&batch->size==1&&
          batch->rows[0].experience.valid&&c.personality_sequence==1&&
          c.personality_tick==w->tick&&c.birth_personality==natal&&
          c.personality==batch->rows[0].experience.after&&
          spectrum_disaster::prior_disaster(batch.get(),c,w->tick),
          "actual direct survivor must receive one shared personality experience");
    ++c.personality_sequence;
    check(!spectrum_disaster::prior_disaster(batch.get(),c,w->tick),
          "same disaster cannot authorize a duplicate later experience");
}
static void check_disaster_extinction_recovery(){
    // Use the real founding transaction and seeded asteroid schedule.
    // Find a legal all-fatal outcome, not a fabricated mortality receipt.
    std::unique_ptr<integrated::Simulation> sim;
    event_spectrum::Proposal proposal{};
    for(std::uint64_t seed=1;seed<2000000;++seed){
        const auto p=event_spectrum::schedule(seed,1);
        if(!spectrum_disaster::admitted(p))continue;
        bool all=true;
        for(unsigned i=0;i<genesis_cohort_size;++i)
            all&=spectrum_disaster::draw(seed,1,3+i)<spectrum_disaster::winning_faces;
        if(!all)continue;
        auto candidate=std::make_unique<integrated::Simulation>();
        if(!candidate->create(seed)||candidate->state().world.seed!=seed)continue;
        proposal=p;sim=std::move(candidate);break;
    }
    check(bool(sim),"no admitted seeded extinction fixture");
    auto world=std::make_unique<World>(sim->state().world);
    auto garden_state=sim->state().garden;
    auto batch=std::make_unique<spectrum_disaster::Batch>();
    world->tick=proposal.tick;
    const auto next=world->next_citizen_id;
    check(world->descendant_count==genesis_cohort_size&&valid_population(*world),
          "invalid actual founder cohort");
    check(spectrum_disaster::apply(*world,proposal,garden_state.sanctuary,*batch)&&
          !world->descendant_count&&world->archive_count==genesis_cohort_size&&
          batch->size==genesis_cohort_size,"disaster did not archive entire mortal cohort");
    for(std::size_t i=0;i<batch->size;++i)
        check(!batch->rows[i].after&&world->archive[i].cause==DeathCause::disaster&&
              world->archive[i].citizen.id==batch->rows[i].id,
              "extinction receipts and actual death archive disagree");
    check(garden::complete_integrated_tick(*world,garden_state)&&
          garden_state.genesis_count==2&&garden_state.last_genesis_id==next&&
          garden_state.last_genesis_tick==world->tick&&
          world->next_citizen_id==next+genesis_cohort_size&&
          world->descendant_count==genesis_cohort_size&&
          world->archive_count==genesis_cohort_size&&
          valid_population(*world)&&garden::valid_for_world(*world,garden_state),
          "actual disaster extinction did not commit new generation");
    check(garden::complete_integrated_tick(*world,garden_state)&&
          garden_state.genesis_count==2&&world->next_citizen_id==next+genesis_cohort_size,
          "living replacement generation must prevent another creation");
}
static void check_spectrum_stock_impact(){
    auto w=std::make_unique<World>();
    auto state=std::make_unique<exceptional::State>();
    event_spectrum::Proposal p{};
    for(std::uint64_t seed=1;seed<2000000;++seed){
        p=event_spectrum::schedule(seed,1);
        if(p.face==1&&spectrum_impact::admitted(p)&&p.severity==event_spectrum::Severity::threat){w->seed=seed;break;}
    }
    check(w->seed&&spectrum_impact::admitted(p),"seeded asteroid threat fixture");
    w->tick=p.tick;
    const auto tile=spectrum_impact::center(w->seed,1);
    founder_policy::Sanctuary sanctuary{};
    sanctuary.x=tile%width;sanctuary.y=tile/width;sanctuary.columns=1;sanctuary.rows=1;
    for(auto& t:w->tiles){t.food=100;t.wood=80;}
    unsigned eligible=0;
    impact_stock::each({tile,2,50},[&](std::size_t i) noexcept{eligible+=i!=tile;});
    exceptional::Event e{};
    check(exceptional::advance(*w,*state,e,&sanctuary)&&
          e.kind==exceptional::Kind::spectrum_stock_impact&&state->events==1&&
          e.food_lost==5*eligible&&e.wood_lost==4*eligible&&!e.delivered&&
          w->tiles[tile].food==100&&w->tiles[tile].wood==80&&
          exceptional::valid_for_seed(*state,w->seed,w->tick),
          "actual impact conserves stock and excludes Eden");
    std::uint64_t receipt_food=0,receipt_wood=0;unsigned protected_rows=0;
    for(unsigned i=0;i<e.impact.size;++i){
        const auto& row=e.impact.rows[i];
        check(row.food_after==w->tiles[row.tile].food&&row.wood_after==w->tiles[row.tile].wood&&
              row.protected_tile==(row.tile==tile),"actual footprint receipt");
        receipt_food+=row.food_before-row.food_after;receipt_wood+=row.wood_before-row.wood_after;
        protected_rows+=row.protected_tile;
    }
    check(e.impact.size==eligible+1&&protected_rows==1&&receipt_food==e.food_lost&&
          receipt_wood==e.wood_lost,"tile receipts reconcile actual aggregate");
    const auto food=state->food_lost;
    check(exceptional::advance(*w,*state,e,&sanctuary)&&e.kind==exceptional::Kind::none&&
          state->events==1&&state->food_lost==food,"impact executes once");
}
static void check_expanded_asteroid_stock(){
    using S=event_spectrum::Severity;
    // Both families execute the same conserved physical transaction;
    // all ten magnitudes and all three footprint scopes are exercised.
    for(unsigned face:{1u,8u})for(unsigned level=1;level<=10;++level){
        const auto severity=static_cast<S>(level);
        auto w=std::make_unique<World>();
        auto state=std::make_unique<exceptional::State>();
        auto event=std::make_unique<exceptional::Event>();
        event_spectrum::Proposal p{};
        for(std::uint64_t seed=1;seed<2000000;++seed){
            p=event_spectrum::schedule(seed,1);
            if(p.face==face&&spectrum_impact::admitted(p)&&p.severity==severity){w->seed=seed;break;}
        }
        check(w->seed!=0,"seeded expanded asteroid fixture");
        w->tick=p.tick;const auto center=spectrum_impact::center(w->seed,1);
        founder_policy::Sanctuary eden{static_cast<std::uint16_t>(center%width),
            static_cast<std::uint16_t>(center/width),1,1};
        for(auto& t:w->tiles){t.food=100;t.wood=80;}
        const auto area=spectrum_impact::footprint(center,severity);
        std::array<bool,std::size_t(width)*height> affected_tiles{};
        unsigned affected=0;
        impact_stock::each(area,[&](std::size_t i) noexcept {
            if(i!=center){affected_tiles[i]=true;++affected;}
        });
        auto invalid=eden;invalid.columns=2;
        impact_stock::Loss loss{};
        check(!spectrum_impact::apply(*w,p,&invalid,state->food_lost,state->wood_lost,loss,event->impact)&&
              !event->impact.size&&!state->food_lost,"expanded Eden refused before stock mutation");
        check(exceptional::advance(*w,*state,*event,&eden)&&event->impact.size==affected+1&&
              event->food_lost==5*level*affected&&event->wood_lost==4*level*affected&&
              !event->delivered&&exceptional::valid_for_seed(*state,w->seed,w->tick),
              "actual expanded scope conserved");
        for(unsigned i=0;i<w->tiles.size();++i){
            const bool debit=affected_tiles[i];
            check(w->tiles[i].food==(debit?100-5*level:100)&&w->tiles[i].wood==(debit?80-4*level:80),
                  "actual map differs from selected footprint");
        }
        const auto lost=state->food_lost;
        check(exceptional::advance(*w,*state,*event,&eden)&&!event->impact.size&&
              state->events==1&&state->food_lost==lost,"no repeat or stale visible receipt");
    }
}
static void check_annual_disease_owner(){
    namespace s=event_spectrum;
    for(unsigned face:{4u,5u}){
        for(unsigned gate=1;gate<10;++gate)
            check(!annual_disease::admitted(s::classify(face,gate)),
                  "show-only disease is never admitted");
        for(unsigned level=1;level<=10;++level){
            const auto p=s::classify(face,10,level);
            check(annual_disease::admitted(p)&&annual_disease::strain(p)==face-4&&
                  annual_disease::modifier(p)==level*10,
                  "each activated severity reaches existing strain owner");
        }
        auto w=std::make_unique<World>();initialize(*w,42);
        s::Proposal p{};
        for(std::uint64_t seed=1;seed<2000000;++seed){
            p=s::schedule(seed,1);
            if(p.face==face&&unsigned(p.severity)>=2){w->seed=seed;break;}
        }
        check(p.face==face&&unsigned(p.severity)>=2,"actual annual disease seed");
        w->tick=(p.tick+59)/60*60;w->descendant_count=4;w->next_citizen_id=7;
        const founder_policy::Sanctuary eden{0,0,1,1};
        for(unsigned i=0;i<4;++i){
            auto& c=w->descendants[i];c.id=3+i;c.birth_tick=1;c.health=100;
            c.parent1=3;c.parent2=4;c.x=i==0?0:10+i;c.y=i==0?0:10;
            c.diseases[face-4].resistance=0;
        }
        w->descendants[1].diseases[face-4].immunity=2;
        // Choose a deterministic disease stream with an actual first
        // successful exposure; retain normal gate behavior on this pulse.
        if(w->tick%3600){
            for(std::uint64_t seed=1;seed<10000;++seed){
                Rng rng{seed};std::uint32_t raw{};rng.bounded(10000,raw);
                if(raw<2000*unsigned(p.severity)/10){
                    w->streams[disease_events].state=seed;break;
                }
            }
        }
        check(annual_disease::due(w->seed,w->tick).tick==p.tick&&
              !annual_disease::admitted(annual_disease::due(w->seed,w->tick+60)),
              "one scheduled introduction pulse only");
        check(advance_diseases(*w,true,nullptr,&eden)&&
              !w->descendants[0].diseases[face-4].illness&&
              !w->descendants[1].diseases[face-4].illness,
              "Eden and existing immunity excluded from annual exposure");
        if(w->tick%3600)
            check(w->descendants[2].diseases[face-4].illness==disease_rules[face-4].duration,
                  "actual annual exposure creates ordinary illness episode");
    }
}
static void check_disease_magnitude(){
    using namespace disease_magnitude;
    for(const auto& rule:disease_rules){
        unsigned sum=0,previous=0;
        for(unsigned level=1;level<=10;++level){
            const auto damage=pulse_damage(rule.damage,level);
            check(damage>previous,"distinct ten disease pulse damage levels");
            sum+=damage;previous=damage;
        }
        check(sum==10*rule.damage,"mean fictional base damage preserved");
        for(unsigned remaining=rule.duration;remaining;--remaining){
            std::uint64_t onset{};
            const auto pulse=600+std::uint64_t(rule.duration-remaining+1)*interval;
            check(onset_at(pulse,rule.duration,remaining,onset)&&onset==600,
                  "recover the same episode identity from persisted countdown");
        }
    }
    auto w=std::make_unique<World>();initialize(*w,42);
    w->descendant_count=1;w->next_citizen_id=4;
    auto& c=w->descendants[0];c.id=3;c.birth_tick=1;c.health=100;
    c.x=10;c.y=10;c.hunger=0;c.thirst=0;
    w->tick=600;c.diseases[0].illness=disease_rules[0].duration;
    const auto level=severity(w->seed,c.id,0,600);
    const auto damage=pulse_damage(disease_rules[0].damage,level);
    const auto stream=w->streams[disease_events].state;
    w->tick+=60;
    check(advance_diseases(*w,true)&&c.health==100-damage&&
          c.diseases[0].illness==disease_rules[0].duration-1&&
          w->streams[disease_events].state==stream,
          "actual disease pulse uses episode magnitude without shifting infection RNG");
    w->tick+=60;
    check(advance_diseases(*w,true)&&c.health==100-2*damage&&
          c.diseases[0].illness==disease_rules[0].duration-2,
          "second pulse retains exact same severity");
}
static void check_negotiated_water_custody(){
    namespace lc=local_conflict;
    auto w=std::make_unique<World>();initialize(*w,42);
    auto waste=std::make_unique<pollution::Ledger>();
    constexpr auto tick=20*ticks_per_year;
    w->tick=tick-1;w->descendant_count=2;w->next_citizen_id=5;
    for(unsigned i=0;i<2;++i){
        auto& c=w->descendants[i];c.id=3+i;c.birth_tick=1;c.health=100;
        c.x=10;c.y=10;c.thirst=25+i;c.personality.fill(50);
    }
    constexpr auto tile=10*width+10;
    // Deliberately use a known physical land patch, not whichever terrain
    // the founding seed happened to generate at these coordinates.
    w->surface_rules=physical_surface_rules_id;
    for(unsigned t:{unsigned(tile),unsigned(tile-1),unsigned(tile+1),
                    unsigned(tile-width),unsigned(tile+width)}){
        w->tiles[t].surface=Surface::land;w->tiles[t].water_body_id=0;
    }
    w->tiles[tile].water=1;waste->burden[tile]=7;
    const lc::PhysicalPolicy rules{{500,{30,30,30}},500,100};
    const std::array<bool,lc::count> negotiate{{false,true,false}};
    auto phase=std::make_unique<lc::Phase>();
    {
        pollution_exposure::Scope scope{*w,*waste,nullptr};++w->tick;
        bool found=false;
        for(unsigned seed=1;seed<10000&&!found;++seed){
            w->seed=seed;
            check(lc::discover_pairs(*w,phase->pairs,nullptr,[&](auto p) noexcept {
                lc::EncounterReceipt row{};
                if(!lc::plan_encounter(*w,p,rules,negotiate,negotiate,nullptr,row))return false;
                found=row.peace.water_recipient==4;
                return true;
            }),"seeded water negotiation");
        }
        check(found,"actual mutual water agreement");
        bool fatalities=false;
        check(lc::execute_phase(*w,*phase,rules,nullptr,
              [&](const World&,lc::Pair,std::uint64_t) noexcept{return negotiate;},
              [](const auto*,std::size_t) noexcept{return true;},fatalities)&&!fatalities,
              "late water transfer uses existing custody");
        auto& recipient=w->descendants[1];
        check(w->tiles[tile].water==0&&recipient.carried.water==1&&
              recipient.carried.water_source_plus_one==tile+1&&recipient.carried.water_source_burden==7&&
              recipient.thirst==26&&!recipient.pending_water.tick&&
              w->supplies.gathered_water==1&&!w->supplies.consumed_water&&portable::valid_ledger(*w),
              "one actual debit, provenance preserved, no late drink");
    }
    auto& recipient=w->descendants[1];recipient.action=Action::idle;
    {
        pollution_exposure::Scope next{*w,*waste,nullptr};
        check(portable::take(*w,recipient,recipient,true),"normal survival consumes negotiated portion");
        satisfy_need(recipient,true);++w->tick;
        check(!recipient.carried.water&&recipient.pending_water.tick==w->tick&&
              recipient.pending_water.burden==7&&recipient.thirst==14&&
              w->supplies.consumed_water==1&&portable::valid_ledger(*w),
              "next ordinary tick owns contaminated drink and need relief");
    }
}
static void check_conditional_conflict_magnitude(){
    namespace lc=local_conflict;
    auto w=std::make_unique<World>();initialize(*w,42);
    w->tick=20*ticks_per_year;w->descendant_count=2;w->next_citizen_id=5;
    for(unsigned i=0;i<2;++i){
        auto& c=w->descendants[i];c.id=3+i;c.birth_tick=1;
        c.x=10;c.y=10;c.health=100;c.thirst=25;c.personality.fill(50);
    }
    w->surface_rules=physical_surface_rules_id;
    w->tiles[10*width+10].surface=Surface::land;
    w->tiles[10*width+10].water_body_id=0;
    w->tiles[10*width+10].water=1;
    const lc::Pair pair{3,4,lc::Resource::water,10,10,2};
    const lc::PhysicalPolicy policy{{500,{30,30,30}},500,100};
    const std::array<bool,lc::count> confront{{false,false,true}},retreat{{true,false,false}};
    std::array<bool,10> seen{};bool missed=false,escalation_missed=false;
    for(unsigned seed=1;seed<=10000;++seed){
        w->seed=seed;lc::EncounterReceipt r{};
        check(lc::plan_encounter(*w,pair,policy,confront,confront,nullptr,r),"actual pair proposal");
        if(r.damage){
            const event_magnitude::Damage m{r.severity_roll,r.detail_roll};
            check(m.valid()&&m.coordinate()==r.damage_roll&&r.damage==1+m.coordinate()/10&&
                  r.after==100-r.damage,"real combat damage uses common severity");
            seen[m.severity-1]=true;
        }else{
            check(!r.severity_roll&&!r.detail_roll&&r.damage_roll==lc::no_gate,
                  "failed conflict gates never draw severity");
            missed|=r.disposition==lc::Disposition::missed;
            escalation_missed|=r.disposition==lc::Disposition::escalation_missed;
        }
        lc::EncounterReceipt peace{};
        check(lc::plan_encounter(*w,pair,policy,confront,retreat,nullptr,peace)&&
              !peace.damage&&!peace.severity_roll&&!peace.detail_roll,
              "retreat does not draw injury dice");
        if(missed&&escalation_missed&&std::all_of(seen.begin(),seen.end(),[](bool v){return v;}))break;
    }
    check(missed&&escalation_missed&&std::all_of(seen.begin(),seen.end(),[](bool v){return v;}),
          "all ten combat severity levels and both failed gates observed");
}
static void check_conditional_predator_magnitude(){
    Citizen c{};c.id=3;c.health=100;c.personality.fill(50);
    wildlife::WildlifeTile tile{};tile.count[wildlife::bear]=64;
    std::array<bool,10> seen{};bool avoided=false,escaped=false;
    for(std::uint64_t seed=1;seed<=100000;++seed){
        // Alternate group sizes: a large group always attacks under the old law.
        tile.count[wildlife::bear]=seed%2?64:2;
        auto rng=hazards::runtime::event_rng(seed,c.id,600);
        const auto r=hazards::runtime::resolve(c,tile,600,1,rng);
        if(r.applied_damage){
            const event_magnitude::Damage m{r.severity_roll,r.detail_roll};
            check(m.valid()&&m.coordinate()==r.damage&&r.severity()==m.severity&&
                  r.health_after==100-r.applied_damage,"wildlife wound receives actual D10");
            seen[m.severity-1]=true;
        }else{
            check(!r.severity_roll&&!r.detail_roll&&r.damage==1000,
                  "failed encounter or successful escape has no damage dice");
            avoided|=r.outcome==unsigned(hazards::Outcome::avoided);
            escaped|=r.outcome==unsigned(hazards::Outcome::escaped);
        }
    }
    check(escaped&&avoided&&std::all_of(seen.begin(),seen.end(),[](bool v){return v;}),
          "actual seeded encounters cover escape and all ten severity levels");
}
static void check_conditional_accident_magnitude(){
    // Enumerate all 1,000 prior damage coordinates. Every level has
    // exactly 100 fine faces, so the existing conditional damage law
    // and recovery rows keep their distribution.
    std::array<unsigned,100> counts{};
    for(unsigned level=1;level<=10;++level)
        for(unsigned detail=1;detail<=100;++detail){
            const event_magnitude::Damage m{level,detail};
            check(m.valid()&&injury::severity_from_damage(m.coordinate(),1)==level,
                  "explicit D10 must match common recovery severity");
            ++counts[m.coordinate()/10];
        }
    for(auto n:counts)check(n==10,"old damage distribution preserved");
    Rng skipped{42};const auto state=skipped.state;
    const auto absent=event_magnitude::damage(skipped,false);
    check(!absent.valid()&&absent.coordinate()==1000&&skipped.state==state,
          "failed occurrence consumes no additional dice");
    auto w=std::make_unique<World>();Citizen actor{};
    actor.id=3;actor.health=100;w->tick=600;
    unsigned successes=0;std::array<bool,10> seen{};
    for(std::uint64_t seed=1;seed<=100000;++seed){
        w->seed=seed;
        const auto r=work_accident::propose(*w,actor,{w->tick,actor.id,7,0,0});
        auto rng=work_accident::event_rng(seed,actor.id,w->tick);
        std::uint32_t gate{};rng.bounded(1000,gate);
        check(r.roll==gate,"existing occurrence draw unchanged");
        if(gate){
            check(!r.damage&&!r.severity_roll&&!r.detail_roll&&r.damage_roll==1000,
                  "failed occurrence has no severity or detail");
        }else{
            const auto m=event_magnitude::damage(rng,true);
            check(r.severity_roll==m.severity&&r.detail_roll==m.detail&&
                  r.damage_roll==m.coordinate()&&r.severity()==m.severity&&
                  r.damage==1+m.coordinate()/10&&r.after==100-r.damage,
                  "actual seeded occupational dice reach existing injury owner");
            seen[m.severity-1]=true;++successes;
        }
    }
    check(successes>0&&std::all_of(seen.begin(),seen.end(),[](bool v){return v;}),
          "all ten actual seeded injury severity faces observed");
}
static void check_catastrophic_rate_owners(){
    namespace s=event_spectrum;
    static_assert(s::rules_version==9&&s::conditional_faces==10);
    unsigned count=0;
    for(unsigned face=1;face<=1000;++face){
        const bool special=face<=100||face>=901;
        check((s::classify(face).band!=s::Band::invalid)==!special,"zero magnitude only for neutral faces");
        count+=!special;
        for(unsigned level=1;level<=10;++level){
            const auto p=s::classify(face,level,s::severity_required(face,level)?1:0);
            const auto expected=face<=10?(level==10?1u:0u):level;
            check(special?(p.face==face&&unsigned(p.severity)==expected&&p.conditional_face==level):
                  p.band==s::Band::invalid,"all non-neutral D10 combinations are legal");
            count+=special;
        }
        check(s::classify(face,11).band==s::Band::invalid,"reject out of range D10");
    }
    check(count==2800,"exact primary face and first D10 space");
    // Ten activation-ten paths each split into ten actual severities.
    check(count+10*9==2890,"complete conditional dice path space");
    for(unsigned face=1;face<=10;++face){
        check(s::classify(face,10).band==s::Band::invalid,
              "activation ten requires actual severity");
        for(unsigned gate=1;gate<10;++gate){
            const auto p=s::classify(face,gate);
            check(p.face==face&&!unsigned(p.severity)&&!p.severity_face&&
                  !spectrum_impact::admitted(p)&&!spectrum_disaster::admitted(p)&&
                  s::modifier(p).effect==s::Effect::catastrophic_show&&
                  !s::modifier(p).duration_years,
                  "activation 1–9 is show only, with no physical effects");
        }
        for(unsigned level=1;level<=10;++level){
            const auto p=s::classify(face,10,level);
            check(p.face==face&&p.severity_face==level&&unsigned(p.severity)==level,
                  "activated catastrophe gets ten real severity levels");
            check(spectrum_impact::admitted(p)==(face==1||face==8),
                  "only the two physical catastrophe families admit stock damage");
            check(spectrum_disaster::admitted(p)==(face==1&&level==10),
                  "only activation ten and severity ten admit global mortality");
        }
        check(s::classify(face,9,10).band==s::Band::invalid&&
              s::classify(face,10,11).band==s::Band::invalid,
              "ineligible or invalid severity die refused");
    }
    for(const unsigned face:{2u,6u,7u,9u,12u,18u,19u,33u,34u,48u,49u,63u,64u,78u,79u,93u,94u,901u,990u,993u,997u}){
        std::uint64_t seed=1;
        for(;seed<2000000;++seed){
            const auto p=s::schedule(seed,1);
            if(p.face==face&&unsigned(p.severity))break;
        }
        check(seed<2000000,"actual seeded active rate fixture");
        const auto p=s::schedule(seed,1);
        const auto expected=s::modifier(p);
        s::RateCache cache{};
        check(expected.duration_years==1&&
              s::same_rates(cache.at(seed,p.tick-1),annual_world::Rates{})&&
              s::same_rates(cache.at(seed,p.tick),expected.rates)&&
              s::same_rates(annual_policy::rates_at(seed,p.tick),expected.rates),
              "actual annual owner admits partial catastrophic rates");
        regional_weather::Cache weather{seed};
        check(s::same_rates(weather.annual_rates(p.tick),expected.rates),
              "physical renewal and event owner share the same rate");
        const auto end=p.tick+ticks_per_year;
        check(s::same_rates(cache.at(seed,end),s::active_rates(s::schedule(seed,2),end)),
              "expired catastrophe removed without discarding overlapping event");
    }
    // Shared summary and Chronicle cannot report a show as real damage
    // or hide global mortality behind the stock-effect classification.
    using genesis::lab::full_engine::spectrum_proposal_status;
    check(std::string_view(spectrum_proposal_status(s::classify(1,9)))=="catastrophic_show"&&
          std::string_view(spectrum_proposal_status(s::classify(1,9),false))=="scheduled_show"&&
          std::string_view(spectrum_proposal_status(s::classify(1,10,10)))=="mapped_disaster"&&
          std::string_view(spectrum_proposal_status(s::classify(1,10,10),false))=="scheduled_disaster"&&
          std::string_view(spectrum_proposal_status(s::classify(1,10,5)))=="mapped_stock",
          "actual and scheduled event presentation agrees with owners");
    for(unsigned magnitude=1;magnitude<=10;++magnitude){
        const auto dry=s::modifier(s::classify(19,magnitude));
        const auto harvest=s::modifier(s::classify(990,magnitude));
        check(dry.rates.food==100-magnitude&&dry.rates.water==100-magnitude&&
              harvest.rates.food==100+magnitude&&harvest.rates.water==100,
              "reuse physical drought and natural food renewal at all magnitudes");
    }
    check(s::modifier(6).rates.food==95&&s::modifier(6).rates.water==95&&
          s::modifier(6).rates.summer_evaporation==105&&
          s::modifier(9).rates.wild_births==95&&s::modifier(9).rates.fish_births==95,
          "existing bounded rates affect actual producer inputs");
    for(const unsigned face:{1u,3u,4u,5u,8u,1000u})
        check(s::modifier(face).effect==s::Effect::reserved,
              "do not silently invent other catastrophic mechanisms");
}
static void check_asteroid_environment(){
    for(unsigned face:{1u,8u}){
    auto w=std::make_unique<World>();auto wild=std::make_unique<wildlife::Wildlife>();
    auto event=std::make_unique<exceptional::Event>();
    auto state=std::make_unique<exceptional::State>();
    construction::State sites{};infrastructure::Shelters conditions{};
    spectrum_environment::Batch batch{};
    event_spectrum::Proposal p{};
    for(std::uint64_t seed=1;seed<2000000;++seed){
        p=event_spectrum::schedule(seed,1);
        if(p.face==face&&spectrum_impact::admitted(p)&&p.severity==event_spectrum::Severity::world_shattering){w->seed=seed;break;}
    }
    check(w->seed!=0,"actual global environmental proposal");
    check(spectrum_disaster::admitted(p)==(face==1),"geological event does not borrow asteroid mortality");
    w->tick=p.tick;
    founder_policy::Sanctuary eden{0,0,1,1};
    auto& hut=sites.sites[construction::hut];
    hut.stage=construction::Stage::complete;hut.tile=1;hut.started=1;hut.finished=2;
    check(infrastructure::sync_shelters(conditions,sites,w->tick),"actual hut condition");
    const auto before=conditions[construction::hut];
    for(auto& t:wild->tiles)t.forage_stock=9;
    check(exceptional::advance(*w,*state,*event,&eden),"actual global stock impact");
    check(spectrum_environment::apply(*w,sites,conditions,*wild,*event,batch)&&
          batch.size==1&&batch.rows[0].building==hut.started&&
          conditions[construction::hut].remaining==before.remaining-before.remaining/2&&
          conditions[construction::hut].wear==before.wear+before.remaining/2&&
          conditions[construction::hut].last_wear==before.last_wear&&
          wild->tiles[0].forage_stock==9&&wild->tiles[1].forage_stock==5&&
          wild->forage_cleared==4*(w->tiles.size()-1),
          "environmental stock and shelter service conserved");
    check(!spectrum_environment::apply(*w,sites,conditions,*wild,*event,batch),
          "same environmental transaction cannot repeat");
    }
}
static void check_off_pulse_exposure(){
    auto w=std::make_unique<World>();
    auto waste=std::make_unique<pollution::Ledger>();
    w->tick=17;w->descendant_count=1;w->next_citizen_id=4;
    w->surface_rules=physical_surface_rules_id;
    auto& c=w->descendants[0];c.id=3;c.health=100;c.x=1;c.y=1;
    c.thirst=20;
    const unsigned tile=width+1;
    auto& source=w->tiles[tile];source.surface=Surface::land;source.water_body_id=0;
    source.water=4;waste->burden[tile]=5;
    {
        pollution_exposure::Scope scope{*w,*waste,nullptr};
        check(consume_resource(*w,c,1,1,true)&&c.pending_water.tick==18,
              "nonpulse drink persisted after actual debit");
        ++w->tick;
        check(!pollution_exposure::present(*w)&&pollution_exposure::valid_at(c,w->tick),
              "wait for scheduled pulse");
    }
    // Copy actual canonical Citizen state as the checkpoint decoder will.
    // Wire-byte round trips are covered by the biology component suite.
    auto restored=std::make_unique<World>(*w);
    auto& resumed=restored->descendants[0];
    waste->burden[tile]=0;
    restored->tick=59;
    {
        pollution_exposure::Scope scope{*restored,*waste,nullptr};
        ++restored->tick;
        const auto exposure=pollution_exposure::get(*restored,2,resumed);
        check(exposure.actor==3&&exposure.source_tick==18&&exposure.burden==5&&
              exposure.before==4&&exposure.after==3,"saved exposure ignores later cleanup");
        check(!pollution_exposure::valid_at(resumed,60),"stale boundary exposure rejected");
        pollution_exposure::finish(*restored);
        check(pollution_exposure::valid_at(resumed,60)&&!resumed.pending_water.tick&&
              !pollution_exposure::present(*restored),"pulse clears pending state once");
    }
}
static void check_conflict_reserve_alternative(){
    auto w=std::make_unique<World>();
    w->tick=20*ticks_per_year;w->surface_rules=physical_surface_rules_id;
    w->descendant_count=2;w->next_citizen_id=5;
    for(unsigned i=0;i<2;++i){
        auto& c=w->descendants[i];c.id=3+i;c.x=1;c.y=1;c.health=100;c.hunger=25;
        c.personality.fill(50);
    }
    const auto tile=width+1;
    for(auto& t:w->tiles){t.surface=Surface::land;t.food=0;t.water_body_id=0;}
    w->tiles[tile].food=1;
    construction::State sites{};
    storage::State reserve{};
    auto& site=sites.sites[construction::store];
    site.stage=construction::Stage::complete;site.tile=tile+1;site.started=1;site.finished=2;
    reserve.balance=1;reserve.deposited=1;
    check(storage::batches::add(reserve.lots,w->tick+1),"actual unexpired reserve");
    const local_conflict::Pair pair{3,4,local_conflict::Resource::food,1,1,2};
    const local_conflict::runtime::SupplyView supplies{&sites,&reserve};
    check(!local_conflict::runtime::available(*w,pair,3,supplies)[local_conflict::confront]&&
          !local_conflict::runtime::available(*w,pair,4,supplies)[local_conflict::confront]&&
          reserve.balance==1&&w->tiles[tile].food==1,
          "actual nearby edible reserve suppresses conflict without invented consumption");
    {
        const founder_policy::Sanctuary eden{2,1,1,1};
        const SanctuaryMovementScope scope{*w,&eden};
        check(local_conflict::runtime::available(*w,pair,3,supplies)[local_conflict::confront],
              "Eden reserve is not an alternative");
    }
    ++w->tick;
    check(local_conflict::runtime::available(*w,pair,3,supplies)[local_conflict::confront],
          "expired reserve cannot suppress real scarcity");
}
static void check_reserve_access(){
    auto w=std::make_unique<World>();
    construction::State sites{};
    storage::State reserve{};
    auto& site=sites.sites[construction::store];
    site.stage=construction::Stage::complete;site.tile=width+1;
    w->surface_rules=physical_surface_rules_id;
    Citizen provider{},recipient{};
    provider.id=3;provider.x=1;provider.y=1;
    recipient.id=4;recipient.x=2;recipient.y=1;
    recipient.hunger=20;recipient.action=Action::idle;
    w->tiles[site.tile].surface=Surface::land;
    w->tiles[width+2].surface=Surface::river;
    reserve.balance=1;reserve.deposited=1;
    check(storage::batches::add(reserve.lots,100),"reserve fixture lot");
    const storage::ReserveFood policy{sites,reserve};
    check(!policy(*w,recipient,provider)&&reserve.balance==1,
          "water endpoint received reserve food");
    w->tiles[width+2].surface=Surface::land;
    founder_policy::Sanctuary sanctuary{};
    sanctuary.x=2;sanctuary.y=1;sanctuary.columns=1;sanctuary.rows=1;
    w->movement_sanctuary=&sanctuary;
    check(!policy(*w,recipient,provider)&&reserve.balance==1,
          "Eden endpoint received communal reserve food");
    w->movement_sanctuary=nullptr;
    w->tiles[site.tile].surface=Surface::river;
    check(!policy(*w,recipient,provider)&&storage::allow_portable_food(*w,provider,policy),
          "inaccessible reserve suppressed local gathering");
    w->tiles[site.tile].surface=Surface::land;
    check(policy(*w,recipient,provider)&&reserve.balance==0&&
          reserve.withdrawn==1&&reserve.assisted==1&&storage::valid(reserve),
          "accessible assisted meal did not reconcile");
}
static void check_enclosure_operating_effects(){
    auto w=std::make_unique<World>();
    auto animals=std::make_unique<livestock::State>();
    construction::State sites{};
    auto& pen=sites.sites[construction::enclosure];
    pen.tile=width+1;pen.stage=construction::Stage::building;
    w->surface_rules=physical_surface_rules_id;
    auto& stock=w->tiles[pen.tile];
    stock.surface=Surface::land;stock.water_body_id=0;
    stock.food=80;stock.water=80;
    animals->groups[0].count=1;animals->groups[0].captured=1;
    w->tick=wildlife::original_cadence.feeding;
    livestock::pulse(*w,sites,*animals);
    check(!animals->last_pulse&&stock.food==80&&stock.water==80,
          "unfinished enclosure cannot operate");
    pen.stage=construction::Stage::complete;stock.surface=Surface::river;
    livestock::pulse(*w,sites,*animals);
    check(!animals->last_pulse&&stock.food==80&&stock.water==80,
          "inaccessible enclosure cannot operate");
    stock.surface=Surface::land;
    founder_policy::Sanctuary sanctuary{};
    sanctuary.x=1;sanctuary.y=1;sanctuary.columns=1;sanctuary.rows=1;
    w->movement_sanctuary=&sanctuary;
    livestock::pulse(*w,sites,*animals);
    check(!animals->last_pulse&&stock.food==80&&stock.water==80,
          "Eden enclosure cannot operate");
    w->movement_sanctuary=nullptr;
    livestock::pulse(*w,sites,*animals);
    check(animals->last_pulse==w->tick&&animals->groups[0].count==1&&
          stock.food==79&&stock.water==79&&animals->organic.feed==1&&
          livestock::valid(*animals),"completed enclosure pays actual feed cost");
    w->tick+=wildlife::original_cadence.feeding;
    stock.food=0;stock.water=0;
    livestock::pulse(*w,sites,*animals);
    check(!animals->groups[0].count&&animals->groups[0].deaths==1&&
          livestock::valid(*animals),"enclosure does not prevent starvation");
}
static void check_independent_enclosures(){
    auto w=std::make_unique<World>();
    auto animals=std::make_unique<livestock::State>();
    construction::State sites{};
    w->surface_rules=physical_surface_rules_id;
    for(unsigned i=0;i<construction::enclosure_count;++i){
        auto& pen=sites.sites[construction::enclosure_slot(i)];
        pen.stage=construction::Stage::complete;
        pen.tile=static_cast<std::uint16_t>(width+1+10*i);
        auto& stock=w->tiles[pen.tile];
        stock.surface=Surface::land;stock.water_body_id=0;
        stock.food=80;stock.water=80;
        auto& local=livestock::local_state(*animals,i);
        local.groups[0].count=1;local.groups[0].captured=1;
    }
    w->tick=wildlife::original_cadence.feeding;
    livestock::pulse(*w,sites,*animals);
    check(livestock::population(*animals)==construction::enclosure_count&&
          animals->organic.feed==construction::enclosure_count&&
          !animals->organic.produced&&!manure::stored(animals->organic),
          "separate odd feed remainders cannot teleport manure");
    w->tick+=wildlife::original_cadence.feeding;
    livestock::pulse(*w,sites,*animals);
    for(unsigned i=0;i<construction::enclosure_count;++i)
        check(manure::local_balance(animals->organic,i)==1&&
              manure::local_feed(animals->organic,i)==2,"independent manure ownership");
    const auto second=construction::enclosure_slot(1);
    auto& dry=w->tiles[sites.sites[second].tile];
    dry.food=0;dry.water=0;
    w->tick+=wildlife::original_cadence.feeding;
    livestock::pulse(*w,sites,*animals);
    check(!livestock::local_state(*animals,1).groups[0].count&&
          animals->groups[0].count==1&&
          livestock::population(*animals)==construction::enclosure_count-1&&
          livestock::valid(*animals)&&livestock::valid_sites(*w,sites,*animals),
          "one local shortage does not consume another herd or reserve");
    sites.sites[second].stage=construction::Stage::building;
    check(!livestock::valid_sites(*w,sites,*animals),"uncompleted pen cannot retain history");
}
static void check_full_cargo_capacity(){
    auto book=std::make_unique<manure::cargo::Book>();
    for(unsigned i=0;i<manure::cargo::slots;++i)
        check(manure::cargo::add(*book,3+i,manure::carry_capacity,manure::carry_capacity),
              "live population capacity must support individual cargo");
    check(manure::cargo::valid(*book,manure::carry_capacity)&&
          manure::cargo::total(*book)==manure::cargo::slots*manure::carry_capacity&&
          !manure::cargo::add(*book,3+manure::cargo::slots,1,manure::carry_capacity),
          "full cargo capacity and overflow");
    check(manure::cargo::spend(*book,3+manure::cargo::slots-1)&&
          manure::cargo::held(*book,3+manure::cargo::slots-1)==manure::carry_capacity-1,
          "binary search reaches final owner");
}
static void check_cargo_drop_batch(){
    auto w=std::make_unique<World>();
    w->tick=10;
    auto s=std::make_unique<manure::Store>();
    s->feed=8;s->produced=4;
    check(manure::cargo::add(s->cargoes,3,2,manure::carry_capacity)&&
          manure::cargo::add(s->cargoes,4,2,manure::carry_capacity),
          "cargo fixture admission");
    w->archive_count=1;
    auto& first=w->archive[0];
    first.citizen.id=3;first.citizen.x=1;first.citizen.y=1;first.death_tick=w->tick;
    const auto tile=construction::location(first.citizen);
    check(!manure::reconcile_carrier(*w,*s),"missing second death accepted");
    check(s->lost==0&&s->pollution.burden[tile]==0&&s->cargoes.count==2&&
          manure::valid(*s),"failed batch changed inventory");
    w->archive_count=2;
    w->archive[1]=first;w->archive[1].citizen.id=4;
    check(manure::reconcile_carrier(*w,*s)&&s->lost==4&&
          s->pollution.burden[tile]==4&&s->cargoes.count==0&&manure::valid(*s),
          "same-tile death batch did not conserve cargo");
    check(manure::reconcile_carrier(*w,*s)&&s->lost==4,
          "repeat reconciliation duplicated cargo loss");
}
#endif
int main(){
    try{
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
        check_enclosure_operating_effects();
        check_independent_enclosures();
        check_full_cargo_capacity();
        check_cargo_drop_batch();
        check_reserve_access();
        check_conflict_reserve_alternative();
        check_equipment_stock();
        check_council_jurisdiction();
        check_polluted_drink_exposure();
        check_off_pulse_exposure();
        check_spectrum_stock_impact();
        check_expanded_asteroid_stock();
        check_asteroid_environment();
        check_annual_disease_owner();
        check_disease_magnitude();
        check_negotiated_water_custody();
        check_conditional_conflict_magnitude();
        check_conditional_predator_magnitude();
        check_conditional_accident_magnitude();
        check_catastrophic_rate_owners();
        check_world_shattering_disaster();
        check_disaster_extinction_recovery();
        check_disaster_personality();
        check_late_parenthood_archive();
        check_military_labor();
        check_unified_food_preservation();
#ifdef PG_CARGO_FIXTURE_ONLY
        std::cout<<"PASS unified fertilizer cargo capacity and death reconciliation\n";
        return 0;
#endif
#endif
        auto sim=std::make_unique<integrated::Simulation>();
        check(sim->create(41),"economy fixture founding rejected");
        for(unsigned i=0;i<12;++i)check(sim->step(60),"economy fixture step failed");
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
        auto unadmitted=std::make_unique<integrated::State>(sim->state());
        check(c::valid(*unadmitted),"canonical baseline economy valid");
        // A structurally conserved retired history without an actual
        // producer must not cross the canonical checkpoint boundary.
        unadmitted->military_stock.produced=unadmitted->military_stock.retired=1;
        check(military::equipment::valid(unadmitted->military_stock,
              unadmitted->world.tick,unadmitted->world.next_citizen_id)&&
              !c::valid(*unadmitted),"unadmitted equipment history refused");
        rejects([&]{(void)c::encode(*unadmitted);},"unadmitted stock encoded");
#endif
        const auto bytes=c::encode(sim->state());
        auto snapshot=c::decode(bytes,sim->state().world);
        auto restored=std::make_unique<integrated::State>();
        restored->world=sim->state().world;
        c::install(*restored,*snapshot);
        check(c::encode(*restored)==bytes,"economy component did not round-trip");
        auto damaged=bytes;damaged.back()^=1;
        rejects([&]{(void)c::decode(damaged,sim->state().world);},
                "economy CRC corruption accepted");
        damaged=bytes;damaged.pop_back();
        rejects([&]{(void)c::decode(damaged,sim->state().world);},
                "truncated economy component accepted");
        auto foreign=std::make_unique<World>(sim->state().world);
        ++foreign->tick;
        rejects([&]{(void)c::decode(bytes,*foreign);},
                "economy component accepted a foreign world tick");
        auto invalid=std::make_unique<integrated::State>();
        invalid->world=sim->state().world;
        c::install(*invalid,*snapshot);
        invalid->animals.groups[0].count=livestock::capacity+1;
        rejects([&]{(void)c::encode(*invalid);},
                "invalid livestock count crossed the economy boundary");
        std::cout<<"PASS full-engine economy component persistence\n";
        return 0;
    }catch(const std::exception& e){
        std::cerr<<"FAIL economy component: "<<e.what()<<'\n';
        return 1;
    }
}
