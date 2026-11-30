// Shared contract for the independently identified research-world ticker.
export function validateTicker(value){
 if(!value||value.schema!==1||value.source!=="nucbox_research"||
  typeof value.run_id!=="string"||!/^[a-f0-9]{32}$/.test(value.run_id)||
  typeof value.revision!=="string"||!/^[a-f0-9]{40}$/.test(value.revision)||
  !["annual-senescence-lean","annual-senescence-expanded","annual-senescence"].includes(value.profile)||
  !["sample","complete","capacity_stop"].includes(value.status))throw Error("Invalid research source");
 const keys=["seed","tick","target_ticks","ticks_per_year","living","births","deaths","infants","children","adolescents","adults","elders","founders","pregnancies"];
 if(!keys.every(k=>Number.isSafeInteger(value[k])&&value[k]>=0))throw Error("Invalid counter");
 if(value.founders!==2||value.ticks_per_year!==43200||value.target_ticks<1||
  value.tick>value.target_ticks||value.living+value.deaths!==value.births+2||
  value.living!==value.founders+value.infants+value.children+value.adolescents+value.adults+value.elders||
  (value.status==="complete"&&value.tick!==value.target_ticks))throw Error("Inconsistent population ledger");
 // Return only explicitly approved public fields, never paths or private metadata.
 return {schema:1,source:value.source,run_id:value.run_id,revision:value.revision,
  profile:value.profile,status:value.status,...Object.fromEntries(keys.map(k=>[k,value[k]]))};
}
export function tickerMetrics(s){
 return [["Simulated years",(s.tick/s.ticks_per_year).toFixed(2)],
  ["Population",s.living],["Birth records",s.births],["Deaths",s.deaths],
  ["Infants",s.infants],["Children",s.children],["Adolescents",s.adolescents],
  ["Adults",s.adults],["Elders",s.elders],["Founders",s.founders],["Pregnancies",s.pregnancies]];
}
