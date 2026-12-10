#pragma once
#include <cstdint>

namespace genesis::military::service {
// Stable grades belong to regulated service, not civilian work, skills or
// technology levels. Command grades require separately authorized appointments.
inline constexpr unsigned version=5,grade_count=10;
// Stable zero-based IDs align with a ten-entry catalog, not a promotion roll.
enum class Grade : std::uint8_t {
    recruit=0,warrior=1,veteran=2,band_leader=3,war_leader=4,
    company_leader=5,field_commander=6,senior_commander=7,
    high_commander=8,chief_commander=9
};
static_assert(unsigned(Grade::chief_commander)+1==grade_count,
              "military grade catalog must contain ten entries");
enum class Status : std::uint8_t { never,active,demobilized,deserted,deceased };
// Latest admitted term provenance. A staged book has zero provenance and
// cannot enter canonical world state. Historical terms remain in receipts.
struct Admission {
    std::uint64_t asset{},chair{},mandate{};
    std::uint8_t strength{},inclination{},faces{},roll{};
};
inline bool empty(const Admission& a) noexcept {
    return !a.asset&&!a.chair&&!a.mandate&&!a.strength&&!a.inclination&&!a.faces&&!a.roll;
}
inline bool admitted(const Admission& a,std::uint64_t enlisted) noexcept {
    return a.asset&&a.chair>=3&&a.mandate&&a.mandate<=enlisted&&
           a.strength&&a.strength<=100&&a.inclination&&a.inclination<=100&&
           a.faces>=1&&a.faces<=99&&a.roll>=1&&a.roll<=a.faces;
}
struct Book {
    std::uint64_t organization{},first_enlisted{},enlisted{},ended{};
    std::uint64_t terms{},training{},duty{},last_action{},last_promotion{};
    std::uint16_t prior_occupation{};
    Grade grade{};
    Status status{};
    Admission admission{};
    // Latest physical replacement, independent of immutable admission proof.
    std::uint64_t replacement_asset{},replacement_tick{};
    std::uint64_t command_since{}; // Actual appointment, distinct from earned grade.
};
inline std::uint64_t current_asset(const Book& b) noexcept {
    return b.replacement_asset?b.replacement_asset:b.admission.asset;
}
inline std::uint64_t current_issue_tick(const Book& b) noexcept {
    return b.replacement_tick?b.replacement_tick:b.enlisted;
}
inline bool valid(const Book& b,std::uint64_t id,std::uint64_t arrival,
                  std::uint64_t observed) noexcept {
    if(unsigned(b.grade)>=grade_count||
       unsigned(b.status)>unsigned(Status::deceased))return false;
    if(b.status==Status::never)return !b.organization&&!b.first_enlisted&&!b.enlisted&&
        !b.ended&&!b.terms&&!b.training&&!b.duty&&!b.last_action&&!b.last_promotion&&
        !b.prior_occupation&&b.grade==Grade::recruit&&empty(b.admission)&&
        !b.replacement_asset&&!b.replacement_tick&&!b.command_since;
    if(id<3||!b.organization||!b.terms||!b.first_enlisted||
       b.first_enlisted<arrival||b.first_enlisted>b.enlisted||
       b.enlisted>observed||b.terms>b.enlisted-b.first_enlisted+1||
       (b.status==Status::active?b.ended!=0:(b.ended<b.enlisted||b.ended>observed)))
        return false;
    if(!empty(b.admission)&&!admitted(b.admission,b.enlisted))return false;
    const auto limit=b.status==Status::active?observed:b.ended;
    if(bool(b.replacement_asset)!=bool(b.replacement_tick)||
       (b.replacement_asset&&(!admitted(b.admission,b.enlisted)||
        b.replacement_asset==b.admission.asset||b.replacement_tick<=b.enlisted||
        b.replacement_tick>limit)))return false;
    if(b.command_since&&(b.status!=Status::active||b.grade!=Grade::band_leader||
        b.command_since<b.enlisted||b.command_since<b.last_promotion||
        b.command_since>b.last_action))return false;
    if(b.training>UINT64_MAX-b.duty)return false;
    const auto actions=b.training+b.duty;
    if(bool(actions)!=bool(b.last_action)||b.last_action>limit||
       (actions&&(b.last_action<b.first_enlisted||
                  actions>b.last_action-b.first_enlisted+1)))return false;
    return (b.grade==Grade::recruit?b.last_promotion==0:
        b.training&&b.last_promotion>=b.first_enlisted&&b.last_promotion<=limit&&
        b.last_promotion<=b.last_action);
}
// Staging alone does not establish admission. The composite world owner
// additionally verifies actual active custody; archived terms keep proof.
inline bool runtime_admitted(const Book& b) noexcept {
    return b.status==Status::never?empty(b.admission):admitted(b.admission,b.enlisted);
}
// The caller must reserve real organization membership, equipment, labor
// and rations through their authoritative owners before publishing admission.
// This does not create those assets or an enlistment opportunity.
template<class Admit>
inline bool enlist(Book& b,std::uint64_t id,std::uint64_t arrival,std::uint64_t tick,
        std::uint64_t organization,std::uint16_t prior_occupation,
        const Admit& verified_admission) noexcept {
    static_assert(noexcept(verified_admission()),"admission owner must not throw");
    if(!valid(b,id,arrival,tick)||id<3||!tick||tick<arrival||!organization||
       b.status==Status::active||b.status==Status::deceased||
       (b.ended&&tick<=b.ended)||b.terms==UINT64_MAX)return false;
    auto next=b;
    next.organization=organization;next.enlisted=tick;next.ended=0;
    if(!next.first_enlisted)next.first_enlisted=tick;
    ++next.terms;next.prior_occupation=prior_occupation;next.status=Status::active;
    next.admission={}; // A new term cannot inherit an old admission proof.
    next.replacement_asset=next.replacement_tick=0;next.command_since=0;
    if(!valid(next,id,arrival,tick)||!verified_admission())return false;
    b=next;return true;
}
// Reserve the same action used by the civilian scheduler before calling.
// No time-based XP or extra ration relief is credited by this transaction.
template<class Commit>
inline bool credit(Book& b,std::uint64_t tick,bool training,
                   const Commit& actual_duty) noexcept {
    static_assert(noexcept(actual_duty()),"duty owner must not throw");
    if(b.status!=Status::active||tick<b.enlisted||tick<=b.last_action||
       b.training>UINT64_MAX-b.duty||b.training+b.duty==UINT64_MAX)return false;
    if(!actual_duty())return false;
    ++(training?b.training:b.duty);b.last_action=tick;return true;
}
// Only an actual qualified service review may advance a single grade.
// Command eligibility is not inferred from time served or personal power.
template<class Admit>
inline bool promote(Book& b,std::uint64_t tick,Grade next,
                    const Admit& verified_review) noexcept {
    static_assert(noexcept(verified_review()),"promotion owner must not throw");
    if(b.status!=Status::active||!b.training||tick!=b.last_action||
       tick<=b.last_promotion||unsigned(next)!=unsigned(b.grade)+1||
       unsigned(next)>=grade_count||!verified_review())return false;
    b.grade=next;b.last_promotion=tick;return true;
}
inline bool end(Book& b,std::uint64_t tick,Status reason) noexcept {
    if(b.status!=Status::active||tick<b.enlisted||tick<b.last_action||
       (reason!=Status::demobilized&&reason!=Status::deserted&&reason!=Status::deceased))
        return false;
    b.status=reason;b.ended=tick;b.command_since=0;return true;
}
inline void archive(Book& b,std::uint64_t tick) noexcept {
    // The common death archive is the owner of the immutable final record.
    if(b.status==Status::active)(void)end(b,tick,Status::deceased);
}
}
