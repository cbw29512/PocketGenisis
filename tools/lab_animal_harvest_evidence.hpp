#pragma once
#include "lab_evidence_file.hpp"
#include "../core/animal_harvest_evidence.hpp"
#include <fstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace genesis::lab {
// At most one food action per live Pixel plus one livestock work action.
// Reserve bounded space once; never allocate or write files in the tick.
class AnimalHarvestEvidence {
    std::vector<harvest::Receipt> pending_;
    EvidenceFile out_;
    bool overflow_{};
    static void collect(void* context,const harvest::Receipt& r) noexcept {
        auto& self=*static_cast<AnimalHarvestEvidence*>(context);
        if(self.pending_.size()>=descendant_capacity+3){self.overflow_=true;return;}
        self.pending_.push_back(r);
    }
public:
    explicit AnimalHarvestEvidence(const std::string& prefix)
        :out_(prefix+".animal-harvests.csv"){
        if(harvest::sink)throw std::runtime_error("harvest observer already installed");
        pending_.reserve(descendant_capacity+3);
        out_.exceptions(std::ios::badbit|std::ios::failbit);
        out_<<"tick,actor_id,tile,species,source,animals_before,animals_after,meat_added\n";
        harvest::context=this;harvest::sink=collect;
    }
    AnimalHarvestEvidence(const AnimalHarvestEvidence&)=delete;
    AnimalHarvestEvidence& operator=(const AnimalHarvestEvidence&)=delete;
    ~AnimalHarvestEvidence(){harvest::sink=nullptr;harvest::context=nullptr;}
    void drain(){
        if(overflow_)throw std::runtime_error("animal harvest evidence overflow");
        for(const auto& r:pending_){
            if(r.species>=wildlife::wolf||r.tile>=std::size_t(width)*height||
               !r.actor||!r.animals_before||r.animals_before-1!=r.animals_after||!r.meat_added)
                throw std::runtime_error("invalid animal harvest receipt");
            out_<<r.tick<<','<<r.actor<<','<<r.tile<<','<<unsigned(r.species)<<','
                <<(r.source==harvest::Source::wild?"wild":"managed")<<','
                <<r.animals_before<<','<<r.animals_after<<','<<r.meat_added<<'\n';
        }
        pending_.clear();
    }
    void flush(){drain();out_.flush();}
};
}
