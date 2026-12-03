import {el,link} from "./cards.mjs";
import {ageTicks,years,profileRoute,pageOf} from "./model.mjs";
import {annualAward,awardShowcase,annualArchive,decoratedPixels} from "./awards.mjs";

export function awardCard(model,award,featured=false){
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
  if(featured&&award.year!==null)details.append(el("p","Award-year contribution total","award-meta"));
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
  section.append(el("h2","The annual honors archive"),
   el("p","Explore the completed years of civilization history. These honors are derived from the recorded event journal.","awards-intro"));
  if(model.data.history_complete!==true){
   section.append(el("p","Annual award history requires a complete event journal.","award-scope"));
  }else{
   const archive=annualArchive(model),list=el("div",null,"awards-grid");
   const controls=el("div",null,"museum-controls"),search=el("input"),prev=el("button","Previous"),next=el("button","Next"),status=el("p",null,"award-meta");
   search.type="search";search.placeholder="Search year or Pixel name";search.setAttribute("aria-label","Search annual honors");
   prev.type=next.type="button";status.setAttribute("aria-live","polite");
   controls.append(search,prev,next);section.append(controls,status,list);
   let page=1;
   function update(){
    const q=search.value.trim().toLowerCase();
    const selected=archive.filter(a=>!q||a.year===q||a.winners.some(r=>(r.pixel.name+" #"+r.pixel.citizen_id).toLowerCase().includes(q)));
    const view=pageOf(selected,page,12);page=view.page;
    list.replaceChildren(...view.items.map(a=>awardCard(model,a,true)));
    if(!view.total)list.append(el("p","No matching annual honors.","award-empty"));
    status.textContent=view.total+" award years · Page "+page+" of "+view.pages;
    prev.disabled=page===1;next.disabled=page===view.pages;
   }
   search.addEventListener("input",()=>{page=1;update()});
   prev.addEventListener("click",()=>{--page;update()});
   next.addEventListener("click",()=>{++page;update()});update();
   section.append(el("h2","The most decorated Pixels"),
    el("p","Career totals for annual honors, including deceased honorees.","awards-intro"));
   const decorated=decoratedPixels(model);
   if(!decorated.length)section.append(el("p","No annual honors recorded yet.","award-empty"));
   else {
    const ranking=el("div",null,"museum-ranking");
    const top=decorated[0].count;
    for(const item of decorated.filter(r=>r.count===top)){
     const row=el("article",null,"award-card");
     row.append(el("p","✦  LIFETIME ANNUAL HONORS","award-kicker"),
      link(item.pixel.name+" #"+item.pixel.citizen_id,profileRoute(model.data,item.pixel),"award-name"),
      el("p",item.count+" annual honor"+(item.count===1?"":"s"),"award-value"),
      el("p",item.pixel.alive?"Living":"In memoriam","award-meta"));
     ranking.append(row);
    }
    section.append(ranking);
   }
  }
 }
 return section;
}
