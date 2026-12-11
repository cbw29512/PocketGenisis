#include "../tools/lab_full_profile.hpp"
#include "../storage/lab_economy_component.hpp"
#include "../storage/lab_citizen_fields.hpp" // Explicit owner of lab_biology::citizen_fields.
#include "../storage/lab_full_history_segment.hpp"
#include "../tools/lab_spectrum_evidence.hpp"
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
#include "../core/military_labor.hpp"
#include "../core/military_production_schedule.hpp"
#include "../core/military_training_equipment.hpp"
#include "../core/military_service_reconciliation.hpp"
#include "../core/military_supply_schedule.hpp"
#include "../core/military_replacement.hpp"
#include "lab_military_guard_cases.hpp"
#include "lab_polity_hostility_cases.hpp"
#include "../core/material_tool_custody_validation.hpp"
#include "lab_military_consent_fixture.hpp"
#include "lab_military_demobilization_cases.hpp"
#include "lab_military_occupation_cases.hpp"
#include "lab_military_exit_cases.hpp"
#include "../tools/lab_personality_parenthood_audit.hpp"
#endif
#include <iostream>
#include <memory>
#include <stdexcept>
#include <tuple>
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
static void check_council_jurisdiction(){
    auto state=std::make_unique<integrated::State>();
    auto& w=state->world;auto& sites=state->sites;auto& farms=state->farms;
    w.tick=20*ticks_per_year;w.descendant_count=5;w.next_citizen_id=8;
    lab::military_consent_fixture::verify(w);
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
    {
        // Isolated matching fixture: four local residents, no homes,
        // then a funded home and a second completed home. Remote residents
        // must not inflate this catchment's demand.
        auto housing_world=std::make_unique<World>();
        auto housing_sites=std::make_unique<construction::State>();
        auto& hw=*housing_world;auto& hs=*housing_sites;
        hw.descendant_count=5;
        for(unsigned i=0;i<5;++i){
            auto& resident=hw.descendants[i];resident.id=3+i;resident.health=100;
            resident.x=i==4?40:2;resident.y=1;
        }
        for(auto& founder:hw.founders)founder.health=0;
        const unsigned focus=width+2;
        check(construction::housing_pressure_at(hw,hs,focus)==10000,
              "uncovered local residents create maximum housing demand");
        auto& first=hs.sites[construction::hut];first.stage=construction::Stage::building;first.tile=focus;
        check(construction::housing_pressure_at(hw,hs,focus)==5000,
              "funded housing reduces uncovered resident demand");
        auto& second=hs.sites[construction::kind_count];
        second.stage=construction::Stage::complete;second.tile=focus+1;
        check(construction::housing_pressure_at(hw,hs,focus)==0,
              "sufficient local funded and completed housing removes demand");
    }
    {
        auto& stock=storage::local_state(state->reserve,0);
        const auto saved=stock;
        const auto manager=farms.roles[0].manager;
        farms.roles[0].manager=0;
        const auto load_stock=[&](unsigned balance,bool refilling,std::uint64_t deadline){
            stock=storage::LocalState{};
            stock.target=20;stock.balance=balance;stock.deposited=balance;stock.refilling=refilling;
            for(unsigned i=0;i<balance;++i)
                check(storage::batches::add(stock.lots,deadline),"real stored food fixture");
            check(storage::valid_local(stock),"conserved edible reserve fixture");
        };
        load_stock(5,true,w.tick+60);
        check(food_council::vacancy_pressure(w,sites,state->reserve,farms,0,agriculture::Task::plant)==7500&&
              !food_council::vacancy_pressure(w,sites,state->reserve,farms,1,agriculture::Task::plant),
              "low local food prioritizes an actual nearby vacant farm");
        load_stock(15,true,w.tick+60);
        check(food_council::vacancy_pressure(w,sites,state->reserve,farms,0,agriculture::Task::plant)==2500,
              "partially replenished food reduces recruitment pressure");
        load_stock(20,false,w.tick+60);
        check(!food_council::vacancy_pressure(w,sites,state->reserve,farms,0,agriculture::Task::plant),
              "full reserve removes additional farmer recruitment pressure");
        auto& worker=w.descendants[1];
        auto& plot=sites.sites[construction::field_slot(0)];
        auto& far_plot=sites.sites[construction::field_slot(1)];
        const auto far_stage=far_plot.stage;
        auto& crop=farms.crops[0];
        const auto old_crop=crop;
        crop.stage=4;crop.last_work=w.tick-agriculture::work_interval;
        far_plot.stage=construction::Stage::empty;
        settlement::State home{};
        const auto offers=[&](){
            const multi_field::Work work{state->knowledge,sites,state->reserve,farms,home,60};
            unsigned pressure=0;
            const auto field=work.local_farm_offer(w,worker,pressure);
            const bool reserved=work.productive(w,worker);
            return std::make_tuple(field,pressure,reserved,work.field_workers[0]);
        };
        check(offers()==std::make_tuple(construction::field_count,0u,false,std::uint64_t(0)),
              "stocked reserve must also suppress fallback farm recruitment");
        load_stock(5,true,w.tick+60);
        check(offers()==std::make_tuple(0u,7500u,true,worker.id),
              "shortage exposes and reserves the same paid farm vacancy");
        load_stock(20,false,w.tick);
        check(offers()==std::make_tuple(0u,10000u,true,worker.id),
              "expired food cannot suppress local hiring");
        load_stock(20,false,w.tick+60);
        farms.roles[0].manager=manager;
        check(offers()==std::make_tuple(construction::field_count,0u,true,worker.id)&&
              farms.roles[0].manager==worker.id,"surplus does not remove the incumbent or his work");
        farms.roles[0].manager=0;
        load_stock(5,true,w.tick+60);
        const auto surface=w.tiles[plot.tile].surface;
        w.tiles[plot.tile].surface=Surface::river;
        check(offers()==std::make_tuple(construction::field_count,0u,false,std::uint64_t(0)),
              "an inaccessible plot never creates a hiring offer");
        w.tiles[plot.tile].surface=surface;
        far_plot.stage=far_stage;crop=old_crop;stock=saved;farms.roles[0].manager=manager;
    }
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
          polity::authorizes(w,state->knowledge,sites,farms,state->residences,w.descendants[3],7,nullptr)&&
          !polity::authorizes(w,state->knowledge,sites,farms,state->residences,w.descendants[3],1,nullptr),
          "exclusive membership and local authority");
    const auto term=polity::authority_term(w,state->knowledge,sites,farms,
        state->residences,w.descendants[3],7,nullptr);
    check(term.organization==7&&term.chair==6&&term.since==second.since&&
          term.formed==second.formed,"actual office term bound to current chair");
    lab::polity_hostility_cases::verify(*state);
    // Lose a staffed field before the normal council reconciliation.
    // The cached office still exists but must not authorize anything.
    const auto manager=farms.roles[1].manager;
    farms.roles[1].manager=0;
    check(second.chair==6&&
          !polity::authority_term(w,state->knowledge,sites,farms,state->residences,
              w.descendants[3],7,nullptr).organization&&
          polity::authorizes(w,state->knowledge,sites,farms,state->residences,
              w.descendants[0],1,nullptr),
          "stale local authority denied without disturbing independent council");
    farms.roles[1].manager=manager;
    // An active service member cannot keep civilian workplace authority.
    auto& chair=w.descendants[3];
    const auto prior_service=chair.military_service;
    chair.military_service.status=military::service::Status::active;
    check(!polity::authorizes(w,state->knowledge,sites,farms,state->residences,
              chair,7,nullptr),"civilian office qualification must still hold");
    chair.military_service=prior_service;
    check(polity::authorizes(w,state->knowledge,sites,farms,state->residences,
              chair,7,nullptr),"restored qualified office is recognized");
    const auto mandate=[&](bool grant) noexcept {
        return military::mandate::decide(w,state->knowledge,sites,farms,
            state->residences,chair,7,grant,nullptr);
    };
    check(!military::mandate::for_term(farms,term)&&
          !military::mandate::decide(w,state->knowledge,sites,farms,
              state->residences,w.descendants[0],7,true,nullptr),
          "trade or another chair cannot grant recruitment permission");
    // Exercise the actual annual scheduler on a copy: no fabricated chair,
    // inherited permission, extra random stream, or per-tick review.
    {
        auto review=std::make_unique<integrated::State>(*state);
        auto& rw=review->world;
        auto& rf=review->farms;
        auto& rc=rw.descendants[3];
        auto& ro=food_council::at(rf,1);
        rw.tick=(rw.tick/ticks_per_year+1)*ticks_per_year;
        const auto annual_term=polity::authority_term(rw,review->knowledge,
            review->sites,rf,review->residences,rc,7,nullptr);
        check(annual_term.organization==7,"annual review uses real current chair");
        rc.combat_inclination=0;
        (void)military::mandate::advance(rw,review->knowledge,review->sites,
            rf,review->residences,nullptr);
        check(!ro.mandate_since,"peaceful chair does not create military mandate");
        rc.combat_inclination=100;
        // Find a reproducible accepting seed in the fixture only.
        for(std::uint64_t seed=1;seed<1000;++seed){
            rw.seed=seed;
            if(military::mandate::willing(rw,rc,annual_term))break;
        }
        check(military::mandate::willing(rw,rc,annual_term),
              "controlled accepting annual D100 face");
        const auto saved_role=rf.roles[1].manager;
        rf.roles[1].manager=0;
        (void)military::mandate::advance(rw,review->knowledge,review->sites,
            rf,review->residences,nullptr);
        check(!ro.mandate_since,"stale government cannot authorize recruitment");
        rf.roles[1].manager=saved_role;
        (void)military::mandate::advance(rw,review->knowledge,review->sites,
            rf,review->residences,nullptr);
        check(ro.mandate_since==rw.tick&&ro.mandate_last_decision==rw.tick,
              "annual governing decision publishes real standing mandate");
        check(!military::mandate::advance(rw,review->knowledge,review->sites,
            rf,review->residences,nullptr),"same tick review cannot duplicate a transition");
        ++rw.tick;
        rc.combat_inclination=0;
        check(!military::mandate::advance(rw,review->knowledge,review->sites,
            rf,review->residences,nullptr)&&ro.mandate_since,
            "no per-tick permission reroll");
        rw.tick=(rw.tick/ticks_per_year+1)*ticks_per_year;
        (void)military::mandate::advance(rw,review->knowledge,review->sites,
            rf,review->residences,nullptr);
        check(!ro.mandate_since&&ro.mandate_last_decision==rw.tick,
              "later peaceful annual review revokes standing permission");
    }
    check(mandate(true)&&second.mandate_since==w.tick&&!mandate(false),
          "explicit chair grant; duplicate same-tick decision refused");
    storage::Writer mandate_bytes;
    c::fields(mandate_bytes,*state);
    auto mandate_snapshot=std::make_unique<c::Snapshot>();
    storage::Reader mandate_reader{mandate_bytes.bytes,0,mandate_bytes.bytes.size()};
    c::fields(mandate_reader,*mandate_snapshot);
    check(mandate_reader.pos==mandate_bytes.bytes.size()&&
          food_council::at(mandate_snapshot->farms,1).mandate_since==w.tick&&
          food_council::at(mandate_snapshot->farms,1).mandate_last_decision==w.tick,
          "nonzero military mandate survives actual economy field codec");
    auto invalid_mandate=second;invalid_mandate.mandate_since=w.tick+1;
    check(!food_council::valid(invalid_mandate,w.tick),"future mandate refused");
    // Actual affiliation, current chair, exclusive action and conserved
    // portions are all necessary to stage a service candidate.
    // The existing field manager is not spare labor, even with a mandate.
    check(!military::labor::civilian_release_ready(state->knowledge,sites,farms,state->upkeep.roles,5)&&
          !military::labor::civilian_release_ready(state->knowledge,sites,farms,state->upkeep.roles,6),
          "staffed agricultural or storage responsibility cannot be abandoned");
    // A different adult is actually housed in this polity and has no
    // primary workplace. Use the existing residence admission transaction.
    auto& applicant=w.descendants[4];
    place(construction::hut,width+6,9);
    check(infrastructure::initialize(state->shelter_conditions[construction::hut],
                                     sites.sites[construction::hut])&&
          housing::admit(w,sites,state->shelter_conditions,state->residences,
                         construction::hut,applicant)&&
          polity::membership(w,sites,farms,state->residences,applicant).polity==7&&
          military::labor::civilian_release_ready(state->knowledge,sites,farms,state->upkeep.roles,applicant.id),
          "actual housed applicant with uncommitted civilian responsibility");
    // The same authoritative construction owner blocks an active project.
    auto& pending=sites.sites[construction::field_slot(2)];
    const auto original=pending;
    pending.stage=construction::Stage::building;pending.builder=applicant.id;
    check(!military::labor::civilian_release_ready(state->knowledge,sites,farms,state->upkeep.roles,applicant.id),
          "funded construction responsibility cannot be abandoned");
    pending=original;
    const auto prior_job=state->knowledge.job;
    state->knowledge.job.active=true;state->knowledge.job.researcher=applicant.id;
    check(!military::labor::civilian_release_ready(state->knowledge,sites,farms,state->upkeep.roles,applicant.id),
          "active research responsibility cannot be abandoned");
    state->knowledge.job=prior_job;
    // A real shelter caretaker responsibility is also exclusive with
    // military recruitment until a genuine replacement is committed.
    auto& hut_caretaker=state->upkeep.roles[construction::hut];
    const auto saved_caretaker=hut_caretaker;
    hut_caretaker.manager=applicant.id;
    check(!military::labor::civilian_release_ready(state->knowledge,sites,farms,state->upkeep.roles,applicant.id),
          "assigned shelter caretaker was admitted to militia");
    hut_caretaker=saved_caretaker;
    check(military::labor::civilian_release_ready(state->knowledge,sites,farms,state->upkeep.roles,applicant.id),
          "released shelter caretaker remained incorrectly blocked");
    const auto prepare=[&]() noexcept {
        return military::labor::prepare_enlistment(w,state->knowledge,sites,farms,
            state->residences,state->upkeep.roles,chair,applicant,7,nullptr);
    };
    {
        project_labor::Scope scope;
        check(!prepare().authority.organization,"no enlistment candidate without rations");
    }
    auto waste=std::make_unique<pollution::Ledger>();
    auto& ration_tile=w.tiles[width+6];
    ration_tile.food=40;ration_tile.water=40;
    applicant.hunger=6;applicant.thirst=0;applicant.action=Action::idle;
    {
        pollution_exposure::Scope scope{w,*waste,nullptr};
        check(portable::gather(w,applicant)&&applicant.carried.water==1&&ration_tile.water==39,
              "actual candidate water collection");
    }
    ++w.tick;applicant.action=Action::idle;
    {
        pollution_exposure::Scope scope{w,*waste,nullptr};
        check(portable::gather(w,applicant)&&applicant.carried.food==1&&ration_tile.food==39,
              "actual candidate food collection");
    }
    ++w.tick;applicant.action=Action::idle;
    check(portable::valid_ledger(w)&&!prepare().authority.organization,
          "candidate cannot bypass action ownership");
    {
        project_labor::Scope scope;
        check(mandate(false)&&!prepare().authority.organization,
              "revoked mandate refuses otherwise eligible applicant");
        ++w.tick;
        check(mandate(true),"new explicit mandate grant");
        const auto proposal=prepare();
        lab::military_occupation_cases::verify(w,applicant,prepare);
        check(proposal.authority.organization==7&&proposal.authority.chair==6&&
              proposal.mandate_since==w.tick&&proposal.pixel==applicant.id&&proposal.tick==w.tick&&
              proposal.service_book.status==military::service::Status::active&&
              applicant.military_service.status==military::service::Status::never&&
              !military::service::runtime_admitted(proposal.service_book),
              "real qualified candidate is staged but not admitted");
        // The same authoritative, physically eligible candidate must still
        // accept a separate D100 decision. These controlled boundary
        // policies are fixtures, not approved live recruitment coefficients.
        const auto decide_candidate=[&](military::recruitment::Policy policy) noexcept {
            return military::labor::prepare_voluntary_enlistment(
                w,state->knowledge,sites,farms,state->residences,
                state->upkeep.roles,chair,applicant,7,nullptr,policy);
        };
        check(!decide_candidate({}).candidate.pixel&&
              !decide_candidate({true,0}).candidate.pixel&&
              !decide_candidate({true,101}).candidate.pixel,
              "unconfigured, refused or malformed D100 policy staged a soldier");
        const auto voluntary=decide_candidate({true,100});
        check(voluntary.candidate.pixel==applicant.id&&
              voluntary.candidate.authority.chair==chair.id&&
              voluntary.candidate.mandate_since==w.tick&&
              voluntary.consent.assessed&&voluntary.consent.accepted&&
              military::recruitment::valid(voluntary.consent)&&
              voluntary.consent.organization==voluntary.candidate.authority.organization&&
              voluntary.consent.term_since==voluntary.candidate.authority.since&&
              voluntary.consent.chair==voluntary.candidate.authority.chair&&
              voluntary.consent.term_formed==voluntary.candidate.authority.formed&&
              applicant.military_service.status==military::service::Status::never&&
              !military::service::runtime_admitted(voluntary.candidate.service_book),
              "actual authorized adult failed read-only voluntary D100 staging");
        const auto consent_repeat=decide_candidate({true,100});
        check(consent_repeat.consent.face==voluntary.consent.face&&
              consent_repeat.candidate.pixel==voluntary.candidate.pixel,
              "repeated live staged candidate was permitted to reroll");
        // Reuse an already physically crafted local stone implement, not an
        // invented military weapon. A named custody lock excludes garment
        // assembly from borrowing the same finite implement.
        const auto local_tile=unsigned(applicant.y)*width+applicant.x;
        auto& materials=state->wild.raw_hides;
        auto& local_stone=w.tiles[local_tile].stone;
        local_stone=2;
        const auto assign=[&](military::recruitment::Policy policy) noexcept {
            return military::training_equipment::assign_for_volunteer(
                w,materials,state->knowledge,sites,farms,state->residences,
                state->upkeep.roles,chair,applicant,7,nullptr,policy);
        };
        check(!assign({true,100})&&!materials.tools.custodian[local_tile],
              "military equipment was issued without manufactured stock");
        check(material_tools::craft(materials.tools,local_tile,local_stone)&&
              local_stone==1&&materials.tools.crafted==1&&hides::valid(materials,w.tick),
              "existing stone-tool production failed finite material accounting");
        check(!assign({})&&!assign({true,0})&&!assign({true,101}),
              "invalid/unconfigured/refused consent claimed physical equipment");
        // An independently forged holder can leave an arithmetically
        // conserved ledger, but does not establish custody by a live Pixel.
        // The next volunteer must not receive equipment from that world.
        auto ghost_book=std::make_unique<hides::Store>(materials);
        const auto ghost_tile=(local_tile+1)%material_tools::slots;
        constexpr std::uint64_t ghost_id=UINT64_C(999999);
        ghost_book->tools.remaining[ghost_tile]=construction::tools::durability;
        ++ghost_book->tools.crafted;
        ghost_book->tools.custodian[ghost_tile]=ghost_id;
        ++ghost_book->tools.active_custodies;
        check(!live_citizen(w,ghost_id)&&hides::valid(*ghost_book,w.tick)&&
              !material_tools::custodians_match_world(ghost_book->tools,w)&&
              !military::training_equipment::assign_for_volunteer(
                  w,*ghost_book,state->knowledge,sites,farms,state->residences,
                  state->upkeep.roles,chair,applicant,7,nullptr,{true,100})&&
              !ghost_book->tools.custodian[local_tile]&&
              ghost_book->tools.custodian[ghost_tile]==ghost_id,
              "forged existing tool custodian permitted further military checkout");
        ghost_book.reset();
        check(assign({true,100})&&materials.tools.custodian[local_tile]==applicant.id&&
              materials.tools.active_custodies==1&&
              !assign({true,100})&&!material_tools::use(materials.tools,local_tile)&&
              !material_tools::can_repair(materials.tools,local_tile,local_stone)&&
              hides::valid(materials,w.tick),
              "duplicate/civilian use of a named local training implement");
        check(!material_tools::custodians_match_world(materials.tools,w),
              "a staged volunteer without actual admission entered a durable checkpoint");
        storage::Writer equipment_bytes;
        storage::lab_ecology::fields(equipment_bytes,*state);
        auto equipment_snapshot=std::make_unique<storage::lab_ecology::Snapshot>();
        storage::Reader equipment_reader{equipment_bytes.bytes,0,equipment_bytes.bytes.size()};
        storage::lab_ecology::fields(equipment_reader,*equipment_snapshot);
        check(equipment_reader.pos==equipment_bytes.bytes.size()&&
              equipment_snapshot->wild.raw_hides.tools.custodian[local_tile]==applicant.id&&
              equipment_snapshot->wild.raw_hides.tools.active_custodies==1&&
              equipment_snapshot->wild.raw_hides.tools.remaining[local_tile]==
                  materials.tools.remaining[local_tile]&&
              hides::valid(equipment_snapshot->wild.raw_hides,w.tick),
              "named equipment custody did not survive the real ecology codec");
        // Equipment cannot be reserved indefinitely for a civilian whose
        // service has only been staged and never published.
        const auto other_tile=(local_tile+1)%material_tools::slots;
        auto& other_stone=w.tiles[other_tile].stone;
        other_stone=1;
        check(material_tools::craft(materials.tools,other_tile,other_stone)&&
              !material_tools::assign(materials.tools,other_tile,applicant.id)&&
              !materials.tools.custodian[other_tile]&&hides::valid(materials,w.tick),
              "one unadmitted candidate held two independent workshop tools");
        check(material_tools::reconcile_custodians(materials.tools,w)&&
              !materials.tools.active_custodies&&
              !materials.tools.custodian[local_tile]&&
              material_tools::available(materials.tools,local_tile,local_stone)&&
              hides::valid(materials,w.tick),
              "a staged but unadmitted volunteer permanently locked civilian equipment");
        check(assign({true,100})&&materials.tools.active_custodies==1,
              "released pre-enlistment custody could not be staged anew");
        check(material_tools::release(materials.tools,local_tile,applicant.id)&&
              material_tools::available(materials.tools,local_tile,local_stone)&&
              !materials.tools.custodian[local_tile]&&
              !materials.tools.active_custodies&&hides::valid(materials,w.tick),
              "equipment custody release destroyed or duplicated physical stock");
        check(!military::labor::prepare_enlistment(w,state->knowledge,sites,farms,
                  state->residences,state->upkeep.roles,w.descendants[0],applicant,1,nullptr).authority.organization,
              "chair cannot enlist another polity's member");
        // Controlled standing-duty fixture: current role, not a past repair.
        auto& shelter=state->upkeep.roles[construction::hut];
        const auto saved_shelter=shelter;
        shelter.manager=applicant.id;
        shelter.since=shelter.last_near=w.tick;
        ++shelter.assignments;
        check(infrastructure::has_responsibility(state->upkeep.roles,applicant.id)&&
              !military::labor::civilian_release_ready(state->knowledge,sites,farms,
                  state->upkeep.roles,applicant.id)&&!prepare().authority.organization&&
              applicant.military_service.status==military::service::Status::never&&
              shelter.manager==applicant.id,
              "standing shelter duty cannot be vacated by recruitment preflight");
        shelter=saved_shelter;
        check(prepare().authority.organization==7,"release guard reads current responsibility");
        // Controlled previously paid independent occupation. The shared book
        // owns the employment identity; an idle action is not release evidence.
        const auto saved_jobs=applicant.career_time;
        check(career::work_time::credit(applicant.career_time,
                  unsigned(career::registry::Role::material_processor),w.tick-1)&&
              valid_career_time(applicant,w.tick)&&applicant.career_time.occupation&&
              !prepare().authority.organization,
              "independent primary occupation cannot be silently withdrawn");
        applicant.career_time=saved_jobs;
        check(prepare().authority.organization==7,"unoccupied candidate remains eligible");
        scope.reserve(w,applicant.id);
        check(!prepare().authority.organization&&
              !decide_candidate({true,100}).candidate.pixel,
              "a voluntary decision cannot bypass the reserved civilian labor slot");
    }
    // Expand only copied test worlds to seven actual affiliated people,
    // the minimum at the explicitly selected 15% emergency ceiling.
    // Additional residents have no rations or combat inclination.
    const auto populate_force_fixture=[](integrated::State& copy){
        auto& world=copy.world;
        unsigned added=0;
        for(unsigned k=0;k<construction::site_count&&added<3;++k){
            auto& hut=copy.sites.sites[k];
            if(construction::kind_at(k)!=construction::hut||hut.stage!=construction::Stage{})continue;
            hut.stage=construction::Stage::complete;hut.tile=width+6;
            hut.started=100+k*2;hut.finished=hut.started+1;
            check(infrastructure::initialize(copy.shelter_conditions[k],hut),"force fixture shelter");
            for(unsigned bed=0;bed<housing::beds_per_hut&&added<3;++bed){
                auto& resident=world.descendants[world.descendant_count++];
                resident=Citizen{};resident.id=world.next_citizen_id++;
                resident.birth_tick=1;resident.health=100;resident.x=6;resident.y=1;
                resident.personality.fill(50);resident.birth_personality=resident.personality;
                check(housing::admit(world,copy.sites,copy.shelter_conditions,copy.residences,k,resident),
                      "actual force fixture resident");
                // Keep the housing claim real while excluding this adult
                // from recruitment via no carried rations and zero inclination.
                resident.combat_inclination=0;
                ++added;
            }
        }
        check(added==3&&military::population::count(world,copy.sites,copy.farms,
              copy.residences,7).living==7,"seven actual affiliated residents");
    };
    // Controlled existing abstract material stocks; never grant equipment
    // merely from knowledge. Exercise the actual paid producer transaction.
    ++w.tick;applicant.action=Action::idle;
    auto& stock=state->wild.raw_hides;
    auto& gear=state->military_equipment;
    const auto tile=unsigned(applicant.y)*width+applicant.x;
    stock.produced=stock.converted=stock.water_used=stock.stone_used=stock.work_used=2;
    stock.prepared_count=1;stock.prepared[0]={static_cast<std::uint16_t>(tile),2};
    stock.bindings.count=1;stock.bindings.produced=2;
    stock.bindings.lots[0]={static_cast<std::uint16_t>(tile),2};
    w.tiles[tile].stone=2;
    // The preceding real-council/custody regression already paid stone
    // for the workshop implement at this tile. Do not craft a duplicate.
    const auto existing_tool=stock.tools.remaining[tile];
    check(existing_tool>0&&
          material_tools::available(stock.tools,tile,w.tiles[tile].stone)&&
          hides::valid(stock,w.tick),
          "reuse earlier manufactured and released local workshop implement");
    auto* maker=discovery::insert_holder(state->knowledge,applicant.id);
    check(maker!=nullptr,"actual worker holder");
    military::production::Receipt receipt{};
    {
        project_labor::Scope projects;
        work_accident::Capture capture;
        check(!military::production::commit(w,state->knowledge,sites,farms,state->residences,
                  stock,gear,chair,applicant,7,nullptr,receipt)&&!gear.count&&!receipt.asset,
              "missing technology cannot manufacture");
        for(const auto tech:{discovery::stone_tools,discovery::cordage,discovery::hide_processing,
                             discovery::sewing,discovery::protective_armor}){
            maker->known=maker->known|discovery::tech_bit(tech);
            auto* level=discovery::reserve_annual(state->knowledge,0,tech);
            check(level!=nullptr,"retain required production capability");
            level->level=level->historical_max=1;
        }
        // A separate qualified adult fulfills actual candidate demand.
        // Copy the controlled state so the original authority regression
        // keeps its original population and inventory.
        {
            auto scheduled=std::make_unique<integrated::State>(*state);
            auto& sw=scheduled->world;
            auto& producer=sw.descendants[sw.descendant_count++];
            producer=Citizen{};producer.id=sw.next_citizen_id++;producer.birth_tick=1;
            producer.health=100;producer.x=applicant.x;producer.y=applicant.y;
            producer.personality.fill(50);producer.birth_personality=producer.personality;
            auto* holder=discovery::insert_holder(scheduled->knowledge,producer.id);
            check(holder!=nullptr,"scheduled producer holder");
            holder->community=0;holder->known=maker->known;
            check(housing::admit(sw,scheduled->sites,scheduled->shelter_conditions,
                      scheduled->residences,construction::hut,producer),
                  "separate actual resident producer");
            auto& sg=scheduled->military_equipment;
            auto& ss=scheduled->wild.raw_hides;
            military::production::Receipt scheduled_receipt{};
            project_labor::Scope scheduled_projects;
            work_accident::Capture scheduled_exposure;
            check(!military::production::advance(sw,scheduled->knowledge,scheduled->sites,
                      scheduled->farms,scheduled->residences,scheduled->upkeep.roles,ss,sg,
                      nullptr,scheduled_receipt)&&!sg.count&&!ss.equipment_made&&
                  ss.prepared[0].units==2&&ss.bindings.lots[0].units==2,
                  "population ceiling prevents surplus manufacture and material debit");
            populate_force_fixture(*scheduled);
            check(military::production::advance(sw,scheduled->knowledge,scheduled->sites,
                      scheduled->farms,scheduled->residences,scheduled->upkeep.roles,ss,sg,
                      nullptr,scheduled_receipt,{1500})&&scheduled_receipt.actor==producer.id&&
                  sg.count==1&&sg.manufactured==1&&ss.equipment_made==1&&
                  scheduled_exposure.pending().work.size()==1,
                  "actual demand schedules one separate paid producer");
            ++sw.tick;producer.action=Action::idle;
            {
                project_labor::Scope next_tick;
                check(!military::production::advance(sw,scheduled->knowledge,scheduled->sites,
                          scheduled->farms,scheduled->residences,scheduled->upkeep.roles,ss,sg,
                          nullptr,scheduled_receipt,{1500})&&sg.count==1&&ss.equipment_made==1,
                      "existing unissued protective item suppresses same-kind surplus");
            }
            // Newly available basic service production must not be blocked
            // forever by an unissued protective item of a different kind.
            for(const auto tech:{discovery::hafting,discovery::military_equipment}){
                holder->known=holder->known|discovery::tech_bit(tech);
                auto* level=discovery::reserve_annual(scheduled->knowledge,0,tech);
                check(level!=nullptr,"retain newly available basic equipment capability");
                level->level=level->historical_max=1;
            }
            {
                project_labor::Scope next_tick;
                check(military::production::advance(sw,scheduled->knowledge,scheduled->sites,
                          scheduled->farms,scheduled->residences,scheduled->upkeep.roles,ss,sg,
                          nullptr,scheduled_receipt,{1500})&&scheduled_receipt.kind==military::equipment::Kind::basic&&
                      sg.count==2&&ss.equipment_made==2&&
                      sg.assets[0].kind==military::equipment::Kind::protective&&
                      sg.assets[1].kind==military::equipment::Kind::basic&&
                      hides::valid(ss,sw.tick)&&military::equipment::valid(sw,sg),
                      "unissued protective stock cannot starve basic service procurement");
            }
        }
        // The material totals can balance even if another physical
        // workshop holds a completely fabricated custodian. Manufacture
        // must refuse that world before spending actual assembly materials.
        auto forged_stock=std::make_unique<hides::Store>(stock);
        const auto false_tile=(tile+2)%material_tools::slots;
        constexpr std::uint64_t false_owner=UINT64_C(999999);
        check(!forged_stock->tools.remaining[false_tile],
              "ghost workshop fixture requires an initially vacant tile");
        forged_stock->tools.remaining[false_tile]=construction::tools::durability;
        ++forged_stock->tools.crafted;
        forged_stock->tools.custodian[false_tile]=false_owner;
        ++forged_stock->tools.active_custodies;
        check(hides::valid(*forged_stock,w.tick)&&
              !material_tools::custodians_match_world(forged_stock->tools,w)&&
              !military::production::commit(w,state->knowledge,sites,farms,state->residences,
                  *forged_stock,gear,chair,applicant,7,nullptr,receipt)&&
              !gear.count&&!receipt.asset&&
              forged_stock->tools.custodian[false_tile]==false_owner&&
              forged_stock->equipment_made==0&&
              forged_stock->prepared[0].units==2&&
              forged_stock->bindings.lots[0].units==2,
              "forged global custodian spent real equipment inputs");
        forged_stock.reset();
        const auto role=career::work_time::index(unsigned(career::registry::Role::material_processor));
        const auto prior_paid=applicant.career_time.ticks[role];
        check(military::production::commit(w,state->knowledge,sites,farms,state->residences,
                  stock,gear,chair,applicant,7,nullptr,receipt)&&receipt.asset==1&&
              receipt.actor==applicant.id&&gear.assets[0].producer==applicant.id&&
              gear.assets[0].kind==military::equipment::Kind::protective&&
              stock.prepared[0].units==1&&stock.bindings.lots[0].units==1&&
              stock.tools.used==1&&stock.equipment_made==1&&gear.manufactured==1&&
              applicant.career_time.ticks[role]==prior_paid+1&&hides::valid(stock,w.tick)&&
              military::equipment::valid(w,gear),"real conserved paid protective output");
        check(!military::production::commit(w,state->knowledge,sites,farms,state->residences,
                  stock,gear,chair,applicant,7,nullptr,receipt)&&gear.count==1&&
              stock.equipment_made==1,"duplicate paid production refused");
    }
    // Same stock and work owner; different catalog capability and output.
    ++w.tick;applicant.action=Action::idle;
    {
        project_labor::Scope projects;
        work_accident::Capture capture;
        const auto basic=military::equipment::Kind::basic;
        auto* tech=discovery::reserve_annual(state->knowledge,0,discovery::military_equipment);
        check(tech!=nullptr,"basic equipment retained level");
        tech->level=tech->historical_max=1;
        maker->known=maker->known|discovery::tech_bit(discovery::military_equipment);
        check(!military::production::commit(w,state->knowledge,sites,farms,state->residences,
                  stock,gear,chair,applicant,7,nullptr,receipt,basic)&&gear.count==1&&
              stock.equipment_made==1,"missing intermediate capability refuses basic output");
        auto* haft=discovery::reserve_annual(state->knowledge,0,discovery::hafting);
        check(haft!=nullptr,"retained intermediate capability");
        haft->level=haft->historical_max=1;
        maker->known=maker->known|discovery::tech_bit(discovery::hafting);
        check(military::production::commit(w,state->knowledge,sites,farms,state->residences,
                  stock,gear,chair,applicant,7,nullptr,receipt,basic)&&receipt.asset==2&&
              receipt.kind==basic&&gear.count==2&&gear.assets[1].kind==basic&&
              stock.equipment_made==2&&gear.manufactured==2&&
              !stock.prepared_count&&!stock.bindings.count&&stock.tools.used==2&&
              hides::valid(stock,w.tick)&&military::equipment::valid(w,gear),
              "distinct conserved basic service load produced with retained prerequisites");
        storage::Writer mixed_bytes;
        c::fields(mixed_bytes,*state);
        auto mixed=std::make_unique<c::Snapshot>();
        storage::Reader mixed_reader{mixed_bytes.bytes,0,mixed_bytes.bytes.size()};
        c::fields(mixed_reader,*mixed);
        check(mixed_reader.pos==mixed_bytes.bytes.size()&&
              mixed->military_equipment.count==2&&
              mixed->military_equipment.assets[0].kind==military::equipment::Kind::protective&&
              mixed->military_equipment.assets[1].kind==basic&&mixed->military_equipment.manufactured==2,
              "mixed output kind survives actual economy codec");
    }
    // A separate, controlled recruit obtains real portable rations and
    // the previously manufactured basic asset. Do not modify the original
    // polity regression fixture or grant resources to the normal engine.
    {
        auto joined=std::make_unique<integrated::State>(*state);
        auto& jw=joined->world;
        auto& recruit=jw.descendants[jw.descendant_count++];
        recruit=Citizen{};recruit.id=jw.next_citizen_id++;recruit.birth_tick=1;
        recruit.health=100;recruit.strength=100;recruit.combat_inclination=100;
        recruit.x=applicant.x;recruit.y=applicant.y;
        recruit.personality.fill(50);recruit.birth_personality=recruit.personality;
        auto& jgear=joined->military_equipment;
        const auto* leader=live_citizen(jw,chair.id);
        check(leader&&housing::admit(jw,joined->sites,joined->shelter_conditions,
              joined->residences,construction::hut,recruit),"actual local adult recruit");
        auto& source=jw.tiles[unsigned(recruit.y)*width+recruit.x];
        source.food=40;source.water=40;recruit.hunger=6;
        ++jw.tick;recruit.action=Action::idle;
        {
            pollution_exposure::Scope exposure{jw,joined->animals.organic.pollution,nullptr};
            check(portable::gather(jw,recruit)&&recruit.carried.water==1,
                  "recruit receives actual potable portion");
        }
        ++jw.tick;recruit.action=Action::idle;
        {
            pollution_exposure::Scope exposure{jw,joined->animals.organic.pollution,nullptr};
            check(portable::gather(jw,recruit)&&recruit.carried.food==1,
                  "recruit receives actual edible portion");
        }
        ++jw.tick;recruit.action=Action::idle;
        namespace enlistment=military::admission;
        // Actual current chair term; the canonical D100 consent resolver
        // serves both read-only nominations and physical enlistment.
        const enlistment::Policy policy{true,99}; // explicit test, no live default
        const auto term=polity::authority_term(jw,joined->knowledge,joined->sites,
            joined->farms,joined->residences,*leader,7,nullptr);
        check(term.organization==7,"live chair term required for D100 admission");
        // Find one accepting seed for controlled physical admission. The
        // engine never retries consent to improve a refusal.
        for(std::uint64_t seed=1;seed<1000;++seed){
            jw.seed=seed;
            const auto d=military::recruitment::decide(jw,recruit,term,policy);
            if(d.assessed&&d.accepted)break;
        }
        project_labor::Scope actions;
        enlistment::Decision decision{};
        const auto invokeWithMaterial=[&](const hides::Store& material,
                                          std::uint64_t id,const enlistment::Policy& p) noexcept {
            return enlistment::enlist(jw,joined->knowledge,joined->sites,joined->farms,
                joined->residences,joined->upkeep.roles,jgear,material,
                *leader,recruit,7,id,nullptr,p,decision);
        };
        const auto invoke=[&](std::uint64_t id,const enlistment::Policy& p) noexcept {
            return invokeWithMaterial(joined->wild.raw_hides,id,p);
        };
        check(!invoke(1,policy)&&!invoke(2,{true,100})&&
              recruit.military_service.status==military::service::Status::never&&!jgear.assets[1].holder,
              "wrong equipment or unapproved decision policy cannot partially enlist");
        recruit.combat_inclination=0;
        check(!invoke(2,policy)&&!jgear.assets[1].holder,"unwilling recruit refused");
        recruit.combat_inclination=100;
        // Generic inventory validity alone accepts a physically living
        // holder, but canonical service custody also requires admission.
        jgear.assets[1].holder=recruit.id;
        jgear.assets[1].tile=military::equipment::carried_tile;
        check(military::equipment::valid(jw,jgear)&&
              !enlistment::valid_custody(jw,jgear),
              "unadmitted civilian cannot hold canonical military equipment");
        jgear.assets[1].holder=0;
        jgear.assets[1].tile=unsigned(recruit.y)*width+recruit.x;
        check(enlistment::valid_custody(jw,jgear),
              "restored unissued physical stock is valid");
        // A different held item must not poison the world after an
        // otherwise fully qualified new admission. Generic stock validity
        // knows only living holders; the service owner knows their terms.
        {
            const auto saved=jgear.assets[0];
            const auto received=jgear.received,manufactured=jgear.manufactured;
            check(jgear.count==2&&!saved.holder&&applicant.id!=recruit.id&&
                  live_citizen(jw,applicant.id)->military_service.status==
                      military::service::Status::never,
                  "distinct real civilian holder for admission custody regression");
            jgear.assets[0].holder=applicant.id;
            jgear.assets[0].tile=military::equipment::carried_tile;
            const auto staged=military::labor::prepare_voluntary_enlistment(
                jw,joined->knowledge,joined->sites,joined->farms,joined->residences,
                joined->upkeep.roles,*leader,recruit,7,nullptr,policy);
            check(staged.candidate.pixel==recruit.id&&staged.consent.accepted&&
                  military::equipment::valid(jw,jgear)&&
                  !enlistment::valid_custody(jw,jgear)&&
                  !project_labor::blocked(jw,recruit.id),
                  "otherwise eligible admission with unrelated invalid custody");
            const auto food=recruit.carried.food,water=recruit.carried.water;
            check(!invoke(2,policy)&&!decision.pixel&&
                  recruit.military_service.status==military::service::Status::never&&
                  !recruit.military_service.terms&&!jgear.assets[1].holder&&
                  jgear.assets[0].holder==applicant.id&&
                  jgear.received==received&&jgear.manufactured==manufactured&&
                  recruit.carried.food==food&&recruit.carried.water==water&&
                  !project_labor::blocked(jw,recruit.id),
                  "new enlistment must refuse unrelated invalid service custody atomically");
            jgear.assets[0]=saved;
            check(enlistment::valid_custody(jw,jgear),
                  "restored source-backed stock remains available for real admission");
        }
        const auto expected=military::recruitment::decide(jw,recruit,term,policy);
        ++jw.tick;
        check(military::recruitment::decide(jw,recruit,term,policy).face==expected.face,
              "no fresh consent reroll within mandate");
        // An internally conserved materials book can still falsely assert
        // fewer manufactured goods than the finished-item ledger. Neither
        // local item issue nor a new active service term may trust that gap.
        auto counterfeit=std::make_unique<hides::Store>(joined->wild.raw_hides);
        const auto item_tile=unsigned(recruit.y)*width+recruit.x;
        check(counterfeit->equipment_made==2&&!counterfeit->prepared_count&&
              !counterfeit->bindings.count&&counterfeit->bindings.consumed==2&&
              counterfeit->tools.used==2&&
              counterfeit->tools.remaining[item_tile]<construction::tools::durability,
              "real manufactured source mismatch preflight fixture");
        --counterfeit->equipment_made;
        counterfeit->prepared_count=1;
        counterfeit->prepared[0]={static_cast<std::uint16_t>(item_tile),1};
        --counterfeit->bindings.consumed;
        counterfeit->bindings.count=1;
        counterfeit->bindings.lots[0]={static_cast<std::uint16_t>(item_tile),1};
        --counterfeit->tools.used;
        ++counterfeit->tools.remaining[item_tile];
        check(hides::valid(*counterfeit,jw.tick)&&
              material_tools::custodians_match_world(counterfeit->tools,jw)&&
              military::equipment::valid(jw,jgear)&&
              jgear.manufactured!=counterfeit->equipment_made&&
              !invokeWithMaterial(*counterfeit,2,policy)&&
              recruit.military_service.status==military::service::Status::never&&
              !jgear.assets[1].holder&&jgear.manufactured==2,
              "counterfeit source stock entered real military service");
        counterfeit.reset();
        check(!military::recruitment::provisional_policy(101).configured&&
              military::recruitment::provisional_policy(0).acceptance_faces==0&&
              military::recruitment::provisional_policy(50).acceptance_faces==50&&
              military::recruitment::provisional_policy(100).acceptance_faces==99,
              "provisional inclination policy preserves D100 failure boundary");
        namespace force=military::population;
        static_assert(force::target(49)==0&&force::target(50)==1&&
            force::target(1000)==20&&force::target(1000000)==20000);
        static_assert(!force::vacancy({1000,20})&&force::vacancy({1000,19}));
        static_assert(force::target(1000,{1501})==0&&force::target(1000,{0})==0);
        // Independent full-population reference for the optimized census.
        const auto force_reference=[&](std::uint64_t org){
            force::Count counts{};
            for(unsigned n=0;n<jw.descendant_count;++n){
                const auto& c=jw.descendants[n];
                if(!c.health||c.id<3)continue;
                if(polity::membership(jw,joined->sites,joined->farms,
                        joined->residences,c).polity==org)++counts.living;
                if(c.military_service.status==military::service::Status::active&&
                   c.military_service.organization==org)++counts.active;
            }
            return counts;
        };
        const auto check_force_parity=[&](){
            const auto fast=force::count(jw,joined->sites,joined->farms,
                joined->residences,7);
            const auto slow=force_reference(7);
            check(fast.living==slow.living&&fast.active==slow.active,
                  "anchor census matches full military population reference");
        };
        check_force_parity();
        const auto actual_count=force::count(jw,joined->sites,joined->farms,
            joined->residences,7);
        check(actual_count.living>0&&actual_count.active==0,
              "force target derives from actual affiliated residents");
        // This intentionally tiny fixture cannot meet a strict 2% target.
        // Check the real scheduler refuses an otherwise ready candidate.
        check(!force::vacancy(actual_count)&&
              !enlistment::advance(jw,joined->knowledge,joined->sites,joined->farms,
                joined->residences,joined->upkeep.roles,jgear,joined->wild.raw_hides,
                nullptr,decision)&&!jgear.assets[1].holder,
              "ordinary recruitment ceiling blocks tiny polity");
        // A large local population need not occupy a fabricated bed for
        // the demographic limit. Test ordinary 2% admission on a copy.
        {
            auto regional=std::make_unique<integrated::State>(*joined);
            auto& rw=regional->world;
            const auto before=force::regional_counts(rw,regional->sites,regional->farms,
                regional->residences);
            check(!force::vacancy(before.for_organization(7)),
                  "ordinary ceiling starts below one");
            const auto tile=regional->sites.sites[construction::store_slot(1)].tile;
            for(unsigned i=0;i<50;++i){
                check(rw.descendant_count<rw.descendants.size(),"regional fixture capacity");
                auto& c=rw.descendants[rw.descendant_count++];
                c=Citizen{};c.id=rw.next_citizen_id++;c.health=100;c.birth_tick=1;
                c.x=tile%width;c.y=tile/width;
                check(!polity::membership(rw,regional->sites,regional->farms,
                    regional->residences,c).polity,"geography grants no political membership");
            }
            const auto after=force::regional_counts(rw,regional->sites,regional->farms,
                regional->residences);
            check(after.for_organization(7).living==before.for_organization(7).living+50&&
                  after.for_organization(1).living==before.for_organization(1).living&&
                  force::vacancy(after.for_organization(7)),
                  "unhoused local population counted exactly once");
            project_labor::Scope regional_tick;
            enlistment::Decision admitted{};
            check(enlistment::advance(rw,regional->knowledge,regional->sites,regional->farms,
                regional->residences,regional->upkeep.roles,regional->military_equipment,
                regional->wild.raw_hides,nullptr,admitted)&&
                admitted.pixel==recruit.id&&
                force::regional_counts(rw,regional->sites,regional->farms,
                    regional->residences).for_organization(7).active==1,
                "actual ordinary recruitment no longer requires fifty beds");
        }
        // Actual additional housed residents establish emergency capacity.
        populate_force_fixture(*joined);
        check_force_parity();
        // Real paid delivery to a consenting recruit at a different land
        // tile. A copied fixture keeps the direct admission case unchanged.
        {
            auto supply=std::make_unique<integrated::State>(*joined);
            auto& sw=supply->world;auto& sg=supply->military_equipment;
            auto& candidate=sw.descendants[5];
            auto& carrier=sw.descendants[4];
            check(candidate.id==recruit.id&&carrier.id==applicant.id,
                  "delivery fixture uses actual distinct residents");
            const auto from=sg.assets[1].tile;
            const auto to=from+1;
            sw.tiles[to].surface=Surface::land;
            candidate.x=to%width;candidate.y=to/width;
            carrier.x=from%width;carrier.y=from/width;
            carrier.action=Action::idle;
            const auto before=sg.transported,received=sg.received;
            project_labor::Scope supply_tick;
            work_accident::Capture supply_exposure;
            const auto deliver=[&]() noexcept {
                return military::supply::advance(sw,supply->knowledge,supply->sites,
                    supply->farms,supply->residences,supply->upkeep.roles,sg,nullptr,{1500});
            };
            // A survival action need not own a project-labor claim. The
            // transport owner must still reject it before moving stock or
            // charging a second paid task in this same tick.
            carrier.action=Action::gather;
            // Isolate this carrier: another idle colocated resident is
            // otherwise allowed to satisfy the same real delivery demand.
            for(const auto& other:sw.descendants)
                if(other.id&&other.id!=carrier.id&&other.id!=candidate.id&&
                   other.x==from%width&&other.y==from/width)
                    supply_tick.reserve(sw,other.id);
            check(!project_labor::blocked(sw,carrier.id)&&
                  !military::labor::deliver_equipment(sw,supply->knowledge,
                      supply->sites,supply->farms,supply->residences,sg,
                      *live_citizen(sw,chair.id),carrier,7,sg.assets[1].id,to,nullptr)&&
                  !deliver()&&sg.assets[1].tile==from&&
                  sg.transported==before&&sg.received==received&&
                  carrier.x==from%width&&carrier.y==from/width&&
                  carrier.action==Action::gather&&
                  supply_exposure.pending().work.empty()&&
                  !project_labor::blocked(sw,carrier.id),
                  "equipment delivery cannot overwrite a completed survival action");
            carrier.action=Action::idle;
            check(deliver()&&sg.assets[1].tile==to&&sg.assets[1].carrier==carrier.id&&
                  sg.transported==before+1&&sg.received==received&&!sg.assets[1].holder&&
                  carrier.x==candidate.x&&carrier.y==candidate.y&&
                  supply_exposure.pending().work.size()==1&&
                  project_labor::blocked(sw,carrier.id)&&!deliver(),
                  "paid delivery physically moves the same stock once");
            ++sw.tick;candidate.action=Action::idle;
            project_labor::Scope supplied_tick;
            enlistment::Decision admitted{};
            check(enlistment::advance(sw,supply->knowledge,supply->sites,supply->farms,
                    supply->residences,supply->upkeep.roles,sg,supply->wild.raw_hides,
                    nullptr,admitted,{1500})&&admitted.pixel==candidate.id&&
                  sg.assets[1].holder==candidate.id&&enlistment::valid_custody(sw,sg),
                  "actual delivered equipment enables later local admission");
        }

        const auto autonomous=[&]() noexcept {
            return enlistment::advance(jw,joined->knowledge,joined->sites,joined->farms,
                joined->residences,joined->upkeep.roles,jgear,joined->wild.raw_hides,
                nullptr,decision,{1500});
        };
        recruit.combat_inclination=0;
        check(!autonomous()&&!jgear.assets[1].holder,
              "autonomous recruitment cannot override zero willingness");
        recruit.combat_inclination=100;
        check(autonomous()&&decision.face==expected.face&&
              recruit.military_service.status==military::service::Status::active&&
              recruit.military_service.grade==military::service::Grade::recruit&&
              recruit.military_service.admission.asset==2&&jgear.assets[1].holder==recruit.id&&
              recruit.carried.food==1&&recruit.carried.water==1&&
              !founder_policy::may_work(recruit,jw.tick)&&
              enlistment::valid_custody(jw,jgear)&&valid_military_service(recruit,jw.tick),
              "atomic consent, real issue and civilian release with no duplicate ration debit");
        check_force_parity();
        check(!invoke(2,policy)&&recruit.military_service.terms==1,
              "duplicate admission refused");
        jgear.assets[1].holder=0;jgear.assets[1].tile=unsigned(recruit.y)*width+recruit.x;
        check(!enlistment::valid_custody(jw,jgear),"forged missing active custody rejected");
        jgear.assets[1].holder=recruit.id;jgear.assets[1].tile=military::equipment::carried_tile;
        storage::Writer person_bytes;
        storage::lab_biology::citizen_fields(person_bytes,recruit);
        Citizen restored{};
        storage::Reader person_reader{person_bytes.bytes,0,person_bytes.bytes.size()};
        storage::lab_biology::citizen_fields(person_reader,restored);
        check(person_bytes.bytes.size()==storage::lab_biology::citizen_bytes&&
              person_reader.pos==person_bytes.bytes.size()&&
              restored.military_service.admission.asset==2&&
              restored.military_service.admission.roll==expected.face&&
              military::service::runtime_admitted(restored.military_service),
              "admission proof survives actual citizen/archive codec");
        // The same actual admitted soldier can practice only on a later
        // shared labor tick, spending a real unit of issued condition.
        const auto practice=[&]() noexcept {
            return military::practice::advance(jw,jgear,joined->knowledge,
                joined->sites,joined->farms,joined->residences,nullptr);
        };
        check(!practice(),"new enlistment cannot also train on its admission tick");
        check(!enlistment::end_service(jw,recruit,jgear,joined->wild.raw_hides,
            military::service::Status::deserted,[]() noexcept{return true;})&&
            jgear.assets[1].holder==recruit.id,"same-tick exit refuses without losing equipment");
        ++jw.tick;
        project_labor::Scope training_tick;
        // Choose an accepting seed for this controlled transaction only.
        // Production never rerolls a refusal within the same tick.
        for(std::uint64_t seed=1;seed<1000;++seed){
            jw.seed=seed;
            if(military::practice::willing(jw,recruit))break;
        }
        check(military::practice::willing(jw,recruit)&&
              military::practice::willing(jw,recruit),
              "practice willingness uses stable personal D100 decision");
        const auto before_condition=jgear.assets[1].condition;
        check(practice()&&recruit.military_service.training==1&&
              recruit.military_service.duty==0&&
              jgear.assets[1].condition+1==before_condition&&
              recruit.carried.food==1&&recruit.carried.water==1&&
              enlistment::valid_custody(jw,jgear)&&!practice(),
              "actual practice conserves issued condition and exclusive action");
        lab::military_guard_cases::verify(*joined,recruit.id);
        ++jw.tick;
        jgear.assets[1].condition=1;
        project_labor::Scope exhausted_tick;
        check(!practice()&&recruit.military_service.training==1&&
              jgear.assets[1].condition==1&&enlistment::valid_custody(jw,jgear),
              "practice cannot invalidate mandatory active equipment custody");
        // Controlled additional real assembly inputs on a copy. The
        // ordinary force cap must not block a replacement for an existing
        // soldier. Original admission evidence survives the actual codec.
        {
            auto replacement=std::make_unique<integrated::State>(*joined);
            auto& rw=replacement->world;auto& rg=replacement->military_equipment;
            auto& rm=replacement->wild.raw_hides;
            auto& worker=rw.descendants[4];auto& soldier=rw.descendants[5];
            ++rw.tick;worker.action=Action::idle;soldier.action=Action::idle;
            ++rm.produced;++rm.converted;++rm.water_used;++rm.stone_used;++rm.work_used;
            rm.prepared_count=1;rm.prepared[0]={static_cast<std::uint16_t>(item_tile),1};
            ++rm.bindings.produced;rm.bindings.count=1;
            rm.bindings.lots[0]={static_cast<std::uint16_t>(item_tile),1};
            military::production::Receipt made{};
            {
                project_labor::Scope make_tick;work_accident::Capture exposure;
                check(hides::valid(rm,rw.tick)&&military::production::advance(rw,
                      replacement->knowledge,replacement->sites,replacement->farms,
                      replacement->residences,replacement->upkeep.roles,rm,rg,nullptr,made,{0})&&
                      made.kind==military::equipment::Kind::basic&&rg.count==3&&rg.manufactured==3,
                      "real replacement manufacture independent of new recruitment quota");
                check(!military::replacement::advance(rw,replacement->knowledge,
                      replacement->sites,replacement->farms,replacement->residences,rg,rm,nullptr),
                      "same tick manufacture cannot replace service load");
            }
            ++rw.tick;worker.action=Action::idle;
            // Separate remote delivery fixture uses the very same paid
            // manufactured replacement. Zero recruitment quota must not
            // suppress sustainment of an existing active term.
            {
                auto remote=std::make_unique<integrated::State>(*replacement);
                auto& dw=remote->world;auto& dg=remote->military_equipment;
                auto& carrier=dw.descendants[4];auto& active=dw.descendants[5];
                const unsigned from=dg.assets[2].tile,to=from+1;
                dw.tiles[to].surface=Surface::land;
                active.x=to%width;active.y=to/width;
                carrier.x=from%width;carrier.y=from/width;
                carrier.action=Action::idle;active.action=Action::idle;
                project_labor::Scope delivery_tick;work_accident::Capture exposure;
                check(portable::prepare_service_ration(dw,active,true)&&
                      active.action==Action::idle,"supplied active soldier retains duty action");
                check(military::supply::advance(dw,remote->knowledge,remote->sites,remote->farms,
                      remote->residences,remote->upkeep.roles,dg,nullptr,{0})&&
                      dg.assets[2].tile==to&&dg.assets[2].carrier==carrier.id&&
                      exposure.pending().work.size()==1&&!dg.assets[2].holder,
                      "paid replacement transport independent of recruitment vacancy");
                check(!military::replacement::advance(dw,remote->knowledge,remote->sites,
                      remote->farms,remote->residences,dg,remote->wild.raw_hides,nullptr),
                      "delivered replacement cannot be issued on transport tick");
                ++dw.tick;
                project_labor::Scope issue_tick;
                check(military::replacement::advance(dw,remote->knowledge,remote->sites,
                      remote->farms,remote->residences,dg,remote->wild.raw_hides,nullptr)&&
                      military::service::current_asset(active.military_service)==3&&
                      active.military_service.admission.asset==2&&
                      enlistment::valid_custody(dw,dg),"remote replacement completes existing service term");
            }
            project_labor::Scope exchange_tick;
            const auto exchange=[&]() noexcept {
                return military::replacement::advance(rw,replacement->knowledge,replacement->sites,
                    replacement->farms,replacement->residences,rg,rm,nullptr);
            };
            check(exchange()&&rg.count==2&&rg.retired==1&&rg.received==3&&
                  !military::equipment::find(rg,2)&&rg.assets[1].id==3&&
                  rg.assets[1].holder==soldier.id&&soldier.military_service.admission.asset==2&&
                  soldier.military_service.replacement_asset==3&&
                  soldier.military_service.replacement_tick==rw.tick&&
                  soldier.military_service.training==1&&enlistment::valid_custody(rw,rg)&&
                  !exchange(),"retire spent load and issue real replacement once");
            storage::Writer bytes;storage::lab_biology::citizen_fields(bytes,soldier);
            Citizen loaded{};storage::Reader reader{bytes.bytes,0,bytes.bytes.size()};
            storage::lab_biology::citizen_fields(reader,loaded);
            check(reader.pos==bytes.bytes.size()&&bytes.bytes.size()==storage::lab_biology::citizen_bytes&&
                  loaded.military_service.admission.asset==2&&
                  military::service::current_asset(loaded.military_service)==3&&
                  valid_military_service(loaded,rw.tick),"replacement proof and admission history round trip");
        }
        // A physically lost organization must not leave permanent active
        // labor exclusion. Copy the admitted, trained world so the
        // separate manual exit cases below retain their original state.
        {
            auto orphan=std::make_unique<integrated::State>(*joined);
            auto& ow=orphan->world;
            auto& og=orphan->military_equipment;
            auto* person=live_citizen(ow,recruit.id);
            check(person!=nullptr,"actual orphan service identity");
            auto& store=orphan->sites.sites[construction::store_slot(1)];
            const auto original_store=store;
            const auto count=og.received,retired=og.retired;
            const auto condition=og.assets[1].condition;
            const auto reconcile=[&]() noexcept {
                return military::service_reconciliation::advance(ow,orphan->sites,
                    og,orphan->wild.raw_hides);
            };
            ++ow.tick;
            project_labor::Scope orphan_tick;
            // Vacancy is not disappearance, and a resumable abandoned
            // building still owns the same physical institution identity.
            food_council::at(orphan->farms,1)={};
            check(!reconcile(),"vacant office is not orphaned service");
            store.stage=construction::Stage::abandoned;
            check(!reconcile(),"retained structure identity prevents premature discharge");
            store=original_store;
            store.started=ow.tick-1;store.finished=ow.tick;
            check(reconcile()&&
                  person->military_service.status==military::service::Status::demobilized&&
                  person->military_service.training==1&&
                  person->military_service.admission.asset==2&&
                  !og.assets[1].holder&&og.assets[1].condition==condition&&
                  og.received==count&&og.retired==retired&&
                  enlistment::valid_custody(ow,og)&&
                  project_labor::blocked(ow,person->id)&&!reconcile(),
                  "lost organization releases real equipment and service exactly once");
            ++ow.tick;
            project_labor::Scope next_orphan_tick;
            check(founder_policy::may_work(*person,ow.tick)&&
                  !project_labor::blocked(ow,person->id),
                  "demobilized citizen can return to civilian labor next tick");
        }
        const auto release=[&](military::service::Status reason,bool approved) noexcept {
            return enlistment::end_service(jw,recruit,jgear,joined->wild.raw_hides,
                reason,[&]() noexcept{return approved;});
        };
        ++jw.tick;
        const auto received=jgear.received,retired=jgear.retired;
        const auto exit_condition=jgear.assets[1].condition;
        check(!release(military::service::Status::deserted,false)&&
              enlistment::valid_custody(jw,jgear)&&
              recruit.military_service.status==military::service::Status::active,
              "unverified admitted exit preserves service and equipment");
        check(release(military::service::Status::deserted,true)&&
              recruit.military_service.status==military::service::Status::deserted&&
              recruit.military_service.admission.asset==2&&
              !jgear.assets[1].holder&&jgear.assets[1].tile==item_tile&&
              jgear.assets[1].condition==exit_condition&&jgear.received==received&&
              jgear.retired==retired&&enlistment::valid_custody(jw,jgear)&&
              !release(military::service::Status::deserted,true),
              "verified admitted exit returns conserved physical equipment once");
    }
    // Restore the remote fixture before testing independent dissolution.
    place(construction::store_slot(1),width+41,7);
    place(construction::field_slot(1),width+40,5);
    w.descendants[2].x=40;w.descendants[3].x=41;
    ++w.tick;w.descendants[0].x=60;
    check(food_council::reconcile(w,state->knowledge,sites,farms,nullptr)&&
          !farms.council.chair&&!farms.council.store&&!farms.council.fields&&
          farms.council.ended==1&&farms.council.last_store==1&&
          second.chair==6&&second.coordinated==1&&second.ended==0&&second.mandate_since,
          "one council dissolves without disturbing another");
    check(polity::identity(sites,farms,0)==1&&
          !polity::authorizes(w,state->knowledge,sites,farms,state->residences,w.descendants[0],1,nullptr)&&
          polity::authorizes(w,state->knowledge,sites,farms,state->residences,w.descendants[3],7,nullptr),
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
          polity::authorizes(w,state->knowledge,sites,farms,state->residences,w.descendants[4],1,nullptr)&&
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
    check(!polity::authorizes(w,state->knowledge,sites,farms,state->residences,w.descendants[4],1,nullptr)&&
          !food_council::trade_authority(w,state->knowledge,sites,farms,0,1,nullptr).source,
          "stale authority cannot act on the activation tick");
    check(food_council::reconcile(w,state->knowledge,sites,farms,nullptr)&&
          !farms.council.chair&&!second.chair&&!second.mandate_since&&
          second.mandate_last_decision&&farms.council.ended==ended+1&&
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
    check(storage::deposit(*w,sites,reserve,c,k.get())&&reserve.lots.expiry[1]==w->tick+252&&
          reserve.lots.expiry[0]==original+240&&tile.food==98&&reserve.deposited==2,
          "actual local knowledge extends only new paid batch");
    local->level=0;
    ++w->tick;
    check(storage::deposit(*w,sites,reserve,c,k.get())&&reserve.lots.expiry[1]==w->tick+240&&reserve.lots.expiry[2]==original+253&&
          tile.food==97&&storage::valid(reserve),
          "lost capability returns new deposits to baseline without resetting old food");
    storage::spoil(original+242,reserve);
    check(reserve.balance==1&&reserve.spoiled==2&&storage::valid(reserve),
          "only due portions expire; improved batch retains its own deadline");
    storage::spoil(original+253,reserve);
    check(!reserve.balance&&reserve.spoiled==3&&storage::valid(reserve),
          "higher-level batch expires at its actual deadline");
    auto corrupt=reserve;corrupt.deposited=0;corrupt.withdrawn=UINT64_MAX;corrupt.spoiled=1;
    check(!storage::valid(corrupt),"overflowing forged food ledger refused");
}
static void check_military_labor(){
    auto w=std::make_unique<World>();
    w->tick=20*ticks_per_year;w->descendant_count=1;w->next_citizen_id=4;
    auto& c=w->descendants[0];c.id=3;c.health=100;c.x=1;c.y=1;
    // Isolated labor primitive fixture, not a canonical world admission.
    c.combat_inclination=50;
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
    {
        project_labor::Scope scope;
        check(!military::labor::credit(*w,c,true,nullptr,actual)&&!debits,
              "supplied but unadmitted proposal cannot earn duty");
    }
    // This unit fixture exercises only the shared labor adapter. Supply
    // a structurally valid admission receipt explicitly; the separate
    // integrated recruit fixture tests the real government/equipment owner.
    c.military_service.admission={1,4,c.military_service.enlisted,50,50,50,1};
    check(military::service::runtime_admitted(c.military_service)&&
          valid_military_service(c,w->tick),"isolated admitted labor fixture");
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
    // A second controlled service term consumes one *physically sourced*
    // practice-tool wear unit through the same shared military labor claim.
    ++w->tick;c.action=Action::idle;
    check(military::service::enlist(c.military_service,c.id,c.birth_tick,w->tick,1,0,
        []() noexcept{return true;}),"staged second military term");
    c.military_service.admission={2,4,c.military_service.enlisted,50,50,50,1};
    check(valid_military_service(c,w->tick),"isolated second admitted term");
    const auto local=unsigned(c.y)*width+c.x;
    auto material=std::make_unique<hides::Store>();
    source.stone=1;
    check(!military::training_equipment::credit_training(*w,c,*material,nullptr)&&
          !material->military_practice_uses,
          "military training manufactured free equipment");
    check(material_tools::craft(material->tools,local,source.stone)&&
          !source.stone&&material_tools::assign(material->tools,local,c.id)&&
          hides::valid(*material,w->tick)&&
          material_tools::custodians_match_world(material->tools,*w),
          "existing stone craft and exclusive tool custody invalid");
    // The training transaction must not debit a genuine local trainee when
    // an unrelated held tool in the same store claims a nonexistent Pixel.
    auto phantom_material=std::make_unique<hides::Store>(*material);
    const auto phantom_tile=(local+1)%material_tools::slots;
    constexpr std::uint64_t phantom_id=UINT64_C(999999);
    phantom_material->tools.remaining[phantom_tile]=construction::tools::durability;
    ++phantom_material->tools.crafted;
    phantom_material->tools.custodian[phantom_tile]=phantom_id;
    ++phantom_material->tools.active_custodies;
    const auto training_before=c.military_service.training;
    const auto wear_before=phantom_material->tools.remaining[local];
    {
        project_labor::Scope refuse_scope;
        check(!live_citizen(*w,phantom_id)&&hides::valid(*phantom_material,w->tick)&&
              !material_tools::custodians_match_world(phantom_material->tools,*w)&&
              !military::training_equipment::credit_training(*w,c,*phantom_material,nullptr)&&
              c.military_service.training==training_before&&
              phantom_material->military_practice_uses==0&&
              phantom_material->tools.remaining[local]==wear_before&&
              phantom_material->tools.custodian[local]==c.id,
              "invalid second custodian permitted paid military training wear");
    }
    phantom_material.reset();
    // Quantities alone cannot prove that a named custodian exists or owns
    // only one physically local tool. Reject forged checkpoint ownership.
    auto foreign=std::make_unique<material_tools::Book>(material->tools);
    foreign->custodian[local]=4; // never admitted into this live World
    check(material_tools::valid(*foreign)&&
          !material_tools::custodians_match_world(*foreign,*w),
          "nonexistent equipment custodian passed full-world validation");
    foreign=std::make_unique<material_tools::Book>(material->tools);
    const auto adjacent=(local+1)%material_tools::slots;
    foreign->remaining[adjacent]=construction::tools::durability;
    foreign->custodian[adjacent]=c.id; // duplicate owner, distinct workshop
    ++foreign->crafted;
    ++foreign->active_custodies;
    check(material_tools::valid(*foreign)&&
          !material_tools::custodians_match_world(*foreign,*w),
          "one Pixel forged simultaneous custody of two local tools");
    foreign.reset();
    // A forged tool-production ledger cannot silently release the physical
    // item or corrupt named custody while the accounting invariant is false.
    auto forged_release=std::make_unique<material_tools::Book>(material->tools);
    forged_release->crafted=0;
    const auto before_held=forged_release->active_custodies;
    const auto before_stock=forged_release->remaining[local];
    check(!material_tools::valid(*forged_release)&&
          !material_tools::release(*forged_release,local,c.id)&&
          forged_release->custodian[local]==c.id&&
          forged_release->active_custodies==before_held&&
          forged_release->remaining[local]==before_stock,
          "forged production ledger released physical equipment custody");
    // A forged custodian and positive durability do not prove manufactured
    // inventory. A rejected practice action must not alter either counter.
    auto forged_tool=std::make_unique<material_tools::Book>(material->tools);
    forged_tool->crafted=0;
    const auto forged_wear=forged_tool->remaining[local];
    const auto forged_debits=forged_tool->used;
    std::uint16_t impossible_stone=1;
    const auto spare_tile=(local+1)%material_tools::slots;
    check(!material_tools::valid(*forged_tool)&&
          !material_tools::use_assigned(*forged_tool,local,c.id)&&
          !material_tools::craft(*forged_tool,spare_tile,impossible_stone)&&
          impossible_stone==1&&forged_tool->crafted==0&&
          forged_tool->remaining[local]==forged_wear&&
          forged_tool->used==forged_debits,
          "forged production ledger spent a tool or charged raw stone");
    forged_tool.reset();
    // The civilian/public tool debit must independently refuse invalid
    // production provenance even when no custodian currently holds it.
    auto forged_unassigned=std::make_unique<material_tools::Book>(material->tools);
    check(material_tools::release(*forged_unassigned,local,c.id),
          "tool debit fixture requires a legitimately released local item");
    forged_unassigned->crafted=0;
    const auto pre_use=forged_unassigned->used;
    const auto pre_wear=forged_unassigned->remaining[local];
    check(!material_tools::valid(*forged_unassigned)&&
          !material_tools::use(*forged_unassigned,local)&&
          forged_unassigned->used==pre_use&&
          forged_unassigned->remaining[local]==pre_wear,
          "ordinary workshop use debited invalid physical inventory");
    forged_unassigned.reset();
    // Real service admission spends the current action opportunity.
    // A just-enlisted soldier cannot also train in the same tick.
    ++w->tick;c.action=Action::idle;
    {
        project_labor::Scope scope;
        check(military::training_equipment::credit_training(*w,c,*material,nullptr)&&
              material->military_practice_uses==1&&
              material->tools.remaining[local]==construction::tools::durability-1&&
              material->tools.custodian[local]==c.id&&
              !material_tools::use(material->tools,local)&&
              c.military_service.training==2&&hides::valid(*material,w->tick),
              "actual finite training wear did not credit one exclusive duty");
        check(!military::training_equipment::credit_training(*w,c,*material,nullptr)&&
              material->military_practice_uses==1,
              "repeated same-tick service duplicated tool wear");
    }
    // Even an otherwise plausible, repairable worn item must not absorb
    // stone when the cumulative production/use receipt is inconsistent.
    auto invalid_repair=std::make_unique<material_tools::Book>(material->tools);
    check(material_tools::release(*invalid_repair,local,c.id),
          "test requires an existing released-but-worn workshop implement");
    invalid_repair->used=0;
    std::uint16_t repair_stone=1;
    check(!material_tools::valid(*invalid_repair)&&
          material_tools::can_repair(*invalid_repair,local,repair_stone)&&
          !material_tools::repair(*invalid_repair,local,repair_stone)&&
          repair_stone==1&&invalid_repair->repairs==0&&
          invalid_repair->remaining[local]==construction::tools::durability-1,
          "forged tool-use history admitted a material-consuming repair");
    invalid_repair.reset();
    // A genuinely active service book retains a local training assignment,
    // unlike a staged civilian who never received service admission.
    check(material_tools::reconcile_custodians(material->tools,*w)&&
          material->tools.custodian[local]==c.id&&
          material->tools.active_custodies==1,
          "an active trainee lost existing physical equipment before use");
    // Death returns custodianship to the existing tile. It does not create
    // a new stone implement or cancel the wear already paid for.
    const auto remaining=material->tools.remaining[local];
    c.x=2;
    check(material_tools::reconcile_custodians(material->tools,*w)&&
          !material->tools.active_custodies&&!material->tools.custodian[local]&&
          material->tools.remaining[local]==remaining,
          "relocated Pixel retained a nonportable workshop tool");
    c.x=1;
    check(material_tools::assign(material->tools,local,c.id)&&
          material->tools.active_custodies==1,
          "existing workshop implement could not be reissued after relocation");
    c.health=0;
    check(material_tools::reconcile_custodians(material->tools,*w)&&
          !material->tools.active_custodies&&!material->tools.custodian[local]&&
          material->tools.remaining[local]==remaining&&
          hides::valid(*material,w->tick),
          "deceased military custodian left phantom equipment or lost stock");
    material->tools.custodian[local]=3;
    check(!material_tools::valid(material->tools),
          "forged custody without conserved counter was admitted");
    material->tools.custodian[local]=0;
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
              world->archive[i].citizen.id==batch->rows[i].id&&
              world->archive[i].event_id==proposal.year&&
              world->archive[i].event_kind==DeathEventKind::asteroid,
              "extinction receipts and actual death archive disagree");
    namespace history=storage::lab_full_history;
    history::Segment segment{1,world->seed,0,{}};
    segment.records.push_back(world->archive[0]);
    const auto bytes=history::encode(segment);
    const auto restored=history::decode(bytes,1);
    check(restored.records[0].event_id==proposal.year&&
          restored.records[0].event_kind==DeathEventKind::asteroid&&
          history::encode(restored)==bytes,"specific fatal event survives immutable archive segment");
    auto invalid=restored.records[0];invalid.event_kind=DeathEventKind::nuclear_warfare;
    check(!valid_death_outcome(invalid),"disaster cannot be mislabeled nuclear warfare");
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
    // The physical batch still appears edible, but its producer's accounting
    // says no unit was deposited. It cannot suppress a real confrontation.
    reserve.deposited=0;
    check(!storage::valid_local(reserve)&&
          local_conflict::runtime::available(*w,pair,3,supplies)[local_conflict::confront]&&
          local_conflict::runtime::available(*w,pair,4,supplies)[local_conflict::confront]&&
          reserve.balance==1&&reserve.lots.count==1&&w->tiles[tile].food==1,
          "forged unproduced reserve suppressed an otherwise real scarcity conflict");
    reserve.deposited=1;
    reserve.spoiled=1;
    check(!storage::valid_local(reserve)&&
          local_conflict::runtime::available(*w,pair,3,supplies)[local_conflict::confront]&&
          reserve.balance==1&&reserve.lots.count==1,
          "spoiled accounting was mistaken for conserved alternate food");
    reserve.spoiled=0;
    check(storage::valid_local(reserve)&&
          !local_conflict::runtime::available(*w,pair,3,supplies)[local_conflict::confront],
          "restored real reserve ledger was not recognized as alternate food");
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
static void check_equipment_custody(){
    auto w=std::make_unique<World>();
    auto b=std::make_unique<military::equipment::Book>();
    namespace e=military::equipment;
    w->tick=20*ticks_per_year;w->next_citizen_id=4;w->descendant_count=1;
    auto& c=w->descendants[0];c.id=3;c.health=100;c.x=1;c.y=1;c.birth_tick=0;
    unsigned delivered=1; // Controlled external finished-asset fixture.
    auto consume=[&]() noexcept {if(!delivered)return false;--delivered;return true;};
    const auto tile=width+1;
    check(e::receive(*b,*w,1,7,tile,e::Kind::basic,100,consume)&&!delivered&&
          !e::receive(*b,*w,1,7,tile,e::Kind::basic,100,consume)&&b->count==1,
          "one delivered asset; replay cannot create a second");
    ++w->tick;
    check(!e::transport(*b,*w,1,8,c,tile+1)&&
          !e::transport(*b,*w,1,7,c,tile+2)&&
          e::transport(*b,*w,1,7,c,tile+1)&&
          !e::transport(*b,*w,1,7,c,tile+1)&&b->transported==1&&
          b->assets[0].tile==tile+1&&b->assets[0].carrier==c.id&&
          b->assets[0].transport_from==tile&&b->assets[0].transport_to==tile+1,
          "real item moved exactly once; wrong polity and nonlocal move refused");
    c.x=2;
    ++w->tick;
    check(!e::issue(*b,*w,1,8,c)&&e::issue(*b,*w,1,7,c)&&
          !e::issue(*b,*w,1,7,c)&&e::valid(*w,*b),"exclusive local custody");
    auto state=std::make_unique<integrated::State>();state->military_equipment=*b;
    storage::Writer bytes;c::fields(bytes,*state);
    auto restored=std::make_unique<c::Snapshot>();
    storage::Reader reader{bytes.bytes,0,bytes.bytes.size()};c::fields(reader,*restored);
    check(reader.pos==reader.limit&&restored->military_equipment.assets[0].holder==3&&
          restored->military_equipment.received==1&&restored->military_equipment.transported==1&&
          restored->military_equipment.assets[0].transport_to==tile+1,
          "nonempty inventory and transport provenance codec roundtrip");
    ++w->tick;
    check(e::wear(*b,*w,1,c,1)&&b->assets[0].condition==99&&!e::wear(*b,*w,1,c,1),
          "one actual wear transaction per tick");
    ++w->tick;w->archive_count=1;w->archive[0]={c,w->tick,DeathCause::dehydration};
    w->descendant_count=0;
    check(e::reconcile_deaths(*b,*w)&&b->assets[0].holder==0&&b->assets[0].tile==tile+1&&
          b->assets[0].condition==99&&e::reconcile_deaths(*b,*w),"death drops actual item without duplication");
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
        check_equipment_custody();
        lab::military_demobilization_cases::verify();
        lab::military_exit_cases::verify();
        check_unified_food_preservation();
#ifdef PG_CARGO_FIXTURE_ONLY
        std::cout<<"PASS unified fertilizer cargo capacity and death reconciliation\n";
        return 0;
#endif
#endif
        auto sim=std::make_unique<integrated::Simulation>();
        check(sim->create(41),"economy fixture founding rejected");
        for(unsigned i=0;i<12;++i)check(sim->step(60),"economy fixture step failed");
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
