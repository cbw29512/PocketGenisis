#pragma once
#include "../core/world.hpp"
#include "lab_pixel_name_storage.hpp"
#include <map>
#include <set>
#include <string>
#include <vector>
#include <algorithm>
#include <stdexcept>

namespace genesis::lab::identity {
inline constexpr std::uint64_t mix(std::uint64_t x) noexcept {
    x=(x^(x>>30))*0xbf58476d1ce4e5b9ULL;
    x=(x^(x>>27))*0x94d049bb133111ebULL;
    return x^(x>>31);
}
class Registry {
    std::uint64_t seed_;
    std::map<std::uint64_t,Name> names_;
    std::set<std::uint64_t> honored_;
    std::unique_ptr<DiskNames> disk_;
    std::uint64_t count_{};
    mutable Name lookup_{};
    bool contains(std::uint64_t id) const noexcept{return id&&id<=count_;}
    NameRow row(std::uint64_t id) const {
        if(!contains(id))throw std::runtime_error("missing name identity");
        if(disk_)return disk_->read(id);
        return {names_.at(id),honored_.count(id)!=0};
    }
    void append(std::uint64_t id,const Name& name){
        if(disk_)disk_->put(id,{name,false});
        else names_.emplace(id,name);
        ++count_;
    }
    void honor(std::uint64_t id,NameRow parent){
        if(disk_){parent.honored=true;disk_->put(id,parent);}
        else honored_.insert(id);
    }
public:
    explicit Registry(std::uint64_t seed,const std::string& directory={}):seed_(seed){
        if(!directory.empty())disk_=std::make_unique<DiskNames>(directory);
    }
    void add(const Citizen& c){
        if(contains(c.id))return;
        if(!c.id||count_==UINT64_MAX||c.id!=count_+1)throw std::runtime_error("incomplete identity history");
        if(c.id<=2){
            append(c.id,Name{c.id==1?"Aven":"Mira",0});return;
        }
        if(!c.parent1||!c.parent2||!contains(c.parent1)||!contains(c.parent2))
            throw std::runtime_error("missing parental identity");
        const auto h=mix(seed_^mix(c.id)^0x4e414d455f563031ULL);
        // Rare namesake opportunity; actual parent names only, no duplicate
        // Junior per parent. Neither RNG streams nor traits are touched.
        if(h%16==0){
            const std::array<std::uint64_t,2> parents{{c.parent1,c.parent2}};
            for(unsigned i=0;i<2;++i){
                const auto parent=parents[(i+unsigned((h>>8)&1))%2];
                const auto p=row(parent);
                if(p.name.namesake||p.honored)continue;
                append(c.id,Name{p.name.given,parent});honor(parent,p);return;
            }
        }
        constexpr const char* starts[]={"Al","Bel","Cor","Da","El","Fen","Gal","Ira","Ka","Li","Mar","Nor","Or","Ra","Sel","Tor"};
        constexpr const char* ends[]={"an","ara","en","eth","ia","in","is","on","ora","ren","ris","un","ya","iel","as","el"};
        append(c.id,Name{std::string(starts[(h>>16)&15])+ends[(h>>24)&15],0});
    }
    bool covers(std::uint64_t seed,std::uint64_t next_id) const noexcept {
        return seed==seed_&&next_id>=3&&count_==next_id-1;
    }
    // Disk lookup result is valid until the next find on this registry.
    const Name* find(std::uint64_t id) const {
        if(!contains(id))return nullptr;
        if(!disk_)return &names_.at(id);
        lookup_=disk_->read(id).name;return &lookup_;
    }
    Name get(std::uint64_t id) const {return row(id).name;}
    std::string display(std::uint64_t id) const {
        const auto& n=get(id);
        return n.given+(n.namesake?" Jr.":"")+" #"+std::to_string(id);
    }
    // Reconstruct using complete birth-order genealogy, not current living
    // population order. A dead parent remains available to its descendants.
    void rebuild(const World& w){
        std::vector<const Citizen*> records;
        for(const auto& c:w.founders)records.push_back(&c);
        for(std::size_t i=0;i<w.descendant_count;++i)records.push_back(&w.descendants[i]);
        for(std::size_t i=0;i<w.archive_count;++i)records.push_back(&w.archive[i].citizen);
        std::sort(records.begin(),records.end(),[](auto a,auto b){return a->id<b->id;});
        for(const auto* c:records)add(*c);
        if(!covers(w.seed,w.next_citizen_id))throw std::runtime_error("identity history incomplete");
    }
};
}
