import {mortalityView} from "./mortality_view.mjs";
import {stories} from "./stories.mjs";
import {mountWorldSource,sourceMode} from "./world_source.mjs";
import {treeView} from "./tree_view.mjs";

import {awardsSection} from "./award_cards.mjs";
import {createFollower} from "./follow.mjs";
import {fixture} from "./data.mjs";
import {validate,directory,years,profileRoute,pageOf} from "./model.mjs";
import {el,link,pixelCard} from "./cards.mjs";
const main=document.getElementById("main");
const publicMode=document.body.hasAttribute("data-public-observatory");
const mode=publicMode?sourceMode(location.search):"preview";
let model;
const directoryState={true:{query:"",sort:publicMode?"recent":"name",page:1},false:{query:"",sort:publicMode?"recent":"name",page:1}};
function heading(title,subtitle){main.append(el("h1",title),el("p",subtitle,"intro"))}
function home(){
 const hero=el("section",null,"hero");
 hero.append(el("p","AN EXPERIMENT IN DIGITAL LIFE","eyebrow"),el("h1","A little world. Endless stories."),
  el("p","Meet a tiny civilization living out its own history.","mission"),
  el("p","Meet the Pixels: digital people who grow up, form families, discover new things and eventually pass away. Their world keeps changing even when you are away. Come back to see how their lives unfold."),
  link("Meet the Pixels →","#alive","cta"));
 main.append(hero);
 if(model){
  if(publicMode)main.append(stories(model));
  if(!publicMode)main.append(awardsSection(model));
  else main.append(link("See remarkable lives in the Hall of Fame →","#hall","card-link"));
  const metrics=el("section",null,"metrics");
  for(const [label,value] of [["World year",years(model.data.tick,model.data)],["Living",directory(model,true).length],["Remembered",directory(model,false).length],["First discoveries",new Set(model.data.events.filter(e=>e.type==="discovery").map(e=>e.technology_id)).size]]){
   const m=el("div");m.append(el("strong",value),el("span",label));metrics.append(m);
  }
  if(!publicMode)main.append(metrics);
 }else{
  const waiting=el("section",null,"record");
  waiting.append(el("h2",mode==="elecrow"?"Awaiting tabletop world records":"The next chapter is on its way"),el("p",mode==="elecrow"?"This independent miniature world is preparing its first public report. Its families have their own history.":"The numbers above describe the world so far. Individual stories will appear when the next verified report arrives."));
  main.append(waiting);
 }
 explanation();
}
function explanation(){
 const about=el("section",null,"project-guide");
 about.append(el("p","THE EXPERIMENT","eyebrow"),el("h2","What is PocketGenesis?"),
  el("p","We are building a long-running, autonomous civilization simulator inspired by real-world survival and development. The world runs on a small physical computer, independently of this website. The site is a window into that experiment, not a game you control."),
  el("h2","How it works"));
 const steps=el("div",null,"grid");
 for(const [title,desc] of [
  ["01 · A world of its own","Pixels live under simulated rules for food, water, health, aging and reproduction. Their individual circumstances and abilities influence what happens."],
  ["02 · History unfolds","The simulation determines outcomes. We do not select winners, script discoveries or invent stories for the website. We are testing and refining the rules as the project develops."],
  ["03 · A year at a time","The world changes at its own pace. The numbers and individual stories update from recorded observations. No stories are invented."]]){
  const c=el("article",null,"pixel-card");c.append(el("h3",title),el("p",desc));steps.append(c);
 }
 about.append(steps,el("h2","Why we are building it"),el("p","Every Pixel should have a story worth following, and no Pixel's history should disappear when they die. Our goal is to preserve generations of lives, inventions and achievements, creating a digital civilization with a history worth exploring."),el("h2","Explore the observatory"));
 const nav=el("div",null,"grid");
 for(const [title,desc,url] of [
  ["Alive & Thrive","Meet living Pixels, their ages, attributes and recorded activities.","#alive"],
  ["In Memoriam","Remember Pixels who have died and explore their recorded lives.","#deceased"],
  ["Hall of Fame","Discover record holders and annual Pixel of the Year honors when enough verified history exists.","#hall"],
  ["Tree of Life","Explore family lines across generations, including those who have died.","#tree"],
  ["World Chronicle","Follow recorded discoveries and events across generations.","#chronicle"]]){
  const c=el("section",null,"pixel-card");c.append(el("h3",title),el("p",desc),link("Explore →",url,"card-link"));nav.append(c);
 }
 about.append(nav,el("p","Project status: experimental test world. Historical coverage and simulation mechanics are still being developed. Missing records remain unknown, and official annual awards require a complete event journal.","muted"));
 main.append(about);
}
function listing(alive){
 heading(alive?"Alive & Thrive":"In Memoriam",alive?"Meet the Pixels and see what they are doing.":"Their lives ended. Their contributions remain.");
 const controls=el("div",null,"controls"),search=el("input"),sort=el("select"),grid=el("div",null,"grid"),status=el("p",null,"muted");
 search.type="search";search.placeholder="Search name, ID or purpose";search.setAttribute("aria-label","Search Pixels");
 sort.setAttribute("aria-label","Sort Pixels");for(const [v,label] of [["recent",alive?"Newest arrivals":"Recently departed"],["name","Name"],["age","Oldest first"],["discoveries","Most discoveries"]]){const option=el("option",label);option.value=v;sort.append(option)}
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
 const list=el("section"),pager=el("div",null,"pager"),prev=el("button","Previous"),next=el("button","Next"),label=el("span");
 let current=1;prev.type=next.type="button";
 function update(){const page=pageOf(events,current,24);current=page.page;list.replaceChildren();
  for(const e of page.items){const section=el("article",null,"record");section.append(el("p","YEAR "+years(e.tick,model.data)+" · "+e.type.toUpperCase(),"eyebrow"),el("h2",e.title));
   for(const id of e.subject_ids){const p=model.people.get(id);section.append(link(p.name+" #"+id,profileRoute(model.data,p),"family-link"))}list.append(section)}
  label.textContent="Page "+page.page+" of "+page.pages+" · "+page.total+" events";prev.disabled=current===1;next.disabled=current===page.pages;pager.hidden=page.pages===1;}
 prev.addEventListener("click",()=>{--current;update()});next.addEventListener("click",()=>{++current;update()});pager.append(prev,label,next);main.append(list,pager);update();
}
function render(){
 try{
  main.replaceChildren();
  const route=location.hash.slice(1)||"home";
  for(const a of document.querySelectorAll("nav a")){if(a.hash==="#"+route)a.setAttribute("aria-current","page");else a.removeAttribute("aria-current")}
  if(route==="home"||route==="main")home();
  else if(route==="about"){explanation();}
  else if(!model){heading(mode==="elecrow"?"Awaiting tabletop world records":"Awaiting detailed research records","Individual records for this world are not available yet. Learn about the experiment on the home page.");main.append(link("About PocketGenesis","#about","card-link"));}
  else if(route==="alive")listing(true);
  else if(route==="deceased")listing(false);
  else if(route==="hall")fame();
  else if(route==="mortality")mortalityView(main,model);
  else if(route==="chronicle")chronicle();
  else if(route==="tree")treeView(main,model);
  else if(route.startsWith("tree/")){
   const [,world,id,...extra]=route.split("/");
   if(world===model.data.world_id&&id&&!extra.length)treeView(main,model,id);
   else heading("Family record unavailable","This identity does not belong to the current snapshot.");
  }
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
 document.querySelector(".test-banner").textContent=data.sync_status==="research_snapshot"?"Fast-forward world · Year "+years(data.tick,data):data.sync_status==="fixture"?"TEST CIVILIZATION · Illustrative fixture · Not connected to a live world":"TEST CIVILIZATION · Captured RAM trial · Tick "+data.tick+" · Offline snapshot, not live";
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
 const ticker=document.getElementById("research-ticker");
 document.querySelector(".wrap.controls").hidden=true;

 document.querySelector(".foot small").textContent=mode==="elecrow"?"Tabletop world · Recorded observations":"A window into a living digital civilization";
 document.querySelector(".test-banner").textContent="Awaiting the next chapter";
 render();mountWorldSource({mode,root:ticker,apply:setSnapshot,status:message=>{document.querySelector(".test-banner").textContent=message}});
}else setSnapshot(fixture);document.querySelector(".skip").addEventListener("click",event=>{event.preventDefault();main.focus()});window.addEventListener("hashchange",()=>{render();main.focus()});render()}
catch(error){console.error("Snapshot validation failed",error);main.replaceChildren(el("h1","Snapshot rejected"),el("p","No unverified data will be displayed."))}
