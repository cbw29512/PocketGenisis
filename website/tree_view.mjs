import {el,link} from "./cards.mjs";
import {pageOf,profileRoute,years,ageTicks} from "./model.mjs";
import {buildLineage,familyRoute} from "./lineage.mjs";

function tile(model,index,p){
 const node=el("article",null,"pixel-card"+(p.alive?"":" memorial"));
 node.append(el("p",p.founder_flag?"IMMORTAL FOUNDER":p.alive?"LIVING":"DECEASED","eyebrow"),
  link(p.name+" #"+p.citizen_id,familyRoute(model.data,p),"lineage-name"),
  el("p","Generation "+(index.depth.get(p.citizen_id)??"unknown")+" · "+(p.alive?"Age ":"Age at death ")+years(ageTicks(p),model.data)+" years","muted"),
  link("Life story →",profileRoute(model.data,p),"family-link"));
 return node;
}
function paged(container,items,make){
 let current=1;
 const grid=el("div",null,"grid"),pager=el("div",null,"pager");
 const back=el("button","Previous"),next=el("button","Next"),label=el("span");
 back.type=next.type="button";
 function update(){
  const page=pageOf(items,current,12);current=page.page;
  grid.replaceChildren(...page.items.map(make));
  if(!items.length)grid.append(el("p","None recorded in this snapshot.","muted"));
  label.textContent="Page "+page.page+" of "+page.pages;
  back.disabled=current===1;next.disabled=current===page.pages;pager.hidden=page.pages===1;
 }
 back.addEventListener("click",()=>{--current;update()});
 next.addEventListener("click",()=>{++current;update()});
 pager.append(back,label,next);container.append(grid,pager);update();
}
export function treeView(main,model,focusId=null){
 try{
  const index=buildLineage(model),make=p=>tile(model,index,p);
  main.append(el("h1","Tree of Life"),el("p","Explore recorded ancestors and descendants. Every family connection leads to the same permanent Pixel identity.","intro"));
  if(!model.data.history_complete&&!model.data.identity_history_complete)main.append(el("p","Family records may be incomplete. Missing relatives are not evidence of extinction.","muted"));
  if(focusId){
   const focus=model.people.get(focusId);
   main.append(link("All family records →","#tree","family-link"));
   if(!focus){main.append(el("p","Family record unavailable."));return}
   main.append(el("h2","Parents"));
   paged(main,focus.parents.map(id=>model.people.get(id)),make);
   main.append(el("h2","Selected Pixel"),make(focus),el("h2","Children"));
   paged(main,index.children.get(focusId)??[],make);
   return;
  }
  main.append(el("h2","The founders"));
  paged(main,index.people.filter(p=>p.founder_flag),make);
  main.append(el("h2","Search recorded generations"));
  const controls=el("div",null,"controls"),search=el("input"),results=el("section");
  search.type="search";search.placeholder="Search name, ID or generation";search.setAttribute("aria-label","Search family records");
  controls.append(search);main.append(controls,results);
  function update(){
   const q=search.value.trim().toLowerCase();
   const people=index.people.filter(p=>!p.founder_flag&&(!q||[p.name.toLowerCase(),p.citizen_id,"generation "+(index.depth.get(p.citizen_id)??"unknown")].some(v=>v.includes(q))));
   results.replaceChildren(el("p",people.length+" recorded descendants","muted"));
   paged(results,people,make);
  }
  search.addEventListener("input",update);update();
 }catch(error){console.error("Family view failed",error);main.replaceChildren(el("h1","Family records unavailable"))}
}
