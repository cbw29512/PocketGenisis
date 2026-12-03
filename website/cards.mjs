import {familyRoute} from "./lineage.mjs";
import {personalHonors} from "./awards.mjs";
import {attributes,ageTicks,years,profileRoute,lifeEvents} from "./model.mjs";
export function el(tag,text,cls){
 const node=document.createElement(tag);
 if(text!==undefined&&text!==null)node.textContent=String(text);
 if(cls)node.className=cls;
 return node;
}
export function link(text,href,cls){const a=el("a",text,cls);a.href=href;return a}
export function eventList(model,ids){
 const list=el("ul",null,"events");
 if(ids===null)return el("p","History unavailable","muted");
 if(!ids.length)return el("p","None recorded","muted");
 for(const id of ids){const e=model.events.get(id);list.append(el("li",e.title+" · Year "+years(e.tick,model.data)))}
 return list;
}
export function pixelCard(model,p,detail=false){
 const card=el("article",null,"pixel-card"+(p.alive?"":" memorial"));
 const head=el("div",null,"pixel-head");
 const avatar=el("div",p.alive?"▦":"☠","avatar");avatar.setAttribute("aria-hidden","true");
 const identity=el("div");identity.append(el("h2",p.name+" #"+p.citizen_id),el("p",p.primary_purpose??"Purpose unknown","muted"));
 head.append(avatar,identity,el("span",p.founder_flag?"Immortal":p.alive?"Living":"Deceased","status"));
 card.append(head);
 card.append(el("p",(p.alive?"Age ":"Age at death ")+years(ageTicks(p),model.data)+" years","age"));
 card.append(el("p",p.alive?(p.activity??"Activity unavailable"):"Cause: "+p.death_cause,"activity"));
 if(p.alive&&p.current_condition)card.append(el("p",(p.alive?"Health: ":"Final recorded health: ")+p.current_condition.health+"/100","muted"));
 const stats=el("div",null,"stats");stats.append(el("p",p.alive?"ATTRIBUTE · BIRTH / CURRENT":"ATTRIBUTE · BIRTH / FINAL","eyebrow"));
 for(const key of attributes){
  const a=p.attributes[key],row=el("div",null,"stat");
  row.append(el("span",key));
  if(a){const meter=el("progress");meter.max=100;meter.value=a.effective_score;meter.setAttribute("aria-label",key+" effective score");row.append(meter,el("span",a.birth_score+" / "+a.effective_score))}
  else row.append(el("span","Unavailable","muted"));
  stats.append(row);
 }
 if(detail&&p.personality){const traits=el("div",null,"stats");traits.append(el("h3","Recorded personality"));for(const [key,value] of Object.entries(p.personality)){const line=el("div",null,"stat");line.append(el("span",key.replaceAll("_"," ")),el("span",value+"/100"));traits.append(line)}card.append(traits)}
 card.append(stats);
 if(!p.alive&&p.death_cause==="Old age"&&ageTicks(p)<80n*BigInt(model.data.ticks_per_year)&&detail)card.append(el("p","Recorded under earlier age-related mortality rules. No specific underlying disease was recorded.","muted"));
 if(detail&& !p.alive&&p.current_condition)card.append(el("p","Recorded condition score before death: "+p.current_condition.health+"/100. This score does not measure every fatal condition.","muted"));
 if(p.accomplishments!==null||detail)card.append(el("h3","Accomplishments"),p.accomplishments===null?el("p","Individual contribution history is not yet complete.","muted"):eventList(model,p.accomplishments));
 if(p.technology_finds?.length||detail)card.append(el("h3","Technology finds"),eventList(model,p.technology_finds));
 if(!detail){
  const view=link("View life story →",profileRoute(model.data,p),"card-link");
  view.setAttribute("aria-label","View life story of "+p.name+" #"+p.citizen_id);
  card.append(view);
 }
 else {
  card.append(el("h3","Honors and awards"));
  const honors=personalHonors(model,p);
  if(model.data.history_complete!==true)card.append(el("p","Annual honors unavailable until the historical journal is complete.","muted"));
  else if(!honors.length)card.append(el("p","No annual honors recorded.","muted"));
  else {
   const trophies=el("div",null,"personal-honors");
   trophies.append(el("p",honors.length+" Pixel of the Year honor"+(honors.length===1?"":"s"),"honor-total"));
   for(const honor of honors){
    const exhibit=el("details",null,"personal-honor");
    exhibit.append(el("summary","✦ "+honor.title+" · World year "+honor.year));
    exhibit.append(el("p",honor.value,"muted"),eventList(model,honor.event_ids));trophies.append(exhibit);
   }
   card.append(trophies);
  }
  card.append(link("Explore the Hall of Fame →","#hall","family-link"));
  card.append(el("h3","Life timeline"));
  const timeline=lifeEvents(model,p);
  if(!model.data.history_complete)card.append(el("p","History may be incomplete","muted"));
  card.append(eventList(model,timeline.map(e=>e.event_id)));
  card.append(el("h3","Family"),link("Explore family tree →",familyRoute(model.data,p),"family-link"));
  if(!p.parents.length)card.append(el("p","No parents recorded","muted"));
  for(const id of p.parents){const parent=model.people.get(id);card.append(link(parent.name+" #"+id,profileRoute(model.data,parent),"family-link"))}
  const children=[...model.people.values()].filter(c=>c.parents.includes(p.citizen_id));
  card.append(el("h3","Children"));
  if(!children.length)card.append(el("p","None recorded","muted"));
  for(const child of children)card.append(link(child.name+" #"+child.citizen_id,profileRoute(model.data,child),"family-link"));
 }
 return card;
}
