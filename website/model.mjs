// Pure read-only projection: no DOM, clocks, random draws or simulation.
export const attributes=["strength","endurance","constitution","perception","intelligence"];
const decimal=(v)=>typeof v==="string"&&v.length<=20&&/^(0|[1-9][0-9]*)$/.test(v)&&BigInt(v)<=18446744073709551615n;
const assert=(ok,message)=>{if(!ok)throw new Error(message)};
const score=v=>Number.isInteger(v)&&v>=0&&v<=100;
export function validate(data){
 assert(data&&typeof data==="object"&&data.schema_version===1&&data.is_test===true&&["fixture","trial_snapshot","research_snapshot"].includes(data.sync_status),"Only version 1 test fixtures supported");
 assert(typeof data.world_id==="string"&&/^[0-9a-f]{8}-[0-9a-f]{4}-[0-9a-f]{4}-[0-9a-f]{4}-[0-9a-f]{12}$/i.test(data.world_id),"Invalid world identity");
 assert(decimal(data.tick)&&decimal(data.ticks_per_year)&&BigInt(data.ticks_per_year)>0n,"Invalid calendar");
 assert(Array.isArray(data.people)&&data.people.length<=16386&&Array.isArray(data.events)&&data.events.length<=33000,"Invalid snapshot");
 const people=new Map(),events=new Map(),byPerson=new Map(),technologies=new Set();
 for(const p of data.people){
  assert(decimal(p.citizen_id)&&BigInt(p.citizen_id)>0n&&!people.has(p.citizen_id),"Duplicate or invalid Pixel ID");
  assert(typeof p.name==="string"&&p.name.length<=120&&p.name.trim()&&typeof p.alive==="boolean"&&typeof p.founder_flag==="boolean","Invalid identity");
  assert(decimal(p.birth_tick)&&decimal(p.observed_tick)&&BigInt(p.birth_tick)<=BigInt(p.observed_tick)&&BigInt(p.observed_tick)<=BigInt(data.tick),"Invalid lifetime");
  assert(p.alive?!("death_tick" in p):decimal(p.death_tick)&&p.death_tick===p.observed_tick&&typeof p.death_cause==="string"&&p.death_cause.length>0&&p.death_cause.length<=120,"Invalid death record");
  assert(!p.founder_flag||p.alive,"Founder cannot die");
  assert(attributes.every(k=>p.attributes?.[k]===null||(score(p.attributes?.[k]?.birth_score)&&score(p.attributes?.[k]?.effective_score))),"Invalid attributes");
  assert(Array.isArray(p.parents)&&p.parents.length<=2&&p.parents.every(decimal),"Invalid parents");
  assert(p.current_condition===null||["health","hunger","thirst","fatigue"].every(k=>score(p.current_condition?.[k])),"Invalid condition");
  assert(new Set(p.parents).size===p.parents.length,"Duplicate parent");
  people.set(p.citizen_id,p);byPerson.set(p.citizen_id,[]);
 }
 for(const e of data.events){
  assert(decimal(e.event_id)&&!events.has(e.event_id)&&decimal(e.tick)&&BigInt(e.tick)<=BigInt(data.tick),"Invalid event identity or date");
  assert(typeof e.title==="string"&&e.title.length<=512&&Array.isArray(e.subject_ids)&&e.subject_ids.every(id=>people.has(id)),"Unknown event participant");
  assert(e.subject_ids.length>0&&new Set(e.subject_ids).size===e.subject_ids.length,"Invalid event subjects");
  if(e.type==="discovery"){
   assert(typeof e.technology_id==="string"&&e.technology_id.length>0&&!technologies.has(e.technology_id),"Duplicate or missing first discovery identity");
   technologies.add(e.technology_id);
  }
  for(const id of e.subject_ids){
   const p=people.get(id);
   assert(BigInt(e.tick)>=BigInt(p.birth_tick)&&BigInt(e.tick)<=BigInt(p.observed_tick),"Event outside lifetime");
  }
  events.set(e.event_id,e);
  for(const id of e.subject_ids)byPerson.get(id).push(e);
 }
 for(const p of people.values()){
  assert(p.parents.every(id=>people.has(id)&&BigInt(id)<BigInt(p.citizen_id)&&BigInt(people.get(id).birth_tick)<BigInt(p.birth_tick)),"Invalid ancestry");
  for(const [key,type] of [["accomplishments","achievement"],["technology_finds","discovery"]]){
   const refs=p[key];
   assert(refs===null||(Array.isArray(refs)&&new Set(refs).size===refs.length&&refs.every(id=>events.get(id)?.type===type&&events.get(id).subject_ids.includes(p.citizen_id))),"Invalid achievement attribution");
  }
 }
 return {data,people,events,byPerson};
}
export function ageTicks(p){return BigInt(p.observed_tick)-BigInt(p.birth_tick)}
export function years(ticks,data){return (BigInt(ticks)/BigInt(data.ticks_per_year)).toString()}
export function profileRoute(data,p){return "#pixel/"+data.world_id+"/"+p.citizen_id}
export function directory(model,alive,query="",sort="name"){
 const q=query.trim().toLowerCase();
 const list=[...model.people.values()].filter(p=>p.alive===alive&&(!q||[p.name,p.citizen_id,p.primary_purpose,p.activity].some(v=>String(v??"").toLowerCase().includes(q))));
 if(sort==="recent"){const key=alive?"birth_tick":"death_tick";return list.sort((a,b)=>BigInt(a[key])>BigInt(b[key])?-1:BigInt(a[key])<BigInt(b[key])?1:BigInt(a.citizen_id)>BigInt(b.citizen_id)?-1:1)}
 return list.sort((a,b)=>sort==="age"?(ageTicks(b)>ageTicks(a)?1:ageTicks(b)<ageTicks(a)?-1:a.name.localeCompare(b.name)):sort==="discoveries"?((b.technology_finds?.length??-1)-(a.technology_finds?.length??-1)||a.name.localeCompare(b.name)):a.name.localeCompare(b.name));
}
export function pageOf(items,requested=1,size=24){
 if(!Number.isInteger(size)||size<1)throw new Error("Invalid page size");
 const pages=Math.max(1,Math.ceil(items.length/size));
 const page=Math.min(pages,Math.max(1,Number.isInteger(requested)?requested:1));
 const start=(page-1)*size;
 return {page,pages,total:items.length,items:items.slice(start,start+size)};
}
export function lifeEvents(model,p){
 return [...(model.byPerson.get(p.citizen_id)??[])].sort((a,b)=>BigInt(a.tick)<BigInt(b.tick)?-1:BigInt(a.tick)>BigInt(b.tick)?1:BigInt(a.event_id)<BigInt(b.event_id)?-1:BigInt(a.event_id)>BigInt(b.event_id)?1:0);
}
export function hall(model){
 const mortals=[...model.people.values()].filter(p=>!p.founder_flag);
 const completeDiscoveryHistory=model.data.history_complete===true&&mortals.every(p=>p.technology_finds!==null);
 const rank=(pool,measure)=>{
  if(!pool.length)return [];
  let max=measure(pool[0]);for(const p of pool)if(measure(p)>max)max=measure(p);
  return pool.filter(p=>measure(p)===max);
 };
 return [
  {title:"Longest completed life",unit:"years",winners:rank(mortals.filter(p=>!p.alive),ageTicks),value:p=>years(ageTicks(p),model.data)},
  {title:"Oldest living mortal",unit:"years",winners:rank(mortals.filter(p=>p.alive),ageTicks),value:p=>years(ageTicks(p),model.data)},
  {title:"Most first discoveries",unit:"discoveries",winners:rank(mortals.filter(p=>completeDiscoveryHistory&&p.technology_finds?.length>0),p=>new Set(p.technology_finds.map(id=>model.events.get(id).technology_id)).size),value:p=>new Set(p.technology_finds.map(id=>model.events.get(id).technology_id)).size}
 ];
}
