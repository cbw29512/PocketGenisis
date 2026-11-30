import {followAnnual} from "./public_follow.mjs";
import {awardsSection} from "./award_cards.mjs";
import {createFollower} from "./follow.mjs";
import {fixture} from "./data.mjs";
import {validate,directory,years,profileRoute,pageOf} from "./model.mjs";
import {el,link,pixelCard} from "./cards.mjs";
const main=document.getElementById("main");
const publicMode=document.body.hasAttribute("data-public-observatory");
let model;
const directoryState={true:{query:"",sort:"name",page:1},false:{query:"",sort:"name",page:1}};
function heading(title,subtitle){main.append(el("h1",title),el("p",subtitle,"intro"))}
function home(){
 const hero=el("section",null,"hero");
 hero.append(el("p","A LIVING DIGITAL CIVILIZATION","eyebrow"),el("h1","A little world. Endless stories."),el("p","Every Pixel should have a story worth following, and no Pixel's history should disappear when they die.","mission"),link("Meet the Pixels →","#alive","cta"));
 main.append(hero,awardsSection(model));
 const metrics=el("section",null,"metrics");
 for(const [label,value] of [["World year",years(model.data.tick,model.data)],["Living",directory(model,true).length],["Remembered",directory(model,false).length],["First discoveries",new Set(model.data.events.filter(e=>e.type==="discovery").map(e=>e.technology_id)).size]]){
  const m=el("div");m.append(el("strong",value),el("span",label));metrics.append(m);
 }
 main.append(metrics,el("h2","Our mission"),el("p","PocketGenesis is an autonomous miniature civilization where every life matters. Pixels grow, learn, build, discover, raise families and face an unpredictable world. We create the laws; the inhabitants create their history."),el("p","No scripted heroes. No predetermined winners. Every advancement is earned. Every generation builds upon the successes and failures of those before it."));
 const nav=el("div",null,"grid");
 for(const [title,desc,url] of [["Alive & Thrive","Meet the living civilization.","#alive"],["In Memoriam","Remember those who came before.","#deceased"],["Hall of Fame","Celebrate extraordinary lives.","#hall"],["World Chronicle","Discover how history unfolds.","#chronicle"]]){
  const c=el("section",null,"pixel-card");c.append(el("h2",title),el("p",desc),link("Explore →",url,"card-link"));nav.append(c);
 }main.append(nav);
}
function listing(alive){
 heading(alive?"Alive & Thrive":"In Memoriam",alive?"Meet the Pixels and see what they are doing.":"Their lives ended. Their contributions remain.");
 const controls=el("div",null,"controls"),search=el("input"),sort=el("select"),grid=el("div",null,"grid"),status=el("p",null,"muted");
 search.type="search";search.placeholder="Search name, ID or purpose";search.setAttribute("aria-label","Search Pixels");
 sort.setAttribute("aria-label","Sort Pixels");for(const [v,label] of [["name","Name"],["age","Oldest first"],["discoveries","Most discoveries"]]){const option=el("option",label);option.value=v;sort.append(option)}
 const pager=el("div",null,"pager"),prev=el("button","Previous"),next=el("button","Next"),pageLabel=el("span");
 prev.type=next.type="button";status.setAttribute("aria-live","polite");
 pager.append(prev,pageLabel,next);controls.append(search,sort);main.append(controls,status,grid,pager);
 const state=directoryState[alive];search.value=state.query;sort.value=state.sort;
 let requested=state.page;
 function update(){
  const list=directory(model,alive,search.value,sort.value);
  const page=pageOf(list,requested);requested=page.page;
  Object.assign(state,{query:search.value,sort:sort.value,page:requested});
  status.textContent=list.length+" Pixels";grid.replaceChildren(...page.items.map(p=>pixelCard(model,p)));
  pageLabel.textContent="Page "+page.page+" of "+page.pages;
  prev.disabled=page.page===1;next.disabled=page.page===page.pages;pager.hidden=page.pages===1;
  if(!list.length)grid.append(el("p","No matching Pixels."));
 }
 const reset=()=>{requested=1;update()};
 search.addEventListener("input",reset);sort.addEventListener("change",reset);
 prev.addEventListener("click",()=>{--requested;update()});next.addEventListener("click",()=>{++requested;update()});update();
}
function fame(){
 heading("Hall of Fame","Records earned by mortal Pixels, never by immortal founders.");
 main.append(awardsSection(model,true));
 main.append(el("p","Additional records will appear only when the simulation provides verified achievement events.","muted"));
}
function chronicle(){
 heading("World Chronicle","The recorded events that shape this civilization.");
 const events=[...model.data.events].sort((a,b)=>BigInt(a.tick)>BigInt(b.tick)?-1:BigInt(a.tick)<BigInt(b.tick)?1:0);
 for(const e of events){
  const section=el("article",null,"record");section.append(el("p","YEAR "+years(e.tick,model.data)+" · "+e.type.toUpperCase(),"eyebrow"),el("h2",e.title));
  for(const id of e.subject_ids){const p=model.people.get(id);section.append(link(p.name+" #"+id,profileRoute(model.data,p),"family-link"))}
  main.append(section);
 }
}
function render(){
 try{
  main.replaceChildren();
  if(!model){heading("A little world. Endless stories.","Awaiting the first published annual civilization report.");return}
  const route=location.hash.slice(1)||"home";
  for(const a of document.querySelectorAll("nav a")){if(a.hash==="#"+route)a.setAttribute("aria-current","page");else a.removeAttribute("aria-current")}
  if(route==="home"||route==="main")home();
  else if(route==="alive")listing(true);
  else if(route==="deceased")listing(false);
  else if(route==="hall")fame();
  else if(route==="chronicle")chronicle();
  else if(route.startsWith("pixel/")){
   const [,world,id,...extra]=route.split("/");const p=world===model.data.world_id&&!extra.length?model.people.get(id):null;
   if(!p){heading("Pixel unavailable","This profile is not present in the current snapshot.");return}
   heading("Life story",p.name+" · Permanent identity");
   main.append(pixelCard(model,p,true));
  }else heading("Page not found","Choose a page from the navigation.");
 }catch(error){console.error("Unable to render observatory",error);main.replaceChildren(el("h1","Observatory unavailable"),el("p","The snapshot could not be displayed."))}
}
function setSnapshot(data){
 const candidate=validate(data);
 model=candidate;
 document.querySelector(".test-banner").textContent=data.sync_status==="fixture"?"TEST CIVILIZATION · Illustrative fixture · Not connected to a live world":"TEST CIVILIZATION · Captured RAM trial · Tick "+data.tick+" · Offline snapshot, not live";
 render();
}
const importStatus=document.getElementById("import-status");
const trialFile=document.getElementById("trial-file");
let importGeneration=0;
const followButton=document.getElementById("follow-trial");
const follower=createFollower({apply:setSnapshot,status:message=>{importStatus.textContent=message}});
function stopFollow(){follower.stop();followButton.setAttribute("aria-pressed","false");followButton.textContent="Follow local test world"}
followButton.addEventListener("click",()=>{
 ++importGeneration;
 if(followButton.getAttribute("aria-pressed")==="true"){stopFollow();importStatus.textContent="Following stopped; last snapshot retained";return}
 followButton.setAttribute("aria-pressed","true");followButton.textContent="Stop following";follower.start();
});
trialFile.addEventListener("change",async()=>{
 stopFollow();const generation=++importGeneration;
 try{
  const file=trialFile.files[0];if(!file)return;
  if(file.size>2000000)throw new Error("Snapshot exceeds preview limit");
  const data=JSON.parse(await file.text());
  if(generation!==importGeneration)return;
  if(data.sync_status!=="trial_snapshot")throw new Error("Expected captured trial snapshot");
  setSnapshot(data);importStatus.textContent="Loaded offline test data";
 }catch(error){if(generation!==importGeneration)return;console.error("Trial import rejected",error);importStatus.textContent="Rejected snapshot; previous view retained";}
});
document.getElementById("fixture-reset").addEventListener("click",()=>{stopFollow();++importGeneration;trialFile.value="";setSnapshot(fixture);importStatus.textContent="Sample world restored"});
try{if(publicMode){
 document.querySelector(".wrap.controls").hidden=true;
 document.querySelector(".wrap.controls").style.display="none";
 document.querySelector(".foot small").textContent="Public test observatory · Annual reports";
 document.querySelector(".test-banner").textContent="TEST CIVILIZATION · Awaiting first annual report";
 render();followAnnual({apply:setSnapshot,status:message=>{document.querySelector(".test-banner").textContent=message}}).start();
}else setSnapshot(fixture);document.querySelector(".skip").addEventListener("click",event=>{event.preventDefault();main.focus()});window.addEventListener("hashchange",()=>{render();main.focus()});render()}
catch(error){console.error("Snapshot validation failed",error);main.replaceChildren(el("h1","Snapshot rejected"),el("p","No unverified data will be displayed."))}
