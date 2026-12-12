#pragma once
#include "lab_full_archive_checkpoint.hpp"
#include "identity_manifest.hpp"
#include "fat_file_io.hpp"
#include <limits>
#include <optional>

namespace genesis::storage::lab_full_device {
// A distinct identified full-profile format. It cannot be mistaken for the
// old PGID trial, and the existing official-world admission remains closed.
namespace archive=lab_full_archive_checkpoint;
inline constexpr std::uint32_t magic=0x44464750; // PGFD
inline constexpr std::uint16_t version=1;
inline constexpr std::size_t footer=4+2+8+identity_manifest::size+4;
inline constexpr std::uint16_t journal_version=2;
inline constexpr std::size_t journal_footer=footer+16;
inline constexpr std::size_t limit=lab_full_checkpoint::limit+journal_footer;
// Integrity fingerprint, not a cryptographic signature. Runtime slots
// commit the ordered actual receipt bytes rather than just their end tick.
inline constexpr std::uint64_t journal_origin=14695981039346656037ULL;
struct JournalPrefix {
    std::uint64_t count{},fingerprint{journal_origin};
    bool operator==(const JournalPrefix& other) const noexcept{
        return count==other.count&&fingerprint==other.fingerprint;
    }
    bool operator!=(const JournalPrefix& other) const noexcept{return !(*this==other);}
};
inline bool valid_journal(const JournalPrefix& prefix,std::uint64_t tick) noexcept{
    return tick?prefix.count>0&&prefix.count<=tick:prefix==JournalPrefix{};
}
struct Candidate {
    archive::Header header{};
    std::uint64_t generation{};
    std::uint32_t wire_crc{};
    std::optional<JournalPrefix> journal;
    int slot{-1};
    bool missing{},valid{};
};
inline void require_disposable(const world_identity::Identity& id) {
    if(!world_identity::valid(id)||id.official)
        throw std::runtime_error("full-profile device qualification requires disposable identity");
}
inline void wrap(Bytes& payload,const world_identity::Identity& id,std::uint64_t generation,
                 const std::optional<JournalPrefix>& journal={}){
    require_disposable(id);
    if(!generation)throw std::runtime_error("invalid full device generation");
    const auto header=archive::inspect(payload);
    Writer tail;
    if(journal){
        if(!valid_journal(*journal,header.context.tick))throw std::runtime_error("invalid journal prefix");
        tail.field(journal->count);tail.field(journal->fingerprint);
    }
    tail.field(magic);tail.field(journal?journal_version:version);tail.field(generation);
    const auto manifest=identity_manifest::encode(id);
    tail.bytes.insert(tail.bytes.end(),manifest.begin(),manifest.end());
    payload.insert(payload.end(),tail.bytes.begin(),tail.bytes.end());
    Writer crc;crc.field(crc32(payload,payload.size()));
    payload.insert(payload.end(),crc.bytes.begin(),crc.bytes.end());
}
// A torn or truncated slot can be degraded to the other slot. A structurally
// intact foreign identity, format or profile cannot be silently ignored.
inline Candidate unwrap(FatFileRead& stored,const world_identity::Identity& expected,int slot,bool require_journal=false) {
    Candidate out{};out.slot=slot;out.missing=stored.missing;
    auto& bytes=stored.bytes;
    if(stored.missing||bytes.size()<footer||bytes.size()>limit)return out;
    const auto end=bytes.size()-4;Reader crc{bytes,end,bytes.size()};std::uint32_t sum{};crc.field(sum);
    if(sum!=crc32(bytes,end))return out;
    out.wire_crc=sum;
    const auto start=bytes.size()-footer;Reader in{bytes,start,end};
    std::uint32_t m{};std::uint16_t v{};
    in.field(m);in.field(v);in.field(out.generation);
    if(m!=magic||v!=(require_journal?journal_version:version)||!out.generation)
        throw std::runtime_error("full device slot format requires explicit migration");
    Bytes manifest(bytes.begin()+in.pos,bytes.begin()+end);
    const auto identity=identity_manifest::decode(manifest);
    if(!identity.valid||!world_identity::equal(expected,identity.identity))
        throw std::runtime_error("full device slot identity conflict");
    auto payload_end=start;
    if(require_journal){
        if(start<16)throw std::runtime_error("truncated journal commitment");
        payload_end-=16;Reader prefix{bytes,payload_end,start};
        JournalPrefix committed;prefix.field(committed.count);prefix.field(committed.fingerprint);
        out.journal=committed;
    }
    bytes.resize(payload_end);
    out.header=archive::inspect(bytes);
    if(out.journal&&!valid_journal(*out.journal,out.header.context.tick))
        throw std::runtime_error("invalid slot journal commitment");
    out.valid=true;return out;
}
class FatSlots {
    std::string directory_;
    FatFiles files_;
    std::string slot_path(int slot) const {
        if(slot!=0&&slot!=1)throw std::runtime_error("invalid full device slot");
        return directory_+(slot==0?"/full-world-a.pgfd":"/full-world-b.pgfd");
    }
    std::string manifest_path() const{return directory_+"/full-identity.pgim";}
public:
    explicit FatSlots(std::string directory):directory_(std::move(directory)),files_(directory_){}
    FatFileRead read(int slot) const{return files_.read_path(slot_path(slot),limit);}
    void require_identity(const world_identity::Identity& id) const {
        require_disposable(id);
        const auto stored=files_.read_path(manifest_path(),identity_manifest::size);
        const auto actual=identity_manifest::decode(stored.bytes);
        if(stored.missing||!actual.valid||!world_identity::equal(actual.identity,id))
            throw std::runtime_error("full device manifest identity changed or unavailable");
    }
    void create_manifest(const world_identity::Identity& id){
        require_disposable(id);
        if(!files_.empty_directory())
            throw std::runtime_error("nonempty directory refuses full device creation");
        const auto bytes=identity_manifest::encode(id);
        files_.write_path(manifest_path(),bytes,O_EXCL);
        require_identity(id);
    }
    void publish(int slot,const Bytes& bytes){
        if(bytes.empty()||bytes.size()>limit)throw std::runtime_error("invalid full device slot size");
        files_.write_path(slot_path(slot),bytes,O_TRUNC);
        // Compare the persisted bytes in bounded chunks, no second full buffer.
        if(!files_.verify_path(slot_path(slot),bytes))throw std::runtime_error("full device readback mismatch");
    }
};
inline bool same_world(const archive::Header& a,const archive::Header& b) noexcept {
    return a.context.seed==b.context.seed&&a.context.cadence==b.context.cadence&&
           a.history.requested_seed==b.history.requested_seed;
}
inline bool retirement(const archive::Header& a,const archive::Header& b) noexcept {
    if(!same_world(a,b)||a.context.tick!=b.context.tick||
       a.history.next_id!=b.history.next_id||a.history.descendants!=b.history.descendants||
       a.history.archive<=b.history.archive||a.history.count>=b.history.count||
       b.history.count-a.history.count!=a.history.archive-b.history.archive)return false;
    std::uint64_t delta=0;
    for(std::size_t i=0;i<a.history.causes.size();++i){
        if(b.history.causes[i]<a.history.causes[i])return false;
        const auto extra=b.history.causes[i]-a.history.causes[i];
        if(extra>UINT64_MAX-delta)return false;
        delta+=extra;
    }
    return delta==b.history.count-a.history.count;
}
struct Selection {Candidate newest{},older{};bool both_absent{},degraded{};};
template<class IO> Selection scan(IO& io,const world_identity::Identity& expected,bool require_journal=false) {
    io.require_identity(expected);
    Candidate slots[2];
    for(int i=0;i<2;++i){auto raw=io.read(i);slots[i]=unwrap(raw,expected,i,require_journal);}
    Selection out{};
    out.both_absent=slots[0].missing&&slots[1].missing;
    if(slots[0].valid&&slots[1].valid){
        const auto low=slots[0].generation<slots[1].generation?0:1;
        out.older=slots[low];out.newest=slots[1-low];
        const auto& a=out.older.header;const auto& b=out.newest.header;
        if(out.newest.generation-out.older.generation!=1||!same_world(a,b)||
           a.context.tick>b.context.tick||a.history.count>b.history.count||
           a.history.next_id>b.history.next_id||
           (a.context.tick==b.context.tick&&!retirement(a,b)))
            throw std::runtime_error("conflicting full device slot generations");
        if(require_journal){
            const auto& p=*out.older.journal;const auto& q=*out.newest.journal;
            if(a.context.tick==b.context.tick?p!=q:
                p.count==UINT64_MAX||q.count!=p.count+1)
                throw std::runtime_error("conflicting journal generations");
        }
    }else if(slots[0].valid||slots[1].valid){
        out.newest=slots[slots[0].valid?0:1];out.degraded=true;
    }
    return out;
}
template<class Index> void require_prefix(const archive::Header& h,const Index& index){
    if(index.seed()!=h.context.seed||index.profile_identity()!=archive::profile_identity()||
       index.next_id()<h.history.next_id||
       !index.matches_prefix(h.history.count,h.history.fingerprint,h.history.causes))
        throw std::runtime_error("full device committed history prefix mismatch");
}
template<class Index> struct Loaded {
    std::unique_ptr<archive::Snapshot> snapshot;
    Index history;
    std::uint64_t generation{};
    int slot{-1};
    bool degraded{};
    std::optional<JournalPrefix> journal;
};
// Factory opens/rebuilds the actual immutable archive prefix for the chosen
// header (not a directory listing or fabricated empty index).
template<class IO,class Factory> auto load(IO& io,const world_identity::Identity& id,
                  std::uint64_t requested_seed,std::uint64_t cadence,const Factory& history_factory,bool require_journal=false){
    const auto selection=scan(io,id,require_journal);const auto& newest=selection.newest;
    if(!newest.valid)throw std::runtime_error("no valid full device checkpoint; explicit recovery required");
    if(newest.header.history.requested_seed!=requested_seed||newest.header.context.cadence!=cadence)
        throw std::runtime_error("full device requested seed or cadence mismatch");
    auto raw=io.read(newest.slot);
    const auto checked=unwrap(raw,id,newest.slot,require_journal);
    if(!checked.valid||checked.generation!=newest.generation||
       checked.wire_crc!=newest.wire_crc||checked.journal!=newest.journal||checked.header.context.tick!=newest.header.context.tick||
       checked.header.history.fingerprint!=newest.header.history.fingerprint)
        throw std::runtime_error("full device selected slot changed");
    auto index=history_factory(checked.header);
    require_prefix(checked.header,index);
    if(selection.older.valid)require_prefix(selection.older.header,index);
    auto snapshot=archive::decode(raw.bytes,index);
    io.require_identity(id);
    return Loaded<decltype(index)>{std::move(snapshot),std::move(index),newest.generation,
                                  newest.slot,selection.degraded,newest.journal};
}
struct Saved {std::uint64_t generation{};int slot{-1};};
template<class IO,class Index> Saved save(IO& io,const world_identity::Identity& id,
        const integrated::State& state,Index& index,bool explicit_create=false,
        const std::optional<JournalPrefix>& journal={}){
    const auto selection=scan(io,id,journal.has_value());const auto& prior=selection.newest;
    if(!prior.valid&&(!explicit_create||!selection.both_absent||state.world.tick||index.count()))
        throw std::runtime_error("refusing implicit full device creation or overwrite");
    if(prior.valid&&explicit_create)throw std::runtime_error("full device world already exists");
    auto bytes=archive::encode(state,index,journal?journal_footer:footer);const auto current=archive::inspect(bytes);
    if(journal&&!valid_journal(*journal,current.context.tick))
        throw std::runtime_error("invalid save journal prefix");
    if(prior.valid){
        const auto& older=prior.header;
        if(!same_world(older,current)||older.context.tick>current.context.tick||
           older.history.count>current.history.count||older.history.next_id>current.history.next_id)
            throw std::runtime_error("full device save conflicts with existing world");
        if(journal){
            const auto& p=*prior.journal;
            if(older.context.tick==current.context.tick?p!=*journal:
               p.count==UINT64_MAX||journal->count!=p.count+1)
                throw std::runtime_error("refusing inconsistent journal advancement");
        }
        require_prefix(older,index);
        if(selection.older.valid)require_prefix(selection.older.header,index);
        if(older.context.tick==current.context.tick&&!retirement(older,current)){
            auto stored=io.read(prior.slot);
            const auto checked=unwrap(stored,id,prior.slot,journal.has_value());
            if(checked.valid&&checked.generation==prior.generation&&checked.wire_crc==prior.wire_crc&&checked.journal==journal&&stored.bytes==bytes)
                return {prior.generation,prior.slot}; // exact repeat; no wear or generation increment
            throw std::runtime_error("different full device state at same tick");
        }
        if(prior.generation==UINT64_MAX)throw std::runtime_error("full device generation exhausted");
    }
    const auto generation=prior.valid?prior.generation+1:1;
    const int slot=prior.valid?1-prior.slot:0;
    wrap(bytes,id,generation,journal);io.require_identity(id);
    io.publish(slot,bytes);io.require_identity(id);
    return {generation,slot};
}
}
