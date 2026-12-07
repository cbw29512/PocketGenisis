#pragma once
#include "../core/integrated_world.hpp"
#include <fstream>
#include <string>

namespace genesis::lab {
// Read-only rule metadata. Emit actual compiled parameters rather than infer
// biological capabilities from observed mean death age or the profile label.
inline void write_longevity_rules(const std::string& prefix){
    std::ofstream out(prefix+".longevity-rules.json",std::ios::out|std::ios::trunc);
    out.exceptions(std::ios::badbit|std::ios::failbit);
    out<<"{\n  \"schema\": 1,\n  \"scope\": \"compiled_lab_rules\",\n"
       <<"  \"ticks_per_year\": "<<ticks_per_year<<",\n";
#if defined(PG_LAB_OLD_AGE_THRESHOLD_EXPERIMENT)
    out<<"  \"mortality_policy\": \"threshold_senescence_d1000\",\n"
       <<"  \"biological_median_years\": null,\n"
       <<"  \"primitive_old_age_onset_years\": "<<senescence::primitive_onset<<",\n"
       <<"  \"old_age_50_percent_offset_years\": 50,\n";
#elif defined(PG_NATURAL_BALANCE_LAB_PROBE) || defined(PG_LAB_PRIMITIVE_MORTALITY) || defined(PG_ELECROW_GENESIS_TRIAL)
    out<<"  \"mortality_policy\": \"natural_balance\",\n"
       <<"  \"biological_median_years\": "
       <<natural_balance_mortality::primitive_lab_median<<",\n";
#elif defined(PG_ANNUAL_SENESCENCE_PROBE)
    out<<"  \"mortality_policy\": \"annual_senescence\",\n"
       <<"  \"biological_median_years\": null,\n";
#else
    out<<"  \"mortality_policy\": \"assigned_lifespan\",\n"
       <<"  \"biological_median_years\": null,\n";
#endif
#ifdef PG_AGE_FERTILITY_LAB_PROBE
    const age_fertility::AgingBenefit benefit{};
    out<<"  \"fertility_policy\": \"age_curve\",\n"
       <<"  \"qualifying_reproductive_aging_gain_years\": "
       <<benefit.qualifying_gain_years<<",\n"
       <<"  \"fertility_end_age_years\": "<<age_fertility::end_age(benefit)<<",\n"
       <<"  \"longevity_years_per_fertility_year\": "
       <<age_fertility::longevity_years_per_fertility_year<<"\n";
#else
    out<<"  \"fertility_policy\": \"legacy_adult_eligibility\",\n"
       <<"  \"qualifying_reproductive_aging_gain_years\": null,\n"
       <<"  \"fertility_end_age_years\": null,\n"
       <<"  \"longevity_years_per_fertility_year\": null\n";
#endif
    out<<"}\n";
    out.flush();
}
}
