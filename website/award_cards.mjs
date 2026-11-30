import {el,link} from "./cards.mjs";
import {ageTicks,years,profileRoute} from "./model.mjs";
import {annualAward,awardShowcase} from "./awards.mjs";

function awardCard(model,award,featured=false){
 const card=el("article",null,"award-card"+(featured?" award-featured":""));
 card.append(el("p",featured?"✦  ANNUAL HONOR":"✦  CIVILIZATION RECORD","award-kicker"),
  el("h3",award.title));
 if(featured&&award.year!==null)card.append(el("p","World year "+award.year,"award-year"));
 if(!award.winners.length)card.append(el("p",award.note,"award-empty"));
 for(const {pixel:p,value} of award.winners){
  const winner=el("div",null,"award-winner");
  winner.append(el("div","♜","award-medal"));
  winner.firstChild.setAttribute("aria-hidden","true");
  const details=el("div",null,"award-person");
  details.append(link(p.name+" #"+p.citizen_id,profileRoute(model.data,p),"award-name"),
   el("p",value,"award-value"),
   el("p",(p.alive?"Age ":"Age at death ")+years(ageTicks(p),model.data)+" · "+(p.primary_purpose??"Purpose unknown"),"award-meta"));
  if(!p.alive)details.append(el("p","In memoriam","award-meta"));
  winner.append(details);card.append(winner);
 }
 if(award.winners.length>1)card.append(el("p","Shared honor","award-meta"));
 card.append(el("p",award.scope,"award-scope"));
 return card;
}

export function awardsSection(model,full=false){
 const section=el("section",null,"awards-section");
 section.setAttribute("aria-label","PocketGenesis Awards");
 section.append(el("p","THE CIVILIZATION HONORS","eyebrow"),
  el("h2","PocketGenesis Awards"),
  el("p","Celebrating the lives, discoveries and legacies that shape the world.","awards-intro"));
 const grid=el("div",null,"awards-grid");
 grid.append(awardCard(model,annualAward(model),true));
 const records=awardShowcase(model);
 for(const award of full?records:records.slice(0,5))grid.append(awardCard(model,award));
 section.append(grid);
 if(!full)section.append(link("Explore all civilization honors →","#hall","awards-more"));
 else {
  section.append(el("h2","Past annual honors"));
  if(model.data.history_complete!==true){
   section.append(el("p","Annual award history requires a complete event journal.","award-scope"));
  }else {
   const calendar=BigInt(model.data.ticks_per_year),current=BigInt(model.data.tick)/calendar;
   const candidates=[...new Set([...model.events.values()]
    .filter(e=>["achievement","discovery"].includes(e.type))
    .map(e=>String(BigInt(e.tick)/calendar)))]
    .filter(y=>BigInt(y)<current-1n).sort((a,b)=>BigInt(a)>BigInt(b)?-1:1);
   const archive=el("div",null,"awards-grid");
   for(const year of candidates.slice(0,24)){
    const award=annualAward(model,year);
    if(award.winners.length)archive.append(awardCard(model,award,true));
   }
   if(!archive.childElementCount)section.append(el("p","No earlier qualifying annual honors.","award-scope"));
   else section.append(archive);
   if(candidates.length>24)section.append(el("p","Showing up to 24 earlier qualifying event years; full archive paging is pending.","award-scope"));
  }
 }
 return section;
}
