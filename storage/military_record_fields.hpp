#pragma once
// Shared byte visitors: archive receipts must use precisely the same
// field order and integer widths as the authoritative checkpoint.
#include "byte_codec.hpp"
namespace genesis::storage::military_wire {
template<class IO,class T> inline void service(IO& io,T& service){
    io.field(service.organization);io.field(service.first_enlisted);io.field(service.enlisted);
    io.field(service.ended);io.field(service.terms);io.field(service.training);io.field(service.duty);
    io.field(service.last_action);io.field(service.last_promotion);io.field(service.prior_occupation);
    io.field(service.grade);io.field(service.status);
    io.field(service.offered);io.field(service.offer_organization);io.field(service.offer_term);
    io.field(service.offer_faces);io.field(service.offer_roll);
    io.field(service.last_training);io.field(service.review_tick);io.field(service.review_term);
    io.field(service.review_organization);io.field(service.review_grade);
    io.field(service.review_faces);io.field(service.review_roll);
    io.field(service.exit_checked);io.field(service.exit_organization);
    io.field(service.exit_enlisted);io.field(service.exit_faces);io.field(service.exit_roll);
    io.field(service.command_since);io.field(service.command_term);io.field(service.command_serial);
    io.field(service.command_chair);io.field(service.command_minimum);
}
template<class IO,class T> inline void mandate(IO& io,T& mandate){
    io.field(mandate.organization);io.field(mandate.chair);io.field(mandate.term);
    io.field(mandate.serial);io.field(mandate.decided);io.field(mandate.revoked);
    io.field(mandate.fields);io.field(mandate.winning_faces);io.field(mandate.roll);
}
template<class IO,class T> inline void production(IO& io,T& r){
    auto& t=r.trial;
    io.field(t.tick);io.field(t.actor);io.field(t.organization);
    io.field(t.winning_faces);io.field(t.roll);io.field(t.loss_roll);
    io.field(r.community);io.field(r.asset);io.field(r.paid_before);io.field(r.paid_after);
    io.field(r.tile);io.field(r.condition);io.field(r.planned_a);io.field(r.planned_b);
    io.field(r.before_a);io.field(r.before_b);io.field(r.after_a);io.field(r.after_b);
    io.field(r.tool_before);io.field(r.tool_after);
    for(auto& n:r.loss)io.field(n);
}
template<class IO,class T> inline void peace(IO& io,T& p){
    io.field(p.decision);io.field(p.tick);io.field(p.duration);io.field(p.until);
    auto consent=[&](auto& c){
        io.field(c.chair);io.field(c.term);io.field(c.serial);io.field(c.faces);io.field(c.roll);
    };
    consent(p.a);consent(p.b);
}
template<class IO,class T> inline void deployment(IO& io,T& d){
    io.field(d.decision);io.field(d.tick);io.field(d.winner);
    io.field(d.strength_a);io.field(d.strength_b);io.field(d.offset);io.field(d.count);
    io.field(d.roll_a);io.field(d.roll_b);io.field(d.tie);
    io.field(d.policy.person);io.field(d.policy.condition);io.field(d.policy.wear);
    io.field(d.policy.physical);io.field(d.policy.training);io.field(d.policy.training_cap);
    io.field(d.policy.protective_wear);
}
template<class IO,class T> inline void member(IO& io,T& m){
    io.field(m.actor);io.field(m.organization);io.field(m.asset);io.field(m.before);
    io.field(m.after);io.field(m.grade);io.field(m.food);io.field(m.water);
    io.field(m.duty_before);io.field(m.duty_after);
    io.field(m.food_until);io.field(m.water_burden);
    io.field(m.water_source_plus_one);io.field(m.tile);
    for(auto& n:m.immunity)io.field(n);
    for(auto& n:m.resistance)io.field(n);
    io.field(m.training);io.field(m.protection_asset);io.field(m.protection_before);
    io.field(m.protection_after);io.field(m.strength);io.field(m.endurance);
}
template<class IO,class T> inline void effect(IO& io,T& e){
    io.field(e.decision);io.field(e.policy.winning_harm);io.field(e.policy.losing_harm);
    io.field(e.policy.departure);for(auto& n:e.policy.damage)io.field(n);
    for(auto& n:e.policy.impairment)io.field(n);
    io.field(e.policy.protection_bp);
}
template<class IO,class T> inline void row(IO& io,T& row){
    io.field(row.actor);io.field(row.roll);io.field(row.raw);
    io.field(row.before);io.field(row.after);io.field(row.effect);
    io.field(row.impairment_before);io.field(row.impairment_after);io.field(row.harm_faces);
}
template<class IO,class T> inline void decision(IO& io,T& d){
    io.field(d.tick);io.field(d.id);io.field(d.initiator);io.field(d.defender);
    io.field(d.chair);io.field(d.term);io.field(d.serial);io.field(d.faces);io.field(d.roll);
    auto force=[&](auto& f){
        io.field(f.ready);io.field(f.condition);io.field(f.protection);io.field(f.food);io.field(f.water);
    };
    force(d.attacking);force(d.defending);
}
template<class IO,class T> inline void proposal(IO& io,T& e){
    io.field(e.pair);decision(io,e.decision);
}
}
