#include "../../core/annual_research.hpp"
#include <iostream>
using namespace genesis::annual_research;
int main() {
    const genesis::probability::ResearchInput paid{5000,0,1,true,true};
    auto unpaid=paid; unpaid.work_paid=false;
    AnnualState state{};
    if(resolve(state,1,5,unpaid,0).outcome!=Outcome::ineligible || state.attempts) return 1;
    if(resolve(state,1,5,paid,999).outcome!=Outcome::failed) return 2;
    if(resolve(state,1,5,paid,0).outcome!=Outcome::already_checked) return 3;
    for(unsigned year=2;year<=6;++year)
        if(resolve(state,year,5,paid,0).outcome!=Outcome::advanced) return 4;
    if(state.level!=5 || state.historical_max!=5 || state.attempts!=6 ||
       state.failures!=1 || state.advances!=5) return 5;
    if(resolve(state,7,5,paid,0).outcome!=Outcome::complete) return 6;
    state.level=2; // Simulate externally accounted knowledge loss.
    if(resolve(state,7,5,paid,0).outcome!=Outcome::advanced ||
       state.historical_max!=5) return 7;
    if(resolve(state,6,5,paid,0).outcome!=Outcome::invalid) return 8;
    AnnualState ai{};
    for(unsigned year=0;year<100;++year)
        if(resolve(ai,year,100,paid,0).outcome!=Outcome::advanced) return 9;
    if(ai.level!=100 || resolve(ai,100,100,paid,0).outcome!=Outcome::complete) return 10;
    if(resolve(ai,101,100,paid,1000).outcome!=Outcome::invalid) return 11;
    // Verify the final AI level has ten winning faces before modifiers.
    if(ai_base_chance(99)!=100 || ai_base_chance(100)!=0) return 12;
    AnnualState corrupt{}; corrupt.failures=1;
    if(resolve(corrupt,1,5,paid,0).outcome!=Outcome::invalid || corrupt.attempts!=0) return 13;
    AnnualState late{}; late.level=99; late.historical_max=99;
    if(resolve(late,1,100,paid,10).outcome!=Outcome::failed) return 14;
    if(resolve(late,2,100,paid,9).outcome!=Outcome::advanced || late.level!=100) return 15;
    std::cout<<"Annual research transition checks passed\n";
}
