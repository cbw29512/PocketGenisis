// Awards are read-only projections, not simulation events or new mechanics.
import {ageTicks,years,attributes} from "./model.mjs";

function leaders(people,measure,{positive=false}={}){
 const candidates=people.map(p=>({pixel:p,value:measure(p)}))
  .filter(r=>r.value!==null&&(!positive||r.value>0));
 if(!candidates.length)return [];
 const best=candidates.reduce((a,b)=>a.value>b.value?a:b).value;
 return candidates.filter(r=>r.value===best)
  .sort((a,b)=>BigInt(a.pixel.citizen_id)<BigInt(b.pixel.citizen_id)?-1:1);
}
const mortal=model=>[...model.people.values()].filter(p=>!p.founder_flag);
const titleCase=s=>s[0].toUpperCase()+s.slice(1);
const display=(rows,format)=>rows.map(r=>({...r,value:format(r.value)}));
// Index completed years in one pass. Never allocate an entry for every
// empty year or scan a millennium of events once per award.
function annualIndex(model){
 const current=BigInt(model.data.tick)/BigInt(model.data.ticks_per_year);
 const people=mortal(model),calendar=BigInt(model.data.ticks_per_year);
 const eligible=new Map(people.map(p=>[p.citizen_id,p]));
 const complete=model.data.history_complete===true&&
  people.every(p=>p.accomplishments!==null&&p.technology_finds!==null);
 const index=new Map();
 if(complete)for(const e of model.events.values()){
  if(!["achievement","discovery"].includes(e.type))continue;
  const year=BigInt(e.tick)/calendar;
  if(year>=current)continue;
  for(const id of e.subject_ids){
   if(!eligible.has(id))continue;
   if(!index.has(year))index.set(year,new Map());
   const tally=index.get(year);
   if(!tally.has(id))tally.set(id,[]);
   tally.get(id).push(e.event_id);
  }
 }
 return {current,eligible,complete,index};
}
function annualResult(model,state,selected){
 const result={title:"Pixel of the Year",year:selected>=0n?String(selected):null,
  scope:"Most recorded accomplishments and first discoveries in one completed world year. One point per credited event; ties share the honor.",
  winners:[],note:""};
 if(selected<0n||selected>=state.current){result.note="Awaiting a completed world year";return result}
 if(!state.complete){
  result.note=model.data.history_complete!==true?"Awaiting complete achievement history":"Awaiting complete individual records";
  return result;
 }
 const tally=state.index.get(selected);
 if(!tally){result.note="No qualifying contributions recorded this year";return result}
 const candidates=[...tally.keys()].map(id=>state.eligible.get(id));
 result.winners=leaders(candidates,p=>tally.get(p.citizen_id).length,{positive:true}).map(r=>({
  ...r,value:r.value+" credited events",event_ids:[...tally.get(r.pixel.citizen_id)]
 }));
 return result;
}
export function annualAward(model,year){
 const state=annualIndex(model);
 return annualResult(model,state,year===undefined?state.current-1n:BigInt(year));
}
export function annualArchive(model){
 const state=annualIndex(model);
 return [...state.index.keys()].sort((a,b)=>a>b?-1:a<b?1:0)
  .map(year=>annualResult(model,state,year));
}
export function personalHonors(model,p){
 return annualArchive(model).flatMap(award=>award.winners
  .filter(r=>r.pixel.citizen_id===p.citizen_id)
  .map(r=>({year:award.year,title:award.title,value:r.value,event_ids:r.event_ids})));
}
export function decoratedPixels(model){
 const people=new Map();
 for(const award of annualArchive(model))for(const row of award.winners){
  const id=row.pixel.citizen_id;
  if(!people.has(id))people.set(id,{pixel:row.pixel,count:0,years:[]});
  const record=people.get(id);record.count++;record.years.push(award.year);
 }
 return [...people.values()].sort((a,b)=>b.count-a.count||
  (BigInt(a.pixel.citizen_id)<BigInt(b.pixel.citizen_id)?-1:1));
}
export function awardShowcase(model){
 const people=mortal(model),living=people.filter(p=>p.alive);
 const ageFormat=v=>years(v,model.data)+" years";
 const discoveryCount=p=>p.technology_finds===null?null:p.technology_finds.length;
 const achievements=p=>p.accomplishments===null?null:p.accomplishments.length;
 const children=new Map(people.map(p=>[p.citizen_id,0]));
 for(const p of model.people.values())for(const parent of p.parents)
  if(children.has(parent))children.set(parent,children.get(parent)+1);
 const complete=model.data.history_complete===true;
 const allAchievements=complete&&people.every(p=>p.accomplishments!==null);
 const allDiscoveries=complete&&people.every(p=>p.technology_finds!==null);
 const record=(title,scope,winners,note="No qualifying Pixel yet")=>({title,scope,winners,note});
 return [
  record("Oldest Living Pixel","Current mortal record",display(leaders(living,ageTicks),ageFormat)),
  record("Greatest Inventor",allDiscoveries?"Lifetime first discoveries":"Recorded discoveries only · incomplete history",
   display(leaders(people,discoveryCount,{positive:true}),v=>v+" first discoveries")),
  record("Longest Life","Completed mortal lifespan",display(leaders(people.filter(p=>!p.alive),ageTicks),ageFormat)),
  record("Most Accomplished",allAchievements?"Lifetime recorded accomplishments":"Awaiting complete achievement history",
   allAchievements?display(leaders(people,achievements,{positive:true}),v=>v+" accomplishments"):[],
   "No complete achievement record yet"),
  record("Family Legacy","Most recorded direct children",display(leaders(people,p=>children.get(p.citizen_id),{positive:true}),v=>v+" children")),
  ...attributes.map(key=>record("Highest "+titleCase(key),"Current effective attribute · living mortals only",
    display(leaders(living,p=>p.attributes[key]?.effective_score??null),v=>v+"/100")))
 ];
}
