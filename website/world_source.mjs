// Source selection is fixed for a page load. Hash navigation retains the
// query string, so profiles and lineage never cross world boundaries.
import {followAnnual} from "./public_follow.mjs";
import {followResearch} from "./research_follow.mjs";
import {startTicker} from "./ticker.mjs";
import {el,link} from "./cards.mjs";

export function sourceMode(search){
 return new URLSearchParams(search).get("world")==="elecrow"?"elecrow":"research";
}
export function deviceMetrics(data){
 if(data.sync_status!=="trial_snapshot")throw Error("Expected Elecrow observation");
 const calendar=BigInt(data.ticks_per_year),bands=[0,0,0,0,0];
 let living=0,dead=0,founders=0;
 for(const p of data.people){
  if(!p.alive){dead++;continue}
  living++;
  if(p.founder_flag){founders++;continue}
  const age=(BigInt(data.tick)-BigInt(p.birth_tick))/calendar;
  bands[age<2n?0:age<12n?1:age<18n?2:age<55n?3:4]++;
 }
 return [["Observed year",(Number(data.tick)/Number(calendar)).toFixed(2)],
  ["Recorded living",living],["Recorded deceased",dead],["Recorded founders",founders],
  ...["Infants","Children","Adolescents","Adults","Elders"].map((label,i)=>[label,bands[i]])];
}
export function mountWorldSource({apply,status,root,mode}){
 const selector=el("div",null,"wrap controls");
 selector.setAttribute("aria-label","Select observed civilization");
 for(const [id,label] of [["research","NucBox research world"],["elecrow","Physical Elecrow world"]]){
  const a=link(label,id==="elecrow"?"?world=elecrow#home":"?world=research#home","card-link");
  if(id===mode)a.setAttribute("aria-current","page");
  selector.append(a);
 }
 root.before(selector);root.hidden=false;
 if(mode==="research"){startTicker(root);followResearch({apply,status}).start();return}
 const metrics=root.querySelector("[data-ticker-metrics]");
 const tickerStatus=root.querySelector("[data-ticker-status]");
 root.setAttribute("aria-label","Physical Elecrow observation statistics");
 tickerStatus.textContent="Awaiting first verified physical-device report";
 followAnnual({interval:120000,apply:data=>{
  if(data.sync_status!=="trial_snapshot")throw Error("Wrong world source");
  apply(data);
  metrics.replaceChildren(...deviceMetrics(data).map(([label,value])=>{
   const cell=el("div");cell.append(el("span",label),el("strong",value));return cell;
  }));
 },status:message=>{
  const text="Physical Elecrow · "+message;
  tickerStatus.textContent=text;status(text);
 }}).start();
}
