import {validateTicker,tickerMetrics} from "./ticker_model.mjs";
export function startTicker(root){
 const status=root.querySelector("[data-ticker-status]"),metrics=root.querySelector("[data-ticker-metrics]");
 const note=root.querySelector("[data-ticker-explanation]");
 if(note)note.textContent="Birth records include fatal deliveries. Age groups exclude the two immortal founders. Life stories may be updated at a slightly earlier observation.";
 let busy=false,last=null;
 function show(report){
  const s=validateTicker(report.snapshot);
  if(!Number.isFinite(Date.parse(report.published_at)))throw Error("Invalid publication time");
  if(last&&last.run_id===s.run_id&&last.seed===s.seed&&s.tick<last.tick)throw Error("Regressed clock");
  last=s;
  metrics.replaceChildren(...tickerMetrics(s).map(([label,value])=>{
   const cell=document.createElement("div"),name=document.createElement("span"),number=document.createElement("strong");
   name.textContent=label;number.textContent=typeof value==="number"?value.toLocaleString():value;
   cell.append(name,number);return cell;
  }));
  const state={sample:"Latest observation",complete:"Completed",capacity_stop:"Experiment paused at its current limit"}[s.status];
  const stale=s.status==="sample"&&Date.now()-Date.parse(report.published_at)>180000;
  status.textContent="Fast-forward world · Year "+(s.tick/s.ticks_per_year).toFixed(2)+" of "+(s.target_ticks/s.ticks_per_year).toFixed(0)+" · "+(100*s.tick/s.target_ticks).toFixed(1)+"% · "+state+" · Published "+new Date(report.published_at).toLocaleString()+(stale?" · No recent update":"");
 }
 async function refresh(){
  if(busy||document.hidden)return;
  busy=true;
  try{
   const response=await fetch("/api/ticker",{cache:"no-store",signal:AbortSignal.timeout(8000)});
   if(!response.ok)throw Error("Unavailable");
   const report=await response.json();
   if(report.status==="waiting"){status.textContent=last?"Feed awaiting data · Last snapshot retained":"Awaiting the first world report";return}
   if(report.status!=="published")throw Error("Invalid response");
   show(report);
  }catch(error){console.warn("Research ticker refresh failed",error);status.textContent=last?"Feed unavailable · Last snapshot retained":"World statistics temporarily unavailable"}
  finally{busy=false}
 }
 refresh();setInterval(refresh,30000);document.addEventListener("visibilitychange",refresh);
}
