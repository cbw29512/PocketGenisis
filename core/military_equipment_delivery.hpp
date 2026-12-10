#pragma once
// Qualified military delivery reuses actual civilian paid movement,
// council mandate, and existing stable local item IDs. No free asset.
#include "military_labor.hpp"

namespace genesis::military::labor {
// Standalone candidate issue is retained for controlled legacy custody tests.
// Canonical enlistment uses the atomic consent/admission owner instead.
inline bool issue_candidate_equipment(World& w,const discovery::State& knowledge,
        const construction::State& sites,const multi_field::State& farms,
        const housing::State& homes,const infrastructure::Responsibilities& shelters,
        equipment::Book& stock,const Citizen& chair,Citizen& applicant,
        std::uint64_t organization,std::uint64_t asset,const founder_policy::Sanctuary* sanctuary) noexcept {
    const auto candidate=prepare_enlistment(w,knowledge,sites,farms,homes,shelters,
        chair,applicant,organization,sanctuary);
    if(!candidate.pixel||!equipment::issue(stock,w,asset,organization,applicant))return false;
    project_labor::used(w,applicant.id);return true;
}
// Move a real unissued item one physical tile using the same paid
// material-processing and movement owners as civilian material handoff.
// No speculative workshop or finished asset is created by transport.
inline bool deliver_equipment(World& w,const discovery::State& knowledge,
        const construction::State& sites,const multi_field::State& farms,
        const housing::State& homes,equipment::Book& stock,const Citizen& chair,
        Citizen& worker,std::uint64_t organization,std::uint64_t asset,unsigned destination,
        const founder_policy::Sanctuary* sanctuary) noexcept {
    if(!project_labor::active||!w.tick||!founder_policy::may_work(worker,w.tick)||
       !discovery::available(worker)||is_ill(worker)||worker.x>=width||worker.y>=height||
       live_citizen(w,worker.id)!=&worker||project_labor::blocked(w,worker.id)||
       construction::project_for(sites,worker.id)>=0||discovery::is_researcher(knowledge,worker.id)||
       destination>=w.tiles.size()||
       (sanctuary&&(!founder_policy::valid(*sanctuary)||
        founder_policy::contains(*sanctuary,worker.x,worker.y)||
        founder_policy::contains(*sanctuary,destination%width,destination/width))))return false;
    const auto term=polity::authority_term(w,knowledge,sites,farms,homes,chair,organization,sanctuary);
    if(!term.organization||!mandate::for_term(farms,term)||
       polity::membership(w,sites,farms,homes,worker).polity!=organization)return false;
    // Probe the shared movement owner first. Only the exact requested
    // step may commit; an alternative path never teleports the stock.
    auto probe=worker;
    if(!move_toward(w,probe,int(destination%width),int(destination/width))||
       unsigned(probe.y)*width+probe.x!=destination)return false;
    if(!career::registry::admit_paid_task(career::registry::Role::material_processor,
        worker,w.tick,[&]() noexcept {
            if(!equipment::transport(stock,w,asset,organization,worker,destination))return false;
            worker.x=probe.x;worker.y=probe.y;worker.action=Action::process_material;
            return true;
        }))return false;
    project_labor::used(w,worker.id);return true;
}
} // namespace genesis::military::labor
