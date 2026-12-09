#pragma once
#include "../storage/military_record_fields.hpp"
#include "../core/military_political.hpp"
#include <ostream>
#include <fstream>
#include <stdexcept>
#include <string>
#include <charconv>
#include <string_view>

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
inline bool equal(const Prefix& a,const Prefix& b) noexcept {
    for(unsigned i=0;i<kinds;++i)
        if(a[i].count!=b[i].count||a[i].hash!=b[i].hash)return false;
    return true;
}
// A bounded parser for our own six-field format. No floating point,
// locale-dependent conversions, or acceptance of partial integers.
inline std::uint64_t number(std::string_view value){
    std::uint64_t n{};
    const auto result=std::from_chars(value.data(),value.data()+value.size(),n);
    if(value.empty()||result.ec!=std::errc{}||result.ptr!=value.data()+value.size())
        throw std::runtime_error("invalid military history integer");
    return n;
}
inline unsigned nibble(char c){
    if(c>='0'&&c<='9')return unsigned(c-'0');
    if(c>='a'&&c<='f')return unsigned(c-'a'+10);
    throw std::runtime_error("invalid military history hex");
}
inline Prefix read_segment(std::istream& in,std::uint64_t start,std::uint64_t end,
        const Prefix& before){
    if(start>=end)throw std::runtime_error("invalid military history range");
    std::string line;
    if(!std::getline(in,line)||line!="tick,kind,event,index,hash,payload")
        throw std::runtime_error("missing military history header");
    Prefix next=before;
    std::array<bool,kinds> started{},closed{};
    std::uint64_t prior_tick=start;
    while(std::getline(in,line)){
        if(line.size()>1200)throw std::runtime_error("oversized military history row");
        std::array<std::string_view,6> fields{};
        std::string_view tail=line;
        for(unsigned i=0;i<5;++i){
            const auto comma=tail.find(',');
            if(comma==std::string_view::npos)throw std::runtime_error("short military history row");
            fields[i]=tail.substr(0,comma);tail.remove_prefix(comma+1);
        }
        fields[5]=tail;
        if(tail.find(',')!=std::string_view::npos)throw std::runtime_error("extra military history field");
        const auto tick=number(fields[0]),index=number(fields[3]),digest=number(fields[4]);
        if(tick<prior_tick||tick>end)throw std::runtime_error("invalid military history chronology");
        prior_tick=tick;
        unsigned k=0;while(k<kinds&&fields[1]!=names[k])++k;
        if(k==kinds||closed[k])throw std::runtime_error("invalid military history series");
        auto& cursor=next[k];
        if(!started[k]){
            if(fields[2]!="boundary"||tick!=start||!tail.empty()||
               index!=cursor.count||digest!=cursor.hash)
                throw std::runtime_error("military history start prefix mismatch");
            started[k]=true;continue;
        }
        if(fields[2]=="record"){
            if(tick!=end||cursor.count==UINT64_MAX||index!=cursor.count+1||
               tail.empty()||tail.size()>1024||tail.size()%2)
                throw std::runtime_error("invalid military record framing");
            storage::Writer data;
            data.bytes.reserve(tail.size()/2);
            for(std::size_t i=0;i<tail.size();i+=2)
                data.bytes.push_back(static_cast<std::uint8_t>((nibble(tail[i])<<4)|nibble(tail[i+1])));
            extend(cursor,data);
            if(cursor.hash!=digest)throw std::runtime_error("military receipt hash mismatch");
        }else if(fields[2]=="boundary"&&tick==end&&tail.empty()&&
                 index==cursor.count&&digest==cursor.hash)closed[k]=true;
        else throw std::runtime_error("invalid military history end prefix");
    }
    if(in.bad()||!in.eof())throw std::runtime_error("military history read failure");
    for(unsigned k=0;k<kinds;++k)
        if(!started[k]||!closed[k])throw std::runtime_error("missing military history boundary");
    if(next[3].count!=next[5].count||next[4].count!=next[6].count)
        throw std::runtime_error("unresolved military history transaction");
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
