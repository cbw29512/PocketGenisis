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
function counts(model,people,start,end){
 const totals=new Map(people.map(p=>[p.citizen_id,0]));
 for(const e of model.events.values()){
  if(!["achievement","discovery"].includes(e.type)||BigInt(e.tick)<start||BigInt(e.tick)>=end)continue;
  for(const id of e.subject_ids)if(totals.has(id))totals.set(id,totals.get(id)+1);
 }
 return totals;
}
export function annualAward(model,year){
 const calendar=BigInt(model.data.ticks_per_year),current=BigInt(model.data.tick)/calendar;
 const selected=year===undefined?current-1n:BigInt(year);
 const result={title:"Pixel of the Year",year:selected>=0n?String(selected):null,
  scope:"Most recorded accomplishments and first discoveries in one completed world year. One point per credited event; ties share the honor.",
  winners:[],note:""};
 if(selected<0n||selected>=current){result.note="Awaiting a completed world year";return result}
 if(model.data.history_complete!==true){result.note="Awaiting complete achievement history";return result}
 const people=mortal(model);
 if(people.some(p=>p.accomplishments===null||p.technology_finds===null)){
  result.note="Awaiting complete individual records";return result;
 }
 const totals=counts(model,people,selected*calendar,(selected+1n)*calendar);
 result.winners=display(leaders(people,p=>totals.get(p.citizen_id),{positive:true}),v=>v+" credited events");
 if(!result.winners.length)result.note="No qualifying contributions recorded this year";
 return result;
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
