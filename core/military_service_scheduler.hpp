#pragma once
#ifndef PG_LAB_MVP_WIRING_EXPERIMENT
#error "Service scheduling requires unified laboratory profile"
#endif
#include "military_exit_review.hpp"
#include "military_command.hpp"

namespace genesis::military::scheduler {
// Explicit qualification inputs, not default balance. A missing policy
// disables this dispatcher. It cannot create stock or an authorized office.
struct Policy {
    std::uint64_t interval{},training_target{};
    unsigned wear{};
    runtime::ConsentPolicy consent{};
    runtime::ExitPolicy exit{};
    runtime::MeritPolicy merit{};
    // Optional per-grade command review inputs. Zero means not admitted.
    std::array<command::Policy,service::grade_count> command_reviews{};
};
inline bool valid(const Policy& p) noexcept {
    unsigned previous=0;
    for(unsigned grade=0;grade<p.command_reviews.size();++grade){
        const auto& c=p.command_reviews[grade];const auto& m=c.merit;
        if(!c.minimum_roster){
            if(m.minimum_training||m.minimum_duty||m.review_interval||m.baseline||m.modifier)return false;
            continue;
        }
        if(grade<unsigned(service::Grade::band_leader)||
           c.minimum_roster<command::minimum_supported_roster(grade)||
           c.minimum_roster<=previous||c.minimum_roster>descendant_capacity||
           !m.minimum_training||!m.review_interval||m.baseline<100||
           m.baseline>=probability::full)return false;
        previous=c.minimum_roster;
    }
    return p.interval&&p.training_target&&p.wear&&p.wear<=UINT16_MAX&&
        recruitment::valid(p.consent.fitness)&&p.consent.baseline>=10&&
        p.consent.baseline<probability::full&&p.exit.interval&&
        p.exit.baseline>=100&&p.exit.baseline<probability::full&&
        p.merit.minimum_training&&p.merit.minimum_training<=p.training_target&&
        p.merit.review_interval&&p.merit.baseline>=100&&p.merit.baseline<probability::full;
}
struct Report {unsigned exit_reviews{},departures{},training{},duty{},reviews{},offers{},enlisted{},command_reviews{},reissued{};};
// A qualified review may need further paid training beyond the initial
// target. Ordinary duty is interleaved so review attempts cannot starve
// experience or continuously consume all available work.
inline bool review_training(const service::Book& b,std::uint64_t tick,
        const runtime::MeritPolicy& p) noexcept {
    return b.last_action>b.last_training&&b.duty>=p.minimum_duty&&
        (!b.review_tick||(tick>b.review_tick&&tick-b.review_tick>=p.review_interval));
}
inline unsigned command_target(const service::Book& b) noexcept {
    const unsigned grade=unsigned(b.grade);
    if(grade<unsigned(service::Grade::veteran))return 0;
    const auto target=grade>=unsigned(service::Grade::band_leader)&&!b.command_since?grade:grade+1;
    return target<service::grade_count?target:0;
}
template<class Farms>
inline Report advance(equipment::Stock& stock,World& w,const discovery::State& knowledge,
        const construction::State& sites,const Farms& farms,const housing::State& homes,
        const Policy* policy,const founder_policy::Sanctuary* eden) noexcept {
    Report result{};
    if(!policy||!valid(*policy)||!w.tick||!project_labor::active||
       !eden||!founder_policy::valid(*eden)||!stock.produced||
       !equipment::valid_custody(stock,w))return result;
    const auto& p=*policy;
    // Exit review is independent of supplies and government authorization.
    // Iterate actual living IDs, including active members who lost equipment.
    for(std::size_t i=0;i<w.descendant_count;++i){
        auto& c=w.descendants[i];const auto& b=c.military_service;
        if(b.status!=service::Status::active||w.tick<=b.enlisted||
           w.tick-b.enlisted<p.exit.interval||
           (b.exit_checked&&w.tick-b.exit_checked<p.exit.interval))continue;
        const auto outcome=runtime::consider_exit(stock,w,c,p.exit,eden);
        if(outcome!=runtime::Departure::ineligible)++result.exit_reviews;
        if(outcome==runtime::Departure::deserted)++result.departures;
    }
    // Re-resolve the asset after a paid action: a condition debit can
    // retire it and compact the sorted stock. Never skip the next item.
    for(unsigned i=0;i<stock.count;){
        const auto asset=stock.assets[i];
        if(asset.kind==equipment::Kind::primitive&&asset.holder){
            const auto slot=live_slot(w,asset.holder);
            if(slot>=2&&slot<live_capacity){
                auto& c=w.descendants[slot-2];const auto& b=c.military_service;
                const auto last=std::max(b.enlisted,b.last_action);
                if(w.tick>last&&w.tick-last>=p.interval){
                    for(unsigned office=0;office<construction::store_count;++office){
                        if(food_council::at(farms,office).store!=asset.organization)continue;
                        const unsigned grade=unsigned(b.grade);
                        const auto target=command_target(b);
                        const auto& appointment=p.command_reviews[target];
                        bool extra=grade<unsigned(service::Grade::veteran)&&review_training(b,w.tick,p.merit);
                        if(target&&appointment.minimum_roster&&review_training(b,w.tick,appointment.merit)){
                            const auto counts=command::roster(stock,w,b.organization,*eden);
                            const auto below=command::lower(counts,target);
                            const unsigned self=grade<target?1u:0u;
                            extra=below>=self&&below-self>=appointment.minimum_roster-1;
                        }
                        const bool training=b.training<p.training_target||extra;
                        if(runtime::duty(stock,w,knowledge,sites,farms,homes,c,office,asset.id,
                                         training,p.wear,eden)){
                            if(training){
                                ++result.training;
                                if(grade<unsigned(service::Grade::veteran)){
                                    if(runtime::review(stock,w,knowledge,sites,farms,homes,c,
                                       office,p.merit,eden)!=runtime::Review::ineligible)++result.reviews;
                                }else if(target&&appointment.minimum_roster&&
                                    command::review(stock,w,knowledge,sites,farms,homes,c,office,
                                        static_cast<service::Grade>(target),appointment,eden)!=runtime::Review::ineligible)
                                    ++result.command_reviews;
                            }else ++result.duty;
                        }
                        break;
                    }
                }
            }
        }
        if(i<stock.count&&stock.assets[i].id==asset.id)++i;
    }
    // Spare locally produced inventory is a hard cap on new offers.
    // Actual residents are visited in stable order, without inventing
    // vacant jobs or conscripting the standing civilian workforce.
    bool spare=false;
    for(unsigned i=0;i<stock.count;++i)
        if(stock.assets[i].kind==equipment::Kind::primitive&&!stock.assets[i].holder){spare=true;break;}
    if(!spare)return result;
    // Restore an existing member's missing inventory before creating
    // another permanent service obligation. A retired item is never
    // revived; this is a different real, unassigned local asset.
    // Walk actual live members in the existing stable roster order.
    for(unsigned i=0;i<stock.count;++i){
        const auto asset=stock.assets[i];
        if(asset.kind!=equipment::Kind::primitive||asset.holder)continue;
        unsigned office=0;
        for(;office<construction::store_count;++office)
            if(food_council::at(farms,office).store==asset.organization)break;
        if(office==construction::store_count)continue;
        for(std::size_t j=0;j<w.descendant_count;++j){
            auto& person=w.descendants[j];
            if(person.military_service.status!=service::Status::active||
               person.military_service.organization!=asset.organization||
               person.x>=width||person.y>=height||unsigned(person.y)*width+person.x!=asset.tile||
               equipment::has_kind(stock,person.id,equipment::Kind::primitive))continue;
            if(equipment::issue_action(stock,w,knowledge,sites,farms,homes,person,office,asset.id,eden)){
                ++result.reissued;break;
            }
        }
    }
    const auto members=polity::census(w,sites,farms,homes);
    for(unsigned i=0;i<stock.count;++i){
        const auto asset=stock.assets[i];
        if(asset.kind!=equipment::Kind::primitive||asset.holder)continue;
        unsigned office=0;
        for(;office<construction::store_count;++office)
            if(food_council::at(farms,office).store==asset.organization)break;
        if(office==construction::store_count)continue;
        recruitment::Candidate best{};
        for(const auto& member:members){
            if(!member.id||member.affiliation.polity!=asset.organization||
               member.affiliation.source!=polity::Source::residence)continue;
            const auto slot=live_slot(w,member.id);
            if(slot<2||slot>=live_capacity)continue;
            auto& c=w.descendants[slot-2];
            if(c.x>=width||c.y>=height||unsigned(c.y)*width+c.x!=asset.tile)continue;
            const auto candidate=recruitment::assess(w,knowledge,sites,farms,homes,c,
                office,p.consent.fitness,eden);
            const auto& b=c.military_service;
            if(!candidate.actor||!candidate.ration_ready||!discovery::available(c)||
               is_ill(c)||discovery::is_researcher(knowledge,c.id)||
               b.offered>=w.tick||(b.offer_organization==candidate.organization&&
               b.offer_term==candidate.term))continue;
            if(recruitment::preferred(candidate,best))best=candidate;
        }
        if(!best.actor)continue;
        const auto slot=live_slot(w,best.actor);
        if(slot<2||slot>=live_capacity)continue;
        const auto outcome=runtime::offer(stock,w,knowledge,sites,farms,homes,
            w.descendants[slot-2],office,asset.id,p.consent,eden);
        if(outcome!=runtime::Admission::ineligible)++result.offers;
        if(outcome==runtime::Admission::enlisted)++result.enlisted;
    }
    return result;
}
}
