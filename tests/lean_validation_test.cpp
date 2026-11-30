#define PG_DISPOSABLE_SCALE_PROBE
#define PG_DISPOSABLE_4096_PROBE
#define PG_ANNUAL_SENESCENCE_PROBE
#include "lean_validation_reference.hpp"
#include "senescence.hpp"
#include <iostream>
#include <memory>
#include <stdexcept>
using namespace genesis;
static void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
static void parity(const World& w){
 check(valid_population(w)==reference_population(w),"population parity");
 check(valid_gestations(w)==reference_gestations(w),"gestation parity");
}
int main(){
 try{
  auto w=std::make_unique<World>();initialize(*w,43);
  parity(*w);check(valid_population(*w),"founders valid");
  w->tick=40*ticks_per_year;
  for(unsigned i=0;i<128;++i){
   auto& c=w->descendants[i];c.id=i+3;c.parent1=1;c.parent2=2;
   c.birth_tick=1+i;c.purpose=Purpose::gatherer;
   ++w->descendant_count;++w->next_citizen_id;
   parity(*w);
  }
  check(valid_population(*w),"populated fixture valid");
  w->pregnancies[0]={3,4,w->tick+gestation_ticks};
  w->pregnancy_count=1;parity(*w);check(valid_population(*w),"pregnancy valid");
  w->pregnancies[1]={3,5,w->tick+gestation_ticks};
  w->pregnancy_count=2;parity(*w);check(!valid_population(*w),"duplicate parent rejected");
  w->pregnancy_count=1;w->pregnancies[1]={};
  w->pregnancies[0].parent2=999999;parity(*w);check(!valid_population(*w),"missing parent rejected");
  w->pregnancies[0]={};w->pregnancy_count=0;
  w->archive[0]={w->descendants[0],w->tick,DeathCause::old_age};
  ++w->archive_count;
  for(unsigned i=1;i<w->descendant_count;++i)w->descendants[i-1]=w->descendants[i];
  w->descendants[--w->descendant_count]={};
  parity(*w);check(valid_population(*w),"mixed archive valid");
  const auto saved=w->descendants[0].id;
  w->descendants[0].id=3;parity(*w);check(!valid_population(*w),"duplicate archived identity rejected");
  w->descendants[0].id=saved;
  w->descendants[0].parent2=999999;parity(*w);check(!valid_population(*w),"invalid lineage rejected");
  w->descendants[0].parent2=2;
  w->pregnancies[pregnancy_capacity-1].parent1=1;
  parity(*w);check(!valid_population(*w),"unused pregnancy tail still validated");
  w->pregnancies[pregnancy_capacity-1]={};
  auto& c=w->descendants[0];
  for(unsigned age=0;age<150;++age)for(unsigned delta=0;delta<2;++delta){
   const auto tick=c.birth_tick+age*ticks_per_year+delta;
   const bool expected=tick>c.birth_tick&&(tick-c.birth_tick)%ticks_per_year==0&&
     senescence::risk(age)>0&&senescence::roll(w->seed,c.id,age)<senescence::risk(age);
   check(senescence::due(w->seed,c,tick)==expected,"senescence parity");
  }
  std::cout<<"PASS: lean population and senescence parity at 4096-slot profile\n";
 }catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<'\n';return 1;}
}
