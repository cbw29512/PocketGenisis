import {validate} from "./model.mjs";
import {validateTicker} from "./ticker_model.mjs";
export function validateResearch(data){
 const s=validateTicker(data.research);
 if(data.sync_status!=="research_snapshot"||data.history_complete!==false||
  data.identity_history_complete!==true||data.tick!==String(s.tick)||
  data.ticks_per_year!==String(s.ticks_per_year)||!Array.isArray(data.people)||
  data.people.length!==s.births+2||data.people.length>16386||
  !Array.isArray(data.events)||data.events.length>33000)throw Error("Invalid research snapshot");
 const model=validate(data);
 const stages=[0,0,0,0,0];let living=0,founders=0;
 for(const p of model.people.values()){
  const id=BigInt(p.citizen_id);
  if(id>BigInt(s.births+2)||p.founder_flag!==(id<=2n))throw Error("Invalid lifetime identity");
  if(p.alive){
   living++;
   if(p.observed_tick!==data.tick)throw Error("Unaligned living record");
   if(p.founder_flag)founders++;
   else {
    const age=(BigInt(data.tick)-BigInt(p.birth_tick))/BigInt(data.ticks_per_year);
    stages[age<2n?0:age<12n?1:age<18n?2:age<55n?3:4]++;
   }
  }
  if(!p.personality||!["curiosity","diligence","compassion","creativity","sociability","risk_tolerance"].every(k=>Number.isInteger(p.personality[k])&&p.personality[k]>=0&&p.personality[k]<=100))throw Error("Invalid personality record");
 }
 if(living!==s.living||founders!==2||stages.some((n,i)=>n!==[s.infants,s.children,s.adolescents,s.adults,s.elders][i]))throw Error("Research population mismatch");
 return model;
}
