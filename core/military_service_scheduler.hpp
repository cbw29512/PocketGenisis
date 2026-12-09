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
};
inline bool valid(const Policy& p) noexcept {
    return p.interval&&p.training_target&&p.wear&&p.wear<=UINT16_MAX&&
        recruitment::valid(p.consent.fitness)&&p.consent.baseline>=10&&
        p.consent.baseline<probability::full&&p.exit.interval&&
        p.exit.baseline>=100&&p.exit.baseline<probability::full&&
        p.merit.minimum_training&&p.merit.minimum_training<=p.training_target&&
        p.merit.review_interval&&p.merit.baseline>=100&&p.merit.baseline<probability::full;
}
struct Report {unsigned exit_reviews{},departures{},training{},duty{},reviews{},offers{},enlisted{};};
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
                        const bool training=b.training<p.training_target;
                        if(runtime::duty(stock,w,knowledge,sites,farms,homes,c,office,asset.id,
                                         training,p.wear,eden)){
                            if(training){
                                ++result.training;
                                if(runtime::review(stock,w,knowledge,sites,farms,homes,c,
                                   office,p.merit,eden)!=runtime::Review::ineligible)++result.reviews;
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
