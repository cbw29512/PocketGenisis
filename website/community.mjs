import {validate,years,pageOf,ageTicks} from "./model.mjs";
import {el} from "./cards.mjs";
const fileInput=document.getElementById("world-file");
const status=document.getElementById("world-status"),result=document.getElementById("world-result");
let generation=0;
fileInput.addEventListener("change",async()=>{
 const request=++generation;
 result.replaceChildren();
 try{
  const file=fileInput.files[0];
  if(!file){status.textContent="No community world selected.";return}
  if(file.size>2000000)throw Error("File exceeds 2 MB");
  const data=JSON.parse(await file.text());
  if(request!==generation)return;
  if(data.sync_status!=="trial_snapshot"||data.history_complete!==false)throw Error("Expected a captured test snapshot");
  const model=validate(data);
  const people=[...model.people.values()];
  if(people.length>128)throw Error("Snapshot exceeds current trial capacity");
  status.textContent="Unverified community snapshot · Test world · Local preview only";
  result.append(el("h2","World "+data.world_id),el("p","Observed year "+years(data.tick,data)+" · "+people.filter(p=>p.alive).length+" living · "+people.filter(p=>!p.alive).length+" deceased · "+data.events.length+" recorded events"));
  const list=el("div",null,"grid"),pager=el("div",null,"pager"),prev=el("button","Previous"),next=el("button","Next"),label=el("span");
  let current=1;
  function render(){
   const page=pageOf(people,current,12);current=page.page;
   list.replaceChildren(...page.items.map(p=>{
    const card=el("article",null,"pixel-card"+(p.alive?"":" memorial"));
    card.append(el("h3",p.name+" #"+p.citizen_id),el("p",(p.alive?"Age ":"Age at death ")+years(ageTicks(p),data)+" years"),el("p",p.alive?"Living":p.death_cause,"muted"));return card;
   }));
   prev.disabled=current===1;next.disabled=current===page.pages;label.textContent="Page "+current+" of "+page.pages;pager.hidden=page.pages===1;
  }
  prev.type=next.type="button";
  prev.addEventListener("click",()=>{--current;render()});next.addEventListener("click",()=>{++current;render()});
  pager.append(prev,label,next);result.append(list,pager);render();
 }catch(error){if(request!==generation)return;console.warn("Community snapshot rejected",error);result.replaceChildren();status.textContent="Snapshot rejected. Select a valid captured test-world JSON file."}
});
