#pragma once
#include "lab_military_history.hpp"

namespace genesis::lab::military_history {
// Only a durable, verified prefix can be compacted. Never retire a
// successful receipt while its asset is still present, or split the
// newest attempt tick group (same-tick duplicate protection).
template<class S>
inline std::size_t compact_production(S& state,const Prefix& committed){
    using namespace military;
    if(!equal(write(nullptr,state),committed))
        throw std::runtime_error("production retirement lacks committed prefix");
    auto& stock=state.military_stock;
    auto next=stock.protective_archived;
    Cursor cursor{next.totals.trials.attempts,next.hash};
    const auto& rows=stock.protective_history;
    std::size_t count=0;
    while(count<rows.size()){
        const auto tick=rows[count].trial.tick;
        if(tick==rows.back().trial.tick)break;
        auto end=count;
        bool blocked=false;
        while(end<rows.size()&&rows[end].trial.tick==tick){
            if(rows[end].asset&&equipment::find(stock,rows[end].asset))blocked=true;
            ++end;
        }
        if(blocked)break;
        for(;count<end;++count){
            const auto& row=rows[count];
            storage::Writer bytes;storage::military_wire::production(bytes,row);
            if(!production::accumulate(next.totals,row))
                throw std::runtime_error("production retirement totals overflow");
            extend(cursor,bytes);next.hash=cursor.hash;next.last_tick=row.trial.tick;
            if(row.asset)next.last_asset=row.asset;
        }
    }
    if(!count)return 0;
    auto staged=stock;
    staged.protective_history.erase(staged.protective_history.begin(),
        staged.protective_history.begin()+static_cast<std::ptrdiff_t>(count));
    staged.protective_archived=next;
    if(!equipment::valid(staged,state.world.tick,state.world.next_citizen_id)||
       !equipment::reconciles_protective_subset(staged,state.wild.raw_hides))
        throw std::runtime_error("compacted production state invalid");
    stock=std::move(staged);
    if(!equal(write(nullptr,state),committed))
        throw std::runtime_error("production retirement changed history digest");
    return count;
}
// Retire complete strategic tick groups, not individual dependent rows.
// Incomplete deployments and unexpired agreements pin the prefix.
template<class S> inline std::size_t retireable_proposals(const S& state) noexcept {
    const auto& book=state.strategic_decisions;
    const auto& paid=state.deployments;
    const auto& effects=state.war_effects;
    std::uint64_t dependency=UINT64_MAX;
    if(effects.records.size()<paid.records.size())
        dependency=paid.records[effects.records.size()].decision;
    for(const auto& p:book.peace)
        if(p.until>state.world.tick)dependency=std::min(dependency,p.decision);
    std::size_t count=0;
    while(count<book.history.size()){
        const auto tick=book.history[count].decision.tick;
        if(tick>=state.world.tick)break;
        auto end=count;
        bool pinned=false;
        while(end<book.history.size()&&book.history[end].decision.tick==tick){
            if(book.history[end].decision.id>=dependency)pinned=true;
            ++end;
        }
        if(pinned)break;
        count=end;
    }
    return count;
}
template<class Rows,class Codec>
inline void retire_series(Rows& rows,std::size_t count,Cursor& cursor,Codec codec){
    if(count>rows.size()||count>UINT64_MAX-cursor.count)
        throw std::runtime_error("invalid military retirement range");
    for(std::size_t i=0;i<count;++i){
        storage::Writer bytes;codec(bytes,rows[i]);extend(cursor,bytes);
    }
    rows.erase(rows.begin(),rows.begin()+static_cast<std::ptrdiff_t>(count));
}
template<class S> inline std::size_t compact_proposals(S& state,const Prefix& committed){
    if(!equal(write(nullptr,state),committed))
        throw std::runtime_error("strategic retirement lacks committed prefix");
    const auto count=retireable_proposals(state);
    if(!count)return 0;
    auto book=state.strategic_decisions;
    auto paid=state.deployments;
    auto effects=state.war_effects;
    const auto cut=book.history[count-1].decision.id;
    book.retired_tick=book.history[count-1].decision.tick;
    std::size_t agreements=0,events=0,members=0;
    while(agreements<book.peace.size()&&book.peace[agreements].decision<=cut)++agreements;
    while(events<paid.records.size()&&paid.records[events].decision<=cut){
        const auto& event=paid.records[events++];
        members+=event.count;
        paid.retired_decision=event.decision;paid.retired_tick=event.tick;
    }
    if(events>effects.records.size()||members>effects.rows.size())
        throw std::runtime_error("strategic retirement includes unresolved deployment");
    for(std::size_t i=0;i<members;++i){
        const auto k=static_cast<unsigned>(effects.rows[i].effect);
        if(k>=effects.retired_outcomes.size()||effects.retired_outcomes[k]==UINT64_MAX)
            throw std::runtime_error("retired outcome totals overflow");
        ++effects.retired_outcomes[k];
    }
    // Absolute offsets in the retained deployment records never change.
    // Consequently every previously published record digest remains stable.
    using namespace storage::military_wire;
    Cursor proposals{book.retired,book.retired_hash};
    retire_series(book.history,count,proposals,[](auto& io,auto& v){proposal(io,v);});
    book.retired=proposals.count;book.retired_hash=proposals.hash;
    retire_series(book.peace,agreements,book.retired_peace,[](auto& io,auto& v){peace(io,v);});
    retire_series(paid.records,events,paid.retired_records,[](auto& io,auto& v){deployment(io,v);});
    retire_series(paid.members,members,paid.retired_members,[](auto& io,auto& v){member(io,v);});
    retire_series(effects.records,events,effects.retired_records,[](auto& io,auto& v){effect(io,v);});
    retire_series(effects.rows,members,effects.retired_rows,[](auto& io,auto& v){row(io,v);});
    const auto& w=state.world;
    if(!military::strategic::valid(book,w.seed,w.tick,w.next_citizen_id)||
       !military::deployment::valid(paid,book,w.seed,w.tick,w.next_citizen_id)||
       !military::consequences::valid(effects,paid,w.seed)||
       !military::political::valid(book,paid,effects))
        throw std::runtime_error("compacted strategic transaction invalid");
    state.strategic_decisions=std::move(book);
    state.deployments=std::move(paid);state.war_effects=std::move(effects);
    if(!equal(write(nullptr,state),committed))
        throw std::runtime_error("strategic retirement changed history digest");
    return count;
}
}
