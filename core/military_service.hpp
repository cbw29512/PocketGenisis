#pragma once
#include <cstdint>
#include "rng.hpp"
#include "probability.hpp"

namespace genesis::military::service {
// Stable grades belong to regulated service, not civilian work, skills or
// technology levels. Command grades require separately authorized appointments.
inline constexpr unsigned version=6,grade_count=10;
inline constexpr std::uint64_t exit_domain=UINT64_C(0x4d494c4558495431);
inline constexpr std::uint64_t review_domain=UINT64_C(0x4d494c5245565731);
inline constexpr std::uint64_t consent_domain=UINT64_C(0x4d494c434f4e5331);
// Stable zero-based IDs align with a ten-entry catalog, not a promotion roll.
enum class Grade : std::uint8_t {
    recruit=0,warrior=1,veteran=2,band_leader=3,war_leader=4,
    company_leader=5,field_commander=6,senior_commander=7,
    high_commander=8,chief_commander=9
};
static_assert(unsigned(Grade::chief_commander)+1==grade_count,
              "military grade catalog must contain ten entries");
enum class Status : std::uint8_t { never,active,demobilized,deserted,deceased };
struct Book {
    std::uint64_t organization{},first_enlisted{},enlisted{},ended{};
    std::uint64_t terms{},training{},duty{},last_action{},last_promotion{};
    std::uint16_t prior_occupation{};
    Grade grade{};
    Status status{};
    std::uint64_t offered{},offer_organization{},offer_term{};
    std::uint16_t offer_faces{},offer_roll{};
    std::uint64_t last_training{},review_tick{},review_term{},review_organization{};
    std::uint8_t review_grade{},review_faces{},review_roll{};
    std::uint64_t exit_checked{},exit_organization{},exit_enlisted{};
    std::uint8_t exit_faces{},exit_roll{};
    // Current command appointment, distinct from permanently earned grade.
    std::uint64_t command_since{},command_term{},command_serial{},command_chair{};
    std::uint32_t command_minimum{};
};
inline unsigned consent_draw(std::uint64_t seed,std::uint64_t id,
        std::uint64_t organization,std::uint64_t term) noexcept {
    Rng root{seed^consent_domain};Rng actor{root.next()^id};
    Rng local{actor.next()^organization};Rng rng{local.next()^term};
    std::uint32_t roll{};rng.bounded(probability::faces,roll);return roll;
}
inline bool consent_replay(const Book& b,std::uint64_t seed,std::uint64_t id) noexcept {
    return !b.offered||b.offer_roll==consent_draw(seed,id,b.offer_organization,b.offer_term);
}
inline unsigned review_draw(std::uint64_t seed,std::uint64_t id,
        std::uint64_t organization,std::uint64_t term,std::uint64_t tick) noexcept {
    Rng root{seed^review_domain};Rng actor{root.next()^id};
    Rng local{actor.next()^organization};Rng session{local.next()^term};
    Rng rng{session.next()^tick};std::uint32_t roll{};rng.bounded(100,roll);return roll;
}
inline bool review_replay(const Book& b,std::uint64_t seed,std::uint64_t id) noexcept {
    return !b.review_tick||b.review_roll==review_draw(seed,id,b.review_organization,
                                                       b.review_term,b.review_tick);
}
inline unsigned exit_draw(std::uint64_t seed,std::uint64_t id,
        std::uint64_t organization,std::uint64_t enlisted,std::uint64_t tick) noexcept {
    Rng root{seed^exit_domain};Rng actor{root.next()^id};
    Rng local{actor.next()^organization};Rng term{local.next()^enlisted};
    Rng rng{term.next()^tick};std::uint32_t roll{};rng.bounded(100,roll);return roll;
}
inline bool exit_replay(const Book& b,std::uint64_t seed,std::uint64_t id) noexcept {
    return !b.exit_checked||b.exit_roll==exit_draw(seed,id,b.exit_organization,
                                                  b.exit_enlisted,b.exit_checked);
}
inline bool valid(const Book& b,std::uint64_t id,std::uint64_t arrival,
                  std::uint64_t observed) noexcept {
    if(!b.offered){
        if(b.offer_organization||b.offer_term||b.offer_faces||b.offer_roll)return false;
    }else if(id<3||b.offered<arrival||b.offered>observed||
        !b.offer_organization||b.offer_term<b.offer_organization||b.offer_term>b.offered||
        !b.offer_faces||b.offer_faces>=probability::faces||b.offer_roll>=probability::faces)
        return false;
    if(!b.review_tick){
        if(b.review_term||b.review_organization||b.review_grade||b.review_faces||b.review_roll)return false;
    }else if(id<3||!b.review_organization||b.review_term<b.review_organization||
       b.review_term>b.review_tick||b.review_tick>observed||b.review_tick>b.last_training||
       !b.review_grade||b.review_grade>=grade_count||!b.review_faces||b.review_faces>=100||b.review_roll>=100||
       (probability::succeeds_on<100>(b.review_roll,b.review_faces)?
        unsigned(b.grade)<b.review_grade:unsigned(b.grade)+1<b.review_grade))return false;
    if(!b.command_since){
        if(b.command_term||b.command_serial||b.command_chair||b.command_minimum)return false;
    }else if(b.status!=Status::active||unsigned(b.grade)<unsigned(Grade::band_leader)||
        b.command_since<b.enlisted||b.command_since>observed||
        b.command_term<b.organization||b.command_term>b.command_since||
        !b.command_serial||b.command_chair<3||b.command_chair==id||
        b.command_minimum<2||b.command_since<b.last_promotion)return false;
    if(!b.exit_checked){
        if(b.exit_organization||b.exit_enlisted||b.exit_faces||b.exit_roll)return false;
    }else if(id<3||!b.first_enlisted||!b.exit_organization||
        b.exit_enlisted<b.first_enlisted||b.exit_enlisted>b.enlisted||
        b.exit_organization>b.exit_enlisted||b.exit_checked<b.exit_enlisted||
        b.exit_checked>observed||!b.exit_faces||b.exit_faces>=100||b.exit_roll>=100||
        (b.exit_enlisted==b.enlisted&&
         (b.exit_organization!=b.organization||
          (b.ended&&b.exit_checked>b.ended)||
          (probability::succeeds_on<100>(b.exit_roll,b.exit_faces)&&
           (b.status!=Status::deserted||b.ended!=b.exit_checked)))))return false;
    if(bool(b.training)!=bool(b.last_training)||b.last_training>b.last_action||
       (b.last_training&&b.last_training<b.first_enlisted))return false;
    if(unsigned(b.grade)>=grade_count||
       unsigned(b.status)>unsigned(Status::deceased))return false;
    if(b.status==Status::never)return !b.organization&&!b.first_enlisted&&!b.enlisted&&
        !b.ended&&!b.terms&&!b.training&&!b.duty&&!b.last_action&&!b.last_promotion&&
        !b.prior_occupation&&b.grade==Grade::recruit;
    if(id<3||!b.organization||!b.terms||!b.first_enlisted||
       b.first_enlisted<arrival||b.first_enlisted>b.enlisted||
       b.enlisted>observed||b.terms>b.enlisted-b.first_enlisted+1||
       (b.status==Status::active?b.ended!=0:(b.ended<b.enlisted||b.ended>observed)))
        return false;
    const auto limit=b.status==Status::active?observed:b.ended;
    if(b.training>UINT64_MAX-b.duty)return false;
    const auto actions=b.training+b.duty;
    if(bool(actions)!=bool(b.last_action)||b.last_action>limit||
       (actions&&(b.last_action<b.first_enlisted||
                  actions>b.last_action-b.first_enlisted+1)))return false;
    return (b.grade==Grade::recruit?b.last_promotion==0:
        b.training&&b.last_promotion>=b.first_enlisted&&b.last_promotion<=limit&&
        b.last_promotion<=b.last_action);
}
// Canonical world admission is deliberately closed until the actual
// authority, equipment and labor owners can verify nonempty service.
// Shared live, genealogy and archive validators all use this gate.
inline bool runtime_admitted(const Book& b) noexcept {
    return b.status==Status::never&&!b.offered&&!b.review_tick&&!b.exit_checked;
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
    ++(training?b.training:b.duty);b.last_action=tick;
    if(training)b.last_training=tick;
    return true;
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
inline void revoke_command(Book& b) noexcept {
    b.command_since=b.command_term=b.command_serial=b.command_chair=0;
    b.command_minimum=0;
}
inline bool end(Book& b,std::uint64_t tick,Status reason) noexcept {
    if(b.status!=Status::active||tick<b.enlisted||tick<b.last_action||
       (reason!=Status::demobilized&&reason!=Status::deserted&&reason!=Status::deceased))
        return false;
    revoke_command(b);b.status=reason;b.ended=tick;return true;
}
inline void archive(Book& b,std::uint64_t tick) noexcept {
    // The common death archive is the owner of the immutable final record.
    if(b.status==Status::active)(void)end(b,tick,Status::deceased);
}
}
