#pragma once
#include "lab_military_history.hpp"
#include <map>
#include <array>

namespace genesis::lab::military_individual {
namespace svc=military::service;
namespace auth=military::mandate;
namespace wire=storage::military_wire;
struct Service {std::uint64_t birth{};svc::Book book{};};
struct Mandate {std::uint64_t formed{};auth::Book book{};};
struct Snapshot {
    std::map<std::uint64_t,Service> living;
    std::array<Mandate,construction::store_count> mandates{};
};
inline bool nonempty(const svc::Book& book) noexcept {
    return !svc::runtime_admitted(book);
}
inline storage::Writer encode(const Service& row){
    storage::Writer out;wire::service(out,row.book);return out;
}
inline storage::Writer encode(const Mandate& row){
    storage::Writer out;wire::mandate(out,row.book);return out;
}
inline bool same(const Service& a,const Service& b){
    return a.birth==b.birth&&encode(a).bytes==encode(b).bytes;
}
inline bool same(const Mandate& a,const Mandate& b){
    return a.formed==b.formed&&encode(a).bytes==encode(b).bytes;
}
template<class S> inline Snapshot capture(const S& state){
    Snapshot next;
    const auto& w=state.world;
    for(std::size_t i=0;i<w.descendant_count;++i){
        const auto& p=w.descendants[i];
        if(nonempty(p.military_service))
            next.living.emplace(p.id,Service{p.birth_tick,p.military_service});
    }
    for(unsigned i=0;i<next.mandates.size();++i){
        const auto& c=food_council::at(state.farms,i);
        if(c.military.decided)next.mandates[i]={c.formed,c.military};
    }
    return next;
}
inline bool same(const Snapshot& a,const Snapshot& b){
    if(a.living.size()!=b.living.size())return false;
    auto i=a.living.begin(),j=b.living.begin();
    for(;i!=a.living.end();++i,++j)
        if(i->first!=j->first||!same(i->second,j->second))return false;
    for(unsigned k=0;k<a.mandates.size();++k)
        if(!same(a.mandates[k],b.mandates[k]))return false;
    return true;
}
inline military_history::Cursor fingerprint(const Snapshot& snapshot){
    military_history::Cursor cursor{};
    for(const auto& item:snapshot.living){
        storage::Writer bytes;
        bytes.field(std::uint8_t(1));bytes.field(item.first);bytes.field(item.second.birth);
        wire::service(bytes,item.second.book);military_history::extend(cursor,bytes);
    }
    for(unsigned i=0;i<snapshot.mandates.size();++i){
        const auto& m=snapshot.mandates[i];
        if(!m.book.decided)continue;
        storage::Writer bytes;
        bytes.field(std::uint8_t(2));bytes.field(static_cast<std::uint64_t>(i+1));bytes.field(m.formed);
        wire::mandate(bytes,m.book);military_history::extend(cursor,bytes);
    }
    return cursor;
}
inline bool valid(const Service& row,std::uint64_t seed,std::uint64_t id,std::uint64_t tick) noexcept {
    const auto& b=row.book;
    return nonempty(b)&&svc::valid(b,id,row.birth,tick)&&svc::consent_replay(b,seed,id)&&
        svc::review_replay(b,seed,id)&&svc::exit_replay(b,seed,id);
}
// Lifetime counters and already recorded reviews cannot be rewritten by
// a later observation. One exclusive duty/training action per tick.
inline bool advances(const Service& before,const Service& after) noexcept {
    const auto& a=before.book;const auto& b=after.book;
    if(before.birth!=after.birth||b.terms<a.terms||b.terms-a.terms>1||
       b.training<a.training||b.training-a.training>1||b.duty<a.duty||b.duty-a.duty>1||
       b.training-a.training+b.duty-a.duty>1||
       unsigned(b.grade)<unsigned(a.grade)||unsigned(b.grade)-unsigned(a.grade)>1||
       b.offered<a.offered||b.review_tick<a.review_tick||b.exit_checked<a.exit_checked||
       b.last_action<a.last_action||b.last_promotion<a.last_promotion||
       b.last_training<a.last_training)return false;
    if(b.offered==a.offered&&(b.offer_organization!=a.offer_organization||
       b.offer_term!=a.offer_term||b.offer_faces!=a.offer_faces||b.offer_roll!=a.offer_roll))return false;
    if(b.review_tick==a.review_tick&&(b.review_term!=a.review_term||
       b.review_organization!=a.review_organization||b.review_grade!=a.review_grade||
       b.review_faces!=a.review_faces||b.review_roll!=a.review_roll))return false;
    if(b.exit_checked==a.exit_checked&&(b.exit_organization!=a.exit_organization||
       b.exit_enlisted!=a.exit_enlisted||b.exit_faces!=a.exit_faces||b.exit_roll!=a.exit_roll))return false;
    return !a.first_enlisted||a.first_enlisted==b.first_enlisted;
}
inline bool advances(const Mandate& before,const Mandate& after){
    const auto& a=before.book;const auto& b=after.book;
    if(!b.decided||after.formed<before.formed||b.serial<a.serial||b.decided<a.decided)return false;
    if(b.serial!=a.serial)return true;
    auto expected=before;expected.formed=after.formed;
    if(a.revoked&&b.revoked!=a.revoked)return false;
    expected.book.revoked=b.revoked;
    return same(expected,after);
}
}
