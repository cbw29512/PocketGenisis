#pragma once
#include "lab_military_individual_state.hpp"
#include <fstream>
#include <tuple>

namespace genesis::lab::military_individual {
inline constexpr const char* header="tick,kind,id,context,payload";
inline void boundary(std::ostream& out,std::uint64_t tick,const Snapshot& snapshot){
    const auto cursor=fingerprint(snapshot);
    out<<tick<<",boundary,"<<cursor.count<<','<<cursor.hash<<",\n";
}
template<class Row> inline void emit(std::ostream& out,std::uint64_t tick,const char* kind,
        std::uint64_t id,std::uint64_t context,const Row& row){
    out<<tick<<','<<kind<<','<<id<<','<<context<<',';
    military_history::hex(out,encode(row));out<<'\n';
}
// A bounded process-local cache of current books. Completed actor records
// are streamed to the same durable yearly segments as other evidence.
class Recorder {
    std::ostream& out_;
    Snapshot previous_;
    std::size_t deaths_{};
    std::uint64_t tick_{};
public:
    template<class S> Recorder(std::ostream& out,const S& state):
        out_(out),previous_(capture(state)),deaths_(state.world.archive_count),tick_(state.world.tick){
        out_<<header<<'\n';boundary(out_,tick_,previous_);
    }
    template<class S> void step(const S& state){
        const auto& w=state.world;
        if(w.tick<=tick_||w.archive_count<deaths_)
            throw std::runtime_error("individual military evidence chronology changed");
        // No living service can be admitted without lifetime equipment
        // production. Avoid an extra full-population scan on empty worlds.
        auto next=(!state.military_stock.produced&&previous_.living.empty())?
            Snapshot{}:capture(state);
        if(!state.military_stock.produced&&previous_.living.empty()){
            for(unsigned i=0;i<next.mandates.size();++i){
                const auto& c=food_council::at(state.farms,i);
                if(c.military.decided)next.mandates[i]={c.formed,c.military};
            }
        }
        for(const auto& item:next.living){
            const auto old=previous_.living.find(item.first);
            if(old==previous_.living.end()||!same(old->second,item.second))
                emit(out_,w.tick,"service",item.first,item.second.birth,item.second);
        }
        for(std::size_t i=deaths_;i<w.archive_count;++i){
            const auto& death=w.archive[i];const auto& p=death.citizen;
            if(nonempty(p.military_service)){
                const Service row{p.birth_tick,p.military_service};
                if(death.death_tick!=w.tick)throw std::runtime_error("late service death evidence");
                emit(out_,w.tick,"death",p.id,row.birth,row);
                previous_.living.erase(p.id);
            }
        }
        for(const auto& item:previous_.living)
            if(!next.living.count(item.first))
                throw std::runtime_error("military service disappeared without death evidence");
        for(unsigned i=0;i<next.mandates.size();++i)
            if(!same(next.mandates[i],previous_.mandates[i]))
                emit(out_,w.tick,"mandate",i+1,next.mandates[i].formed,next.mandates[i]);
        previous_=std::move(next);deaths_=w.archive_count;tick_=w.tick;
    }
    template<class S> void finish(const S& state){
        if(tick_!=state.world.tick||!same(previous_,capture(state)))
            throw std::runtime_error("individual military evidence differs from segment state");
        boundary(out_,tick_,previous_);out_.flush();
        if(!out_)throw std::runtime_error("individual military evidence write failed");
    }
};
struct Proof {
    Snapshot current{};
    std::uint64_t deaths{};
    template<class S> bool matches(const S& state) const {return same(current,capture(state));}
};
inline storage::Writer decode_hex(std::string_view value){
    if(value.empty()||value.size()>1024||value.size()%2)
        throw std::runtime_error("invalid individual military payload framing");
    storage::Writer bytes;
    for(std::size_t i=0;i<value.size();i+=2)
        bytes.bytes.push_back(static_cast<std::uint8_t>(
            military_history::nibble(value[i])*16+military_history::nibble(value[i+1])));
    return bytes;
}
template<class Lookup> inline void read_segment(std::istream& in,std::uint64_t start,std::uint64_t end,
        std::uint64_t seed,std::uint64_t next_id,Proof& proof,const Lookup& death_lookup){
    std::string line;
    if(start>=end||!std::getline(in,line)||line!=header)
        throw std::runtime_error("missing individual military evidence header");
    bool opened=false,closed=false;
    std::tuple<std::uint64_t,unsigned,std::uint64_t> prior{start,0,0};
    while(std::getline(in,line)){
        if(closed||line.size()>1200)throw std::runtime_error("invalid individual military evidence boundary");
        std::array<std::string_view,5> fields{};
        std::string_view tail=line;
        for(unsigned i=0;i<4;++i){
            const auto comma=tail.find(',');
            if(comma==std::string_view::npos)throw std::runtime_error("short individual military row");
            fields[i]=tail.substr(0,comma);tail.remove_prefix(comma+1);
        }
        fields[4]=tail;
        const auto tick=military_history::number(fields[0]);
        const auto id=military_history::number(fields[2]),context=military_history::number(fields[3]);
        if(fields[1]=="boundary"){
            const auto cursor=fingerprint(proof.current);
            if(!tail.empty()||id!=cursor.count||context!=cursor.hash||
               tick!=(opened?end:start))throw std::runtime_error("individual military prefix mismatch");
            if(opened)closed=true;else opened=true;
            continue;
        }
        const unsigned kind=fields[1]=="service"?0:fields[1]=="death"?1:fields[1]=="mandate"?2:3;
        const auto key=std::make_tuple(tick,kind,id);
        if(!opened||kind==3||tick<=start||tick>end||key<=prior)
            throw std::runtime_error("individual military evidence out of order");
        prior=key;
        const auto bytes=decode_hex(tail);
        storage::Reader io{bytes.bytes,0,bytes.bytes.size()};
        if(kind==2){
            if(!id||id>construction::store_count)throw std::runtime_error("invalid military office ID");
            Mandate row{context,{}};wire::mandate(io,row.book);
            auto& previous=proof.current.mandates[id-1];
            if(!auth::valid(row.book,tick,context,food_council::field_mask)||
               !auth::replay(row.book,seed)||!advances(previous,row)||same(previous,row))
                throw std::runtime_error("invalid military mandate history");
            previous=row;
        }else{
            Service row{context,{}};wire::service(io,row.book);
            const auto old=proof.current.living.find(id);
            const Service empty{context,{}};
            if(id<3||id>=next_id||!valid(row,seed,id,tick)||
               !advances(old==proof.current.living.end()?empty:old->second,row))
                throw std::runtime_error("invalid individual service history");
            if(kind==1){
                const auto* death=death_lookup(id);
                if(!death||death->death_tick!=tick||
                   !same(row,Service{death->citizen.birth_tick,death->citizen.military_service}))
                    throw std::runtime_error("individual service death differs from canonical record");
                proof.current.living.erase(id);++proof.deaths;
            }else{
                if(old!=proof.current.living.end()&&same(old->second,row))
                    throw std::runtime_error("duplicate individual service observation");
                proof.current.living[id]=row;
            }
        }
        if(io.pos!=bytes.bytes.size())throw std::runtime_error("extra individual military payload");
    }
    if(in.bad()||!in.eof()||!opened||!closed)
        throw std::runtime_error("incomplete individual military segment");
}
template<class S,class Index> inline const DeathRecord* find_death(const S& state,const Index& index,std::uint64_t id){
    for(std::size_t i=0;i<state.world.archive_count;++i)
        if(state.world.archive[i].citizen.id==id)return &state.world.archive[i];
    return index.find(id);
}
template<class S> inline std::uint64_t resident_deaths(const S& state,std::uint64_t after){
    std::uint64_t count=0;
    for(std::size_t i=0;i<state.world.archive_count;++i){
        const auto& d=state.world.archive[i];
        if(d.death_tick>after&&nonempty(d.citizen.military_service))++count;
    }
    return count;
}
template<class S,class Index> inline std::uint64_t lifetime_deaths(const S& state,const Index& index){
    auto count=resident_deaths(state,0);
    if(!index.visit([&](const DeathRecord& d){
        if(nonempty(d.citizen.military_service))++count;
        return true;
    }))throw std::runtime_error("individual military death audit failed");
    return count;
}
}
