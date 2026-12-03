import test from "node:test";
import assert from "node:assert/strict";
import {fixture} from "./data.mjs";
import {validate} from "./model.mjs";
import {annualAward,awardShowcase,annualArchive,personalHonors,decoratedPixels} from "./awards.mjs";

const ids=award=>award.winners.map(r=>r.pixel.citizen_id);
test("annual honors use the last completed world year",()=>{
 const award=annualAward(validate(fixture));
 assert.equal(award.year,"86");
 assert.deepEqual(ids(award),["152"]);
 assert.equal(award.winners[0].value,"1 credited events");
 assert.deepEqual(ids(annualAward(validate(fixture),"85")),["147"]);
 assert.equal(annualAward(validate(fixture),"87").winners.length,0);
});
test("ties share annual honors including posthumous contributors",()=>{
 const a=structuredClone(fixture);
 a.events.push({event_id:"9",tick:String(86n*43200n),type:"achievement",
 title:"Recorded final contribution",subject_ids:["28"]});
 a.people.find(p=>p.citizen_id==="28").accomplishments.push("9");
 assert.deepEqual(ids(annualAward(validate(a))),["28","152"]);
});
test("founders cannot win mortal categories, and incomplete history cannot award a year",()=>{
 const a=structuredClone(fixture);
 a.events.push({event_id:"9",tick:String(86n*43200n),type:"achievement",
 title:"Archive contribution",subject_ids:["1"]});
 a.people[0].accomplishments.push("9");
 assert.deepEqual(ids(annualAward(validate(a))),["152"]);
 a.history_complete=false;
 assert.equal(annualAward(validate(a)).winners.length,0);
 const inventor=awardShowcase(validate(a)).find(r=>r.title==="Greatest Inventor");
 assert.match(inventor.scope,/incomplete history/);
 assert.deepEqual(ids(inventor),["147"]);
});
test("records use actual age, attributed discoveries, children and available attributes",()=>{
 const awards=awardShowcase(validate(fixture));
 const get=title=>awards.find(r=>r.title===title);
 assert.deepEqual(ids(get("Oldest Living Pixel")),["91"]);
 assert.deepEqual(ids(get("Longest Life")),["28"]);
 assert.deepEqual(ids(get("Greatest Inventor")),["147"]);
 assert.deepEqual(ids(get("Family Legacy")),["28","91"]);
 assert.deepEqual(ids(get("Highest Intelligence")),["147"]);
});
test("new world with only founders never fabricates winners",()=>{
 const a=structuredClone(fixture);
 a.tick="0";a.people=a.people.slice(0,2);a.events=[];
 for(const p of a.people)p.observed_tick="0";
 const m=validate(a);
 assert.equal(annualAward(m).winners.length,0);
 assert.equal(annualAward(m).year,null);
 assert.ok(awardShowcase(m).every(r=>r.winners.length===0));
});

test("museum archive keeps all completed award years and personal supporting evidence",()=>{
 const m=validate(fixture);
 const archive=annualArchive(m);
 assert.deepEqual(archive.map(a=>a.year),["86","85","82","81","72","47","35"]);
 const tibias=m.people.get("147"),honors=personalHonors(m,tibias);
 assert.deepEqual(honors.map(a=>a.year),["85","82","81"]);
 assert.ok(honors.every(a=>a.event_ids.every(id=>m.events.get(id).subject_ids.includes("147"))));
 assert.equal(decoratedPixels(m)[0].pixel.citizen_id,"147");
 assert.equal(decoratedPixels(m)[0].count,3);
 assert.equal(personalHonors(m,m.people.get("28")).length,2);
});
test("museum archive has no arbitrary 24-year ceiling and ignores empty years",()=>{
 const a=structuredClone(fixture),p=a.people.find(p=>p.citizen_id==="147");
 a.tick=String(130n*43200n);
 p.observed_tick=a.tick;
 for(let y=88;y<120;y++){
  const id=String(y+1000);
  a.events.push({event_id:id,tick:String(BigInt(y)*43200n),type:"achievement",title:"Recorded contribution",subject_ids:[p.citizen_id]});
  p.accomplishments.push(id);
 }
 const archive=annualArchive(validate(a));
 assert.equal(archive.length,39);
 assert.equal(archive[0].year,"119");
 assert.equal(archive.at(-1).year,"35");
});
