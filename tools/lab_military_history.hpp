#pragma once
#include "../storage/military_record_fields.hpp"
#include "../core/military_political.hpp"
#include <ostream>
#include <fstream>
#include <stdexcept>
#include <string>

namespace genesis::lab::military_history {
// Exact append-only receipts, framed by each existing committed segment.
// This is an export, not permission to discard resident ledger entries.
inline constexpr unsigned version=1,kinds=7;
inline constexpr std::uint64_t initial=UINT64_C(14695981039346656037);
struct Cursor {std::uint64_t count{},hash{initial};};
using Prefix=std::array<Cursor,kinds>;
inline constexpr std::array<const char*,kinds> names{
    "production","proposal","peace","deployment","member","effect","row"};
inline void extend(Cursor& p,const storage::Writer& data) noexcept {
    // Length and bytes both participate; preserve record boundaries.
    const auto mix=[&](unsigned char v){p.hash=(p.hash^v)*UINT64_C(1099511628211);};
    const auto length=std::uint64_t(data.bytes.size());
    for(unsigned i=0;i<8;++i)mix(static_cast<unsigned char>(length>>(8*i)));
    for(const auto v:data.bytes)mix(v);
    ++p.count;
}
inline void hex(std::ostream& out,const storage::Writer& data){
    constexpr char digits[]="0123456789abcdef";
    for(const auto n:data.bytes)out<<digits[n>>4]<<digits[n&15];
}
template<class Rows,class Codec>
inline Cursor write_series(std::ostream* out,std::uint64_t tick,unsigned kind,
        const Rows& rows,Codec codec,Cursor before){
    if(before.count>rows.size())throw std::runtime_error("military history prefix truncated");
    Cursor next{};
    for(std::size_t i=0;i<rows.size();++i){
        if(i==before.count&&next.hash!=before.hash)
            throw std::runtime_error("military history prefix changed");
        storage::Writer data;codec(data,rows[i]);
        extend(next,data);
        if(out&&i>=before.count){
            *out<<tick<<','<<names[kind]<<",record,"<<next.count<<','<<next.hash<<',';
            hex(*out,data);*out<<'\n';
        }
    }
    if(rows.size()==before.count&&next.hash!=before.hash)
        throw std::runtime_error("military history prefix changed");
    if(out)*out<<tick<<','<<names[kind]<<",boundary,"<<next.count<<','<<next.hash<<",\n";
    return next;
}
template<class S>
inline Prefix write(std::ostream* out,const S& s,const Prefix& before={}){
    const auto& w=s.world;
    if(!military::strategic::valid(s.strategic_decisions,w.seed,w.tick,w.next_citizen_id)||
       !military::deployment::valid(s.deployments,s.strategic_decisions,w.seed,w.tick,w.next_citizen_id)||
       !military::consequences::valid(s.war_effects,s.deployments,w.seed)||
       !military::political::valid(s.strategic_decisions,s.deployments,s.war_effects)||
       s.deployments.records.size()!=s.war_effects.records.size()||
       !military::equipment::replay_production(s.military_stock,w.seed)||
       !military::equipment::reconciles_protective_subset(s.military_stock,s.wild.raw_hides))
        throw std::runtime_error("invalid military history at archive boundary");
    Prefix next{};
    using namespace storage::military_wire;
    next[0]=write_series(out,w.tick,0,s.military_stock.protective_history,
        [](auto& io,const auto& v){production(io,v);},before[0]);
    next[1]=write_series(out,w.tick,1,s.strategic_decisions.history,
        [](auto& io,const auto& v){proposal(io,v);},before[1]);
    next[2]=write_series(out,w.tick,2,s.strategic_decisions.peace,
        [](auto& io,const auto& v){peace(io,v);},before[2]);
    next[3]=write_series(out,w.tick,3,s.deployments.records,
        [](auto& io,const auto& v){deployment(io,v);},before[3]);
    next[4]=write_series(out,w.tick,4,s.deployments.members,
        [](auto& io,const auto& v){member(io,v);},before[4]);
    next[5]=write_series(out,w.tick,5,s.war_effects.records,
        [](auto& io,const auto& v){effect(io,v);},before[5]);
    next[6]=write_series(out,w.tick,6,s.war_effects.rows,
        [](auto& io,const auto& v){row(io,v);},before[6]);
    return next;
}
class Evidence {
    std::ofstream out_;
    Prefix start_;
public:
    template<class S> Evidence(const std::string& prefix,const S& state):
        out_(prefix+".military-history.csv"),start_(write(nullptr,state)){
        out_.exceptions(std::ios::badbit|std::ios::failbit);
        out_<<"tick,kind,event,index,hash,payload\n";
        for(unsigned i=0;i<kinds;++i)
            out_<<state.world.tick<<','<<names[i]<<",boundary,"<<start_[i].count<<','<<start_[i].hash<<",\n";
    }
    template<class S> void finish(const S& state){
        (void)write(&out_,state,start_);out_.flush();
    }
};
}
