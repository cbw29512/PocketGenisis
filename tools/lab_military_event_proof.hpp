#pragma once
#include "../core/military_political.hpp"
#include "../storage/military_record_fields.hpp"
#include <array>
#include <stdexcept>

namespace genesis::lab::military_history {
// Rebuild retired transactions from a single committed segment at a time.
// Original absolute offsets and all existing deterministic validators are
// reused. Only prefix cursors, last IDs and outcome totals survive between
// segments; a resume does not allocate the entire lifetime military history.
struct EventProof {
    using Cursor=military::history_cursor::Cursor;
    std::array<Cursor,7> target{},seen{};
    std::uint64_t seed{},next_id{},checkpoint_tick{};
    military::strategic::Book proposals{};
    military::deployment::Book paid{};
    military::consequences::Book effects{};
    template<class T,class Codec>
    static void append(std::vector<T>& rows,const storage::Writer& bytes,Codec codec){
        if(rows.size()>=military::deployment::limit)
            throw std::runtime_error("retired military segment exceeds resident limit");
        T row{};
        storage::Reader io{bytes.bytes,0,bytes.bytes.size()};
        codec(io,row);
        if(io.pos!=bytes.bytes.size())throw std::runtime_error("invalid retired military receipt size");
        rows.push_back(row);
    }
    void accept(unsigned k,const storage::Writer& bytes,const Cursor& cursor){
        if(!k||cursor.count>target[k].count)return;
        using namespace storage::military_wire;
        switch(k){
        case 1:append(proposals.history,bytes,[](auto& io,auto& v){proposal(io,v);});break;
        case 2:append(proposals.peace,bytes,[](auto& io,auto& v){peace(io,v);});break;
        case 3:append(paid.records,bytes,[](auto& io,auto& v){deployment(io,v);});break;
        case 4:append(paid.members,bytes,[](auto& io,auto& v){member(io,v);});break;
        case 5:append(effects.records,bytes,[](auto& io,auto& v){effect(io,v);});break;
        case 6:append(effects.rows,bytes,[](auto& io,auto& v){row(io,v);});break;
        default:throw std::runtime_error("unknown retired military series");
        }
        seen[k]=cursor;
    }
    void finish(std::uint64_t end){
        namespace st=military::strategic;
        namespace dep=military::deployment;
        namespace con=military::consequences;
        // ProposalProof independently validates every proposal's dice and
        // latest cache. Here only retired proposal payloads are retained
        // temporarily for the paid events that reference their absolute IDs.
        if(!dep::valid(paid,proposals,seed,end,next_id)||
           !con::valid(effects,paid,seed)||
           !military::political::valid(proposals,paid,effects)||
           paid.records.size()!=effects.records.size()||paid.members.size()!=effects.rows.size())
            throw std::runtime_error("retired military transaction failed replay");
        std::uint64_t previous=proposals.retired;
        for(const auto& p:proposals.peace){
            const auto* e=st::entry(proposals,p.decision);
            if(!e||p.decision<=previous||!st::valid_peace(p,e->decision,seed,end,next_id)||
               p.tick>=checkpoint_tick||p.until>checkpoint_tick)
                throw std::runtime_error("retired diplomatic agreement is invalid or active");
            previous=p.decision;
        }
        if(!proposals.history.empty()){
            proposals.retired_tick=proposals.history.back().decision.tick;
            if(proposals.retired_tick>=checkpoint_tick)
                throw std::runtime_error("current strategic tick group retired");
        }
        if(!paid.records.empty()){
            paid.retired_decision=paid.records.back().decision;
            paid.retired_tick=paid.records.back().tick;
        }
        for(const auto& row:effects.rows){
            const auto k=static_cast<unsigned>(row.effect);
            if(k>=effects.retired_outcomes.size()||effects.retired_outcomes[k]==UINT64_MAX)
                throw std::runtime_error("invalid archived outcome totals");
            ++effects.retired_outcomes[k];
        }
        proposals.retired=seen[1].count;proposals.retired_peace=seen[2];
        paid.retired_records=seen[3];paid.retired_members=seen[4];
        effects.retired_records=seen[5];effects.retired_rows=seen[6];
        proposals.history.clear();proposals.peace.clear();
        paid.records.clear();paid.members.clear();effects.records.clear();effects.rows.clear();
    }
    template<class S> bool matches(const S& state) const noexcept {
        for(unsigned k=1;k<seen.size();++k)
            if(!military::history_cursor::same(seen[k],target[k]))return false;
        return proposals.retired_tick==state.strategic_decisions.retired_tick&&
            paid.retired_decision==state.deployments.retired_decision&&
            paid.retired_tick==state.deployments.retired_tick&&
            effects.retired_outcomes==state.war_effects.retired_outcomes;
    }
};
}
