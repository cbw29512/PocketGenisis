#include "../core/relationship_kinship.hpp"
#include <iostream>
#include <memory>
#include <stdexcept>
using namespace genesis;
using namespace genesis::relationships;
static void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
int main(){
    try{
        auto w=std::make_unique<World>();initialize(*w,42);
        auto a=w->founders[0],b=w->founders[1];a.personality.fill(80);b.personality.fill(80);
        Bond bond{1,2};
        Interaction good{true,true,false,true,true,true,0,0};
        auto tick=pulse;
        check(advance(bond,a,b,tick,{}).accepted&&!bond.first_met&&!bond.affection_a,"no contact no attachment");
        tick+=pulse;
        check(advance(bond,a,b,tick,good).accepted&&bond.first_met==tick,"first observed meeting");
        check(!advance(bond,a,b,tick,good).accepted&&bond.affection_a==5,"duplicate pulse refused");
        auto one=good;one.roll_b=99;
        for(unsigned n=0;n<20;++n){tick+=pulse;check(advance(bond,a,b,tick,one).accepted,"one-sided contact");}
        check(bond.affection_a==100&&bond.affection_b==5&&bond.stage==Stage::acquaintance,"one-sided attraction cannot force love");
        auto unavailable=good;unavailable.available_b=false;
        for(unsigned n=0;n<20;++n){tick+=pulse;advance(bond,a,b,tick,unavailable);}
        check(bond.stage==Stage::friends&&!bond.first_love,"unavailable partner cannot be forced");
        tick+=pulse;check(advance(bond,a,b,tick,good).event==Event::mutual_love,"mutual first love");
        const auto first=bond.first_love;
        tick+=pulse;check(advance(bond,a,b,tick,good).event==Event::partnership&&valid(bond),"partnership independent of births");
        auto dispute=good;dispute.kindness=false;dispute.disagreement=true;
        bool separated=false;
        for(unsigned n=0;n<12;++n){tick+=pulse;separated|=advance(bond,a,b,tick,dispute).event==Event::separation;}
        check(separated&&bond.stage==Stage::separated&&!bond.together_since&&bond.first_love==first,"separation preserves history");
        bool reconciled=false;
        for(unsigned n=0;n<30;++n){tick+=pulse;reconciled|=advance(bond,a,b,tick,good).event==Event::reconciliation;}
        check(reconciled&&bond.stage==Stage::partners&&bond.first_love==first&&valid(bond),"reconciliation keeps first love");
        tick=bond.together_since+50*ticks_per_year;
        check(advance(bond,a,b,tick,{}).event==Event::anniversary&&valid(bond),"continuous fifty-year anniversary");
        tick+=pulse;check(advance(bond,a,b,tick,good).event==Event::none,"anniversary awarded once");
        DeathRecord death{};death.citizen.id=3;death.death_tick=tick+1;
        check(!bereave(bond,death).accepted,"unrelated death rejected");
        // Use a separate mortal pair to test bereavement; founders cannot die.
        Bond mortal=bond;mortal.a=3;mortal.b=4;
        check(bereave(mortal,death).event==Event::bereavement&&valid(mortal)&&mortal.first_love==first,"death preserves romantic history");
        check(!bereave(mortal,death).accepted,"duplicate bereavement refused");
        w->tick=20*ticks_per_year;w->descendant_count=2;
        auto& c=w->descendants[0];auto& d=w->descendants[1];
        c.id=3;d.id=4;c.birth_tick=d.birth_tick=1;c.parent1=d.parent1=1;c.parent2=d.parent2=2;
        check(romance_allowed(*w,a,b)&&romance_allowed(*w,c,d)&&!romance_allowed(*w,a,c),"founder pair and adult descendants");
        check(!romance_allowed(*w,c,c),"distinct identity required");
        d.birth_tick=w->tick-17*ticks_per_year;
        check(!romance_allowed(*w,c,d),"underage romance rejected");
        d.birth_tick=1;
        Bond siblings{3,4};auto platonic=good;platonic.romance_allowed=false;
        tick=w->tick;
        for(unsigned n=0;n<25;++n){tick+=pulse;advance(siblings,c,d,tick,platonic);}
        check(siblings.stage==Stage::friends&&!siblings.first_love,"platonic friendship remains independent of romance");
        std::cout<<"PASS mutual affection, friendship, partnership, separation, reunion, milestones and adult eligibility\n";return 0;
    }catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}
}
