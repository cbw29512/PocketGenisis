#pragma once
// Included inside wildlife::budget. Density-dependent encounter probability
// N/(N+K), inspired by saturating functional responses. K is provisional
// in this dimensionless tile model, not a measured ecological coefficient.
// One attempt per predator per feeding pulse, shared with recruitment.
namespace encounter {
inline constexpr unsigned half_saturation=8;
inline unsigned hunt(WildlifeTile& t,unsigned wanted,Totals& out,
                     unsigned& attempts,Rng& rng) noexcept {
    unsigned obtained=0;
    while(attempts&&obtained<wanted){
        unsigned prey_count=0;
        for(std::size_t k=0;k<wolf;++k)prey_count+=t.count[k];
        if(!prey_count)break;
        --attempts;++out.hunt_attempts;
        std::uint32_t roll{};
        rng.bounded(prey_count+half_saturation,roll);
        if(roll>=prey_count)continue;
        // Successful encounter chooses a living animal by abundance.
        // No species floor, no guaranteed capture of the last individual.
        std::size_t k=0;
        while(roll>=t.count[k]){roll-=t.count[k];++k;}
        condition::remove(t,k,1);
        obtained+=yield[k];++out.hunt_successes;++out.predation;++out.deaths;
#ifdef PG_WILDLIFE_CAUSE_EVIDENCE
        ++out.by_species[k].predation;
#endif
    }
    const auto used=std::min(obtained,wanted);
    out.hunt_energy+=obtained;out.hunt_unused+=obtained-used;
    return used;
}
}
