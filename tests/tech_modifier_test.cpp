#define PG_D1000_RESEARCH_PROBE
#include "../core/annual_research.hpp"
#include "../core/discovery.hpp"
#include <cstdint>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <string>

static void check(bool ok,const char* why) {
    if(!ok) throw std::runtime_error(why);
}

int main() {
    try {
        using genesis::annual_research::ai_base_chance;
        using genesis::annual_research::configured_probability_ppm;
        using genesis::annual_research::research_complexity_modifier;
        using genesis::annual_research::resolve;
        using genesis::annual_research::AnnualState;
        using genesis::annual_research::Outcome;
        using genesis::probability::annual_research_threshold;
        using genesis::probability::ordinary_level;
        using genesis::probability::BasisPoints;
        using genesis::probability::full;
        namespace discovery=genesis::discovery;

        static_assert(ordinary_level(0).benefit==0&&ordinary_level(0).counterweight==0);
        static_assert(ordinary_level(1).benefit==10&&ordinary_level(1).counterweight==5);
        static_assert(ordinary_level(5).benefit==50&&ordinary_level(5).counterweight==25);
        static_assert(ordinary_level(6).benefit==0&&ordinary_level(6).counterweight==0);
        static_assert(ordinary_level(100).benefit==0&&ordinary_level(100).counterweight==0);
        static_assert(configured_probability_ppm(ordinary_level(1).benefit)==1000);
        static_assert(configured_probability_ppm(ordinary_level(1).counterweight)==500);
        static_assert(configured_probability_ppm(ordinary_level(5).benefit)==5000);
        static_assert(configured_probability_ppm(ordinary_level(5).counterweight)==2500);

        for(unsigned level=0;level<=5;++level) {
            const auto modifier=research_complexity_modifier(level,5);
            check(modifier==-ordinary_level(level).counterweight,"counterweight sign drifted");
            check(modifier!=ordinary_level(level).benefit-ordinary_level(level).counterweight || level==0,
                  "research must not also receive the benefit");
            check(research_complexity_modifier(level,100)==0,"AI must not take the ordinary counterweight");
        }
        check(research_complexity_modifier(50,100)==0&&research_complexity_modifier(99,100)==0,
              "upper AI levels must not take ordinary_level");
        check(ai_base_chance(0)==10000&&ai_base_chance(99)==100&&ai_base_chance(100)==0,
              "AI base chance drifted");

        const BasisPoints base=5000;
        const auto plain=annual_research_threshold({base,0,1,true,true});
        const auto once=annual_research_threshold({base,research_complexity_modifier(4,5),1,true,true});
        const auto twice=annual_research_threshold({base,BasisPoints(research_complexity_modifier(4,5)*2),1,true,true});
        check(once<plain&&twice<once,"one counterweight application must be strictly milder than two");
        check(annual_research_threshold({base,research_complexity_modifier(0,5),1,true,true})==plain,
              "level zero changed the research threshold");
        // Unrelated technology: its own level-zero check is the unmodified threshold.
        check(annual_research_threshold({base,research_complexity_modifier(0,5),1,true,true})==plain,
              "an unrelated level-zero technology inherited a modifier");

        check(annual_research_threshold({20,-25,1,true,true})==0,"negative chance must saturate at zero");
        check(annual_research_threshold({full,ordinary_level(5).benefit,1,true,true})==999,
              "a large benefit must saturate below certainty");
        const auto extreme=std::numeric_limits<BasisPoints>::max();
        check(annual_research_threshold({full,extreme,1,true,true})==999,"positive overflow must saturate");
        check(annual_research_threshold({1,std::numeric_limits<BasisPoints>::min(),1,true,true})==0,
              "negative overflow must saturate at zero");

        AnnualState relevant{};
        AnnualState unrelated{};
        const genesis::probability::ResearchInput affected{base,research_complexity_modifier(3,5),1,true,true};
        const genesis::probability::ResearchInput untouched{base,0,1,true,true};
        check(resolve(relevant,1,5,affected,0).outcome==Outcome::advanced,"relevant advance failed");
        check(resolve(unrelated,1,5,untouched,0).outcome==Outcome::advanced,"unrelated advance failed");
        check(relevant.effective_ppm==std::uint64_t(annual_research_threshold(affected))*1000u,
              "effective exposure is not the single modified threshold");
        check(unrelated.effective_ppm==std::uint64_t(plain)*1000u,
              "unrelated technology absorbed the counterweight");
        check(relevant.configured_ppm==configured_probability_ppm(base),
              "configured exposure must stay the pre-modifier chance");
        check(relevant.effective_ppm<unrelated.effective_ppm,"counterweight did not lower the relevant chance");

        discovery::State levels{};
        levels.community_count=2;
        levels.communities[0].id=1;
        levels.communities[1].id=2;
        levels.communities[0].annual[0].level=5;
        levels.communities[1].annual[0].level=1;
        levels.communities[0].annual[1].level=0;
        check(discovery::retained_upgrades(levels)==4,"retained upgrades must count only levels above 1");
        levels.successes=3;levels.failures=2;
        check(discovery::completed_research_labor(levels)==5u*discovery::work_required,
              "completed labor must be finished experiments times the work requirement");
        bool named_ai=false;
        for(const auto& rule:discovery::rules)
            if(std::string(rule.name)=="AI") named_ai=true;
        check(!named_ai,"the discovery tree now names an AI technology");
        std::cout<<"PASS technology modifier math\n";
        return 0;
    } catch(const std::exception& e) {
        std::cerr<<"FAIL technology modifier "<<e.what()<<'\n';
        return 1;
    }
}
