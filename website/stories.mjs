import {ageTicks,profileRoute} from "./model.mjs";
import {el,link} from "./cards.mjs";

export function ageLabel(ticks,data){
 const months=BigInt(ticks)*12n/BigInt(data.ticks_per_year);
 if(months===0n)return "Less than a month";
 if(months<12n)return months+" month"+(months===1n?"":"s");
 const years=months/12n;
 return years+" year"+(years===1n?"":"s");
}
export function storySelections(model){
 const people=[...model.people.values()].filter(p=>!p.founder_flag);
 const recent=(a,b,key)=>BigInt(a[key])>BigInt(b[key])?-1:BigInt(a[key])<BigInt(b[key])?1:BigInt(a.citizen_id)>BigInt(b.citizen_id)?-1:1;
 const living=people.filter(p=>p.alive);
 const dead=people.filter(p=>!p.alive);
 return {newest:living.sort((a,b)=>recent(a,b,"birth_tick")).slice(0,3),
  remembered:dead.sort((a,b)=>recent(a,b,"death_tick")).slice(0,3),
  oldest:[...living].sort((a,b)=>recent(b,a,"birth_tick"))[0]??null};
}
export function stories(model){
 const section=el("section",null,"project-guide");
 const {newest,remembered,oldest}=storySelections(model);
 section.append(el("p","THE LATEST CHAPTER","eyebrow"),el("h2","Lives unfolding"),
  el("p","Every Pixel has a beginning, a family and a future shaped by this world. Choose someone to follow and return to see what happens next."));
 const grid=el("div",null,"grid");
 function feature(title,people,empty){
  const card=el("article",null,"pixel-card");card.append(el("h3",title));
  if(!people.length)card.append(el("p",empty,"muted"));
  for(const p of people){
   const row=el("div",null,"story-row");
   row.append(link(p.name+" #"+p.citizen_id,profileRoute(model.data,p),"story-name"),
    el("p",(p.alive?"Age: ":"Lived: ")+ageLabel(ageTicks(p),model.data)+(p.alive?"":" · "+p.death_cause),"muted"));
   if(p.parents.length)row.append(el("p","Family: "+p.parents.map(id=>model.people.get(id).name).join(" and "),"muted"));
   card.append(row);
  }
  grid.append(card);
 }
 feature("Welcome to the world",newest,"No living descendants recorded yet.");
 feature("A life to follow",oldest?[oldest]:[],"The first generation is still to come.");
 feature("Lives remembered",remembered,"No deaths recorded yet.");
 section.append(grid,el("p","These are recorded lives, not scripted stories. The founders are immortal and are not included in the selections.","muted"));
 return section;
}
