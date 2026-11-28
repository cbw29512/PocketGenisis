#pragma once
#include "discovery.hpp"
namespace genesis::knowledge_continuity {
// Candidate only: no checkpoint or canonical tick changes. The future
// authoritative scheduler must own these records and verify provenance.
struct Holder {
    std::uint64_t citizen_id{};
    discovery::Mask known{};
};
struct Evidence {
    std::uint64_t artifact_id{};
    std::uint16_t tile{};
    discovery::Tech tech{};
    std::uint8_t condition{}; // 0 destroyed, 100 intact
};
enum class Result : std::uint8_t { invalid, failed, learned };
static_assert(discovery::tech_count<=16,"knowledge mask width");
inline constexpr unsigned valid_bits=(1u<<unsigned(discovery::tech_count))-1u;
inline bool valid(const Holder& h) noexcept {
    return h.citizen_id && !(unsigned(h.known)&~valid_bits);
}
inline bool valid_tech(discovery::Tech t) noexcept {
    return unsigned(t)<unsigned(discovery::tech_count);
}
inline bool holds(const Holder& h,discovery::Tech t) noexcept {
    return valid(h)&&valid_tech(t)&&(h.known&discovery::tech_bit(t));
}
// Sorted unique holders make census independent of compacted citizen slots.
// Archived IDs never contribute; observer counts are not an action input.
inline bool living_count(const World& w,const Holder* rows,std::size_t count,
                         discovery::Tech t,std::size_t& result) noexcept {
    result=0;
    if(!valid_tech(t)||(!rows&&count)||count>w.descendants.size()+2||
       w.descendant_count>w.descendants.size())return false;
    for(std::size_t i=0;i<count;++i)
        if(!valid(rows[i])||(i&&rows[i-1].citizen_id>=rows[i].citizen_id))return false;
    const auto has=[&](std::uint64_t id){
        std::size_t lo=0,hi=count;
        while(lo<hi){
            const auto mid=lo+(hi-lo)/2;
            if(rows[mid].citizen_id<id)lo=mid+1;else hi=mid;
        }
        return lo<count&&rows[lo].citizen_id==id&&holds(rows[lo],t);
    };
    for(const auto& c:w.founders)result+=has(c.id);
    for(std::size_t i=0;i<w.descendant_count;++i)result+=has(w.descendants[i].id);
    return true;
}
inline bool available(const Citizen& c,const Holder& h) noexcept {
    return valid(h)&&h.citizen_id==c.id&&c.x<width&&c.y<height&&discovery::available(c);
}
inline bool eligible(const Holder& h,discovery::Tech t) noexcept {
    return valid(h)&&valid_tech(t)&&discovery::eligible(h.known,t);
}
inline Result teach(const Citizen& teacher,const Holder& source,const Citizen& learner,
                    Holder& target,discovery::Tech tech) noexcept {
    if(!available(teacher,source)||!available(learner,target)||
       source.citizen_id==target.citizen_id||teacher.x!=learner.x||teacher.y!=learner.y||
       !holds(source,tech)||!eligible(target,tech))return Result::invalid;
    target.known|=discovery::tech_bit(tech);
    return Result::learned;
}
// No automatic discovery from a ruin. One externally qualified work attempt;
// candidate cap of 100 basis points (1%) at full condition, not a per-tick rate.
// The caller must supply an authentic physical artifact and seeded roll.
inline Result study(const Citizen& learner,Holder& target,const Evidence& e,
                    bool completed_work,unsigned roll_bp) noexcept {
    if(!available(learner,target)||!e.artifact_id||!e.condition||e.condition>100||
       e.tile!=std::size_t(learner.y)*width+learner.x||!completed_work||
       roll_bp>=10000||!eligible(target,e.tech))return Result::invalid;
    if(roll_bp>=e.condition)return Result::failed;
    target.known|=discovery::tech_bit(e.tech);
    return Result::learned;
}
}
