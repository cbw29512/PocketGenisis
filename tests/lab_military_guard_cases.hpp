#pragma once
#include "../core/military_guard.hpp"
#include "../core/military_war_transaction.hpp"
#include "../core/integrated_world.hpp"
#include <memory>
#include <stdexcept>

namespace genesis::lab::military_guard_cases {
inline void verify(const integrated::State& original,std::uint64_t id){
    const auto check=[](bool ok,const char* why){if(!ok)throw std::runtime_error(why);};
    namespace history=military::service_history;
    struct Capture {
        unsigned promotions{};bool valid{true};std::uint64_t pixel{},tick{};
        Capture(){
            if(history::sink)throw std::runtime_error("duplicate service fixture observer");
            history::context=this;
            history::sink=[](void* ctx,const history::Receipt& r) noexcept {
                auto& self=*static_cast<Capture*>(ctx);
                self.valid=self.valid&&history::valid(r);
                if(r.kind==history::Kind::promoted){++self.promotions;self.pixel=r.pixel;self.tick=r.tick;}
                else if(r.kind!=history::Kind::exited)self.valid=false;
            };
        }
        ~Capture(){history::sink=nullptr;history::context=nullptr;}
    } captured;
    auto copy=std::make_unique<integrated::State>(original);
    auto& w=copy->world;auto& gear=copy->military_equipment;
    const auto slot=live_slot(w,id);
    check(slot>=2&&slot<live_capacity,"guard fixture actual recruit");
    auto& c=w.descendants[slot-2];auto& b=c.military_service;
    const auto& station=copy->sites.sites[construction::store_slot(1)];
    const auto food=c.carried.food,water=c.carried.water;
    {
        auto ration_state=std::make_unique<integrated::State>(original);
        auto& rw=ration_state->world;
        auto& soldier=rw.descendants[slot-2];
        const auto& store=ration_state->sites.sites[construction::store_slot(1)];
        auto& reserve=storage::local_state(ration_state->reserve,1);
        // Controlled conserved inventory fixture: record previously eaten
        // carried stock and seed one actual stored portion for transfer.
        rw.supplies.consumed_food+=soldier.carried.food;
        soldier.carried.food=0;soldier.carried.food_until=0;
        soldier.x=store.tile%width;soldier.y=store.tile/width;
        soldier.action=Action::idle;soldier.hunger=6;soldier.thirst=0;
        reserve={};const auto deadline=rw.tick+100;
        reserve.balance=reserve.deposited=1;
        check(storage::batches::add(reserve.lots,deadline),"actual ration lot fixture");
        const auto gathered=rw.supplies.gathered_food;
        const auto ration_credit=rw.supplies.community_ration_food;
        // A staged enlistment has a syntactically valid service book but
        // no completed admission. Neither paid labor nor ration issue owns
        // the authority to turn that proposal into an actual soldier.
        const auto admitted=soldier.military_service.admission;
        soldier.military_service.admission={};
        check(!storage::issue_ration_at(rw,store,reserve,soldier)&&
              reserve.balance==1&&!reserve.withdrawn&&!soldier.carried.food&&
              rw.supplies.gathered_food==gathered&&
              rw.supplies.community_ration_food==ration_credit,
              "unadmitted service cannot withdraw community ration");
        soldier.military_service.admission=admitted;
        check(storage::issue_ration_at(rw,store,reserve,soldier)&&
              soldier.carried.food==1&&soldier.carried.food_until==deadline&&
              soldier.hunger==6&&soldier.action==Action::gather&&
              !reserve.balance&&reserve.withdrawn==1&&
              rw.supplies.gathered_food==gathered+1&&
              rw.supplies.community_ration_food==ration_credit+1&&storage::valid_local(reserve)&&
              portable::valid_ledger(rw)&&!storage::issue_ration_at(rw,store,reserve,soldier),
              "store ration transfers one existing portion without meal relief or duplicate debit");
    }
    {
        auto rejected=std::make_unique<integrated::State>(original);
        auto& rw=rejected->world;
        auto& soldier=rw.descendants[slot-2];
        soldier.action=Action::idle;soldier.hunger=12;
        const auto held=soldier.carried.food;
        const auto deadline=soldier.carried.food_until;
        check(held&&deadline>rw.tick,"portable ration debit fixture");
        rw.supplies.consumed_food=rw.supplies.gathered_food;
        const auto consumed=rw.supplies.consumed_food;
        check(!portable::take(rw,soldier,soldier,false)&&
              soldier.carried.food==held&&soldier.carried.food_until==deadline&&
              rw.supplies.consumed_food==consumed,
              "unbacked portable food debit refuses without changing holdings");
        rw.supplies=original.world.supplies;
#ifdef PG_LAB_EXTERNAL_SUPPLY_ACCOUNTING
        // The same remaining credit cannot fund both archived dead stock
        // and a living soldier's meal after history retirement.
        rw.supplies.external_dead_food=rw.supplies.gathered_food-
            rw.supplies.consumed_food-rw.supplies.spoiled_food;
        const auto archived_before=rw.supplies.consumed_food;
        check(!portable::take(rw,soldier,soldier,false)&&
              soldier.carried.food==held&&soldier.carried.food_until==deadline&&
              rw.supplies.consumed_food==archived_before,
              "archived dead stock cannot fund living portable debit");
        rw.supplies=original.world.supplies;
#endif
        const auto before=rw.supplies.consumed_food;
        check(portable::take(rw,soldier,soldier,false)&&
              soldier.carried.food+1==held&&rw.supplies.consumed_food==before+1&&
              portable::valid_ledger(rw),
              "backed portable food debit reconciles existing ledger");
    }
    const auto watch=[&]() noexcept {
        return military::guard::watch(w,c,gear,copy->knowledge,copy->sites,
                    copy->farms,copy->residences,nullptr);
    };
    auto named=std::make_unique<military::readiness::Roster>();
    const auto readiness=[&]() noexcept {
        return military::readiness::capture(w,copy->knowledge,copy->sites,
            copy->farms,copy->residences,gear,c.military_service.organization,nullptr,c.id,named.get());
    };
    {
        const auto admitted=b.admission;
        b.admission={};
        check(!military::labor::eligible(w,c,nullptr),
              "staged service cannot enter paid duty");
        b.admission=admitted;
    }
    const auto supplied=readiness();
    check(supplied.valid&&supplied.active==1&&supplied.ready==1&&supplied.strength&&supplied.requested_ready&&
          !military::command::vacancy(supplied)&&supplied.side().strength==supplied.strength,
          "actual supplied force, no appointment in one-person militia");
    check(named->size==1&&named->members[0].pixel==id&&
          named->members[0].asset==military::service::current_asset(b)&&
          named->members[0].organization==b.organization&&named->members[0].term==b.terms&&
          named->members[0].strength==supplied.strength&&named->members[0].health==c.health,
          "named strategic participant is the exact actual readiness contribution");
    namespace war=military::war;
    static_assert(war::casualty_faces(10,true,50)==10&&
                  war::casualty_faces(10,false,50)==20&&
                  war::casualty_faces(1,true,0)==1&&
                  war::raw_damage(10)==900&&war::raw_damage(0)==1000);
    // Controlled proposal fixture only; the live transaction independently
    // requires a real accepted government assessment and complete receipt.
    military::escalation::Assessment proposed{};
    proposed.accepted=true;proposed.tick=w.tick;
    proposed.incident=local_conflict::event_namespace|1;
    proposed.aggressor=b.organization;proposed.defender=1;
    proposed.severity=10;proposed.proposed.outcome=military::contest::Outcome::contested;
    proposed.proposed.winner=1;
    const auto event=war::event_id(proposed.incident);
    check(event>proposed.incident&&!war::event_id(event)&&!war::event_id(1),
          "strategic war event identity is distinct and cannot be relabeled");
    const auto seed=w.seed;
    bool injured=false,unharmed=false;
    for(std::uint64_t n=1;n<=1000&&!(injured&&unharmed);++n){
        w.seed=n;war::Row row{},again{};
        check(war::plan_member(w,named->members[0],proposed,event,row)&&
              war::plan_member(w,named->members[0],proposed,event,again)&&
              row.roll==again.roll&&row.severity==again.severity&&
              row.hit.health_after==again.hit.health_after&&c.health==named->members[0].health,
              "individual war planning replays without changing health");
        check(row.roll>=1&&row.roll<=100&&
              event_magnitude::valid(row.severity,row.roll<=row.winning_faces),
              "D100 casualty followed only on admission by local D10");
        injured|=row.hit.damage!=0;unharmed|=row.hit.damage==0;
    }
    w.seed=seed;
    check(injured&&unharmed,"actual roster member can suffer or avoid casualties");
    const auto freshness=c.carried.food_until;c.carried.food_until=w.tick;
    const auto shortfall=readiness();c.carried.food_until=freshness;
    check(shortfall.valid&&shortfall.active==1&&!shortfall.ready&&!shortfall.strength&&!shortfall.requested_ready&&!named->size,
          "ration shortage removes readiness without removing the soldier");
    military::readiness::Snapshot roster{};
    roster.valid=true;roster.ready=military::command::band_minimum;
    check(military::command::vacancy(roster),"bounded band vacancy");
    roster.appointed=1;
    check(!military::command::vacancy(roster),"no duplicate band vacancy");
    const auto train=[&]() noexcept {
        return military::practice::train(w,c,gear,copy->knowledge,copy->sites,
                    copy->farms,copy->residences,nullptr);
    };
    ++w.tick;c.action=Action::idle;
    {
        project_labor::Scope tick;
        const auto saved=c.carried.food_until;c.carried.food_until=w.tick;
        check(!watch()&&!b.duty,"expired ration cannot support guard duty");
        c.carried.food_until=saved;
        const auto old=copy->farms.extra_councils[0].mandate_since;
        copy->farms.extra_councils[0].mandate_since=0;
        const auto training=b.training;
        check(!watch()&&!b.duty&&!train()&&b.training==training,
              "revoked permission refuses both guard duty and training");
        copy->farms.extra_councils[0].mandate_since=old;
        // Actual path from an adjacent-to-station route one step away.
        check(workplace_responsibility::distance(c,station)==2,"guard travel fixture distance");
        check(watch()&&workplace_responsibility::distance(c,station)==1&&
              !b.duty&&project_labor::blocked(w,id)&&!watch(),
              "paid movement toward reserve does not earn a watch");
    }
    ++w.tick;c.action=Action::idle;
    {
        project_labor::Scope tick;
        check(watch()&&b.duty==1&&b.training==1&&b.grade==military::service::Grade::recruit&&
              b.last_action==w.tick&&!watch()&&!train()&&
              c.carried.food==food&&c.carried.water==water,
              "real watch uses one service action, no duplicate food debit or premature rank");
    }
    // Exercise actual paid training and watches through the first review
    // milestone, without forging experience counters or elapsed-year rank.
    for(unsigned n=1;n<military::guard::warrior_actions;++n){
        ++w.tick;c.action=Action::idle;
        {
            project_labor::Scope tick;
            for(std::uint64_t seed=1;seed<1000;++seed){
                w.seed=seed;if(military::practice::willing(w,c))break;
            }
            check(train(),"actual credited guard qualification practice");
        }
        ++w.tick;c.action=Action::idle;
        {
            project_labor::Scope tick;
            check(watch(),"actual credited guard qualification watch");
            check(b.grade==(n+1==military::guard::warrior_actions?
                      military::service::Grade::warrior:military::service::Grade::recruit),
                  "rank depends on completed service milestone");
        }
    }
    check(b.training==military::guard::warrior_actions&&b.duty==military::guard::warrior_actions&&
          b.last_promotion==w.tick&&valid_military_service(c,w.tick)&&
          military::admission::valid_custody(w,gear)&&portable::valid_ledger(w),
          "earned individual grade preserves real custody and ration conservation");
    check(captured.valid&&captured.promotions==1&&captured.pixel==id&&captured.tick==w.tick,
          "actual earned promotion emits one committed lifetime transition");
    auto strategic=[&]() noexcept {
        return military::readiness::capture(w,copy->knowledge,copy->sites,
            copy->farms,copy->residences,gear,b.organization,nullptr,id,named.get(),true);
    };
    check(!strategic().ready,"already credited watch cannot also count in war");
    ++w.tick;c.action=Action::idle;
    const auto available=strategic();
    check(available.valid&&available.ready==1&&named->size==1,"fresh paid strategic action available");
    proposed.tick=w.tick;
    war::Row paid{};
    check(war::plan_member(w,named->members[0],proposed,event,paid),
          "plan cost for actual ready participant");
    const auto before_duty=b.duty;
    const auto before_condition=military::equipment::find(gear,paid.member.asset)->condition;
    // Matching an expired ration receipt is not sufficient: the debit
    // must independently consult the same live readiness predicate.
    const auto original_deadline=c.carried.food_until;
    c.carried.food_until=w.tick;
    auto expired=paid;expired.member.food_until=w.tick;
    check(!war::charge(w,c,gear,expired,nullptr)&&b.duty==before_duty&&
          military::equipment::find(gear,paid.member.asset)->condition==before_condition,
          "matching expired ration refuses strategic duty without wear");
    c.carried.food_until=original_deadline;
    auto forged=paid;++forged.condition_after;
    auto missing=paid;missing.member.water=0;
    check(!war::charge(w,c,gear,missing,nullptr)&&b.duty==before_duty,
          "forged ration receipt cannot charge strategic duty");
    check(!war::charge(w,c,gear,forged,nullptr)&&b.duty==before_duty&&
          military::equipment::find(gear,paid.member.asset)->condition==before_condition,
          "incorrect reserved condition refuses without paying duty");
    check(war::charge(w,c,gear,paid,nullptr)&&b.duty==before_duty+1&&
          military::equipment::find(gear,paid.member.asset)->condition+1==before_condition&&
          b.last_action==w.tick&&!war::charge(w,c,gear,paid,nullptr)&&!strategic().ready&&
          military::admission::valid_custody(w,gear)&&portable::valid_ledger(w),
          "actual war duty and equipment debit once, without duplicate ration consumption");
    auto& materials=copy->wild.raw_hides;
    const auto asset_id=paid.member.asset;
    check(!military::admission::end_service(w,c,gear,materials,military::service::Status::deserted,
          []() noexcept{return true;}),
          "ordinary exit cannot return a same-tick changed asset");
    check(military::admission::end_service(w,c,gear,materials,military::service::Status::deserted,
          []() noexcept{return true;},paid.condition_after)&&
          b.status==military::service::Status::deserted&&b.ended==w.tick&&
          !military::equipment::find(gear,asset_id)->holder&&
          military::equipment::find(gear,asset_id)->condition==paid.condition_after&&
          military::admission::valid_custody(w,gear),
          "verified war exit returns the actual worn asset and preserves service history");
}
}
