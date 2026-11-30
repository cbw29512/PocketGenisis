// Observed death records only. No invented causes or estimated life expectancy.
import {ageTicks} from "./model.mjs";
import {el,link} from "./cards.mjs";
const bandNames=["Under 1","1–4","5–14","15–39","40–64","65–79","80+"];
const band=age=>age<1n?0:age<5n?1:age<15n?2:age<40n?3:age<65n?4:age<80n?5:6;
export function mortalitySummary(model){
 const calendar=BigInt(model.data.ticks_per_year);
 const counts=new Map(),ages=bandNames.map(label=>({label,count:0}));
 let total=0,earlyOldAge=0,completedTicks=0n;
 for(const p of model.people.values()){
  if(p.alive||p.founder_flag)continue;
  const elapsed=ageTicks(p),age=elapsed/calendar;
  const cause=p.death_cause;
  counts.set(cause,(counts.get(cause)??0)+1);
  ages[band(age)].count++;total++;completedTicks+=elapsed;
  if(cause==="Old age"&&age<80n)earlyOldAge++;
 }
 return {total,earlyOldAge,ages,causes:[...counts].sort((a,b)=>b[1]-a[1]||a[0].localeCompare(b[0])),
  meanCompletedAge:total?Number(completedTicks)/total/Number(calendar):null};
}
function chart(title,rows,total){
 const section=el("section",null,"record");
 section.append(el("h2",title));
 if(!total){section.append(el("p","No deaths recorded yet."));return section}
 for(const [label,count] of rows){
  const row=el("div",null,"mortality-row"),meter=el("progress");
  meter.max=total;meter.value=count;meter.setAttribute("aria-label",label);
  row.append(el("span",label),meter,el("strong",count.toLocaleString()+" · "+(100*count/total).toFixed(1)+"%"));
  section.append(row);
 }
 return section;
}
export function mortalityView(main,model){
 const s=mortalitySummary(model);
 main.append(el("h1","Life and loss"),el("p","Explore how long Pixels lived and the recorded reasons their lives ended.","intro"));
 const m=el("div",null,"metrics");
 for(const [label,value] of [["Recorded deaths",s.total.toLocaleString()],["Mean recorded age at death",s.meanCompletedAge===null?"Not available":s.meanCompletedAge.toFixed(1)+" years"],["Historical old-age deaths before 80",s.earlyOldAge.toLocaleString()]]){
  const cell=el("div");cell.append(el("strong",value),el("span",label));m.append(cell);
 }
 main.append(m,chart("Recorded causes of death",s.causes,s.total),chart("Age at death",s.ages.map(a=>[a.label,a.count]),s.total));
 if(s.earlyOldAge)main.append(el("p","Earlier world rules permitted age-related deaths from age 40. Those original records are preserved; a specific disease or injury cannot be inferred retrospectively.","muted"));
 main.append(el("p","Counts describe recorded deaths in this observation. Fatal delivery records may include outcomes without confirmed live birth. The mean age at death is not life expectancy; living Pixels are not included. Missing causes are not evidence of zero risk.","muted"),link("Read the memorials →","#deceased","card-link"));
}
