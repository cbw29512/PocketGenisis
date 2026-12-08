#pragma once
#include "../core/clothing_runtime.hpp"
#include <fstream>
#include <stdexcept>
#include <string>
namespace genesis::lab {
class ClothingEvidence {
    std::array<clothing::runtime::Receipt,hides::slots> pending_{};
    unsigned count_{};
    bool fault_{};
    std::uint64_t made_{};
    std::ofstream out_;
    static void collect(void* context,const clothing::runtime::Receipt& r) noexcept {
        auto& self=*static_cast<ClothingEvidence*>(context);
        if(self.count_>=self.pending_.size()){self.fault_=true;return;}
        self.pending_[self.count_++]=r;
    }
public:
    ClothingEvidence(const std::string& prefix,const hides::Store& s):
        made_(s.garments_made),out_(prefix+".clothing-work.csv"){
        if(clothing::runtime::sink)throw std::runtime_error("duplicate clothing observer");
        out_.exceptions(std::ios::badbit|std::ios::failbit);
        out_<<"tick,actor_id,community_id,tile,stone_before,stone_after,made_total,personal_made,recipient_id,recipient_received\n";
        clothing::runtime::context=this;clothing::runtime::sink=collect;
    }
    ClothingEvidence(const ClothingEvidence&)=delete;
    ClothingEvidence& operator=(const ClothingEvidence&)=delete;
    ~ClothingEvidence(){clothing::runtime::sink=nullptr;clothing::runtime::context=nullptr;}
    void drain(const hides::Store& s,std::uint64_t tick){
        if(fault_||s.garments_made<made_||s.garments_made-made_!=count_)
            throw std::runtime_error("unreconciled clothing manufacture");
        for(unsigned i=0;i<count_;++i){
            const auto& r=pending_[i];
            if(r.tick!=tick||r.actor<3||!r.community||!r.personal||r.recipient<3||!r.received||r.made!=made_+i+1||
               r.tile>=std::size_t(width)*height||!r.stone_before||r.stone_before-1!=r.stone_after)
                throw std::runtime_error("invalid clothing receipt");
            out_<<r.tick<<','<<r.actor<<','<<r.community<<','<<r.tile<<','<<r.stone_before<<','<<r.stone_after<<','<<r.made<<','<<r.personal<<','<<r.recipient<<','<<r.received<<'\n';
        }
        made_=s.garments_made;count_=0;
    }
    void flush(){out_.flush();}
};
}
