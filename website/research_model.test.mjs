import test from "node:test";
import assert from "node:assert/strict";
import {gzipSync} from "node:zlib";
import {validateResearch} from "./research_model.mjs";
import {decodeResearch} from "./research_follow.mjs";
const attrs=Object.fromEntries(["strength","endurance","constitution","perception","intelligence"].map(k=>[k,{birth_score:60,effective_score:60}]));
const traits=Object.fromEntries(["curiosity","diligence","compassion","creativity","sociability","risk_tolerance"].map(k=>[k,60]));
const person=(id,alive=true)=>({citizen_id:String(id),name:"Pixel "+id,alive,founder_flag:id<=2,birth_tick:id<=2?"0":"1",observed_tick:alive?"3600":"2",parents:id<=2?[]:["1","2"],attributes:attrs,personality:traits,current_condition:null,accomplishments:null,technology_finds:[],...(!alive?{death_tick:"2",death_cause:"Disease"}:{})});
export const sample={schema_version:1,is_test:true,sync_status:"research_snapshot",world_id:"aaaaaaaa-aaaa-4aaa-8aaa-aaaaaaaaaaaa",tick:"3600",ticks_per_year:"43200",history_complete:false,identity_history_complete:true,people:[person(1),person(2),person(3),person(4,false)],events:[{event_id:"14",tick:"2",type:"death",title:"Pixel 4 — Disease",subject_ids:["4"]}],research:{schema:1,source:"nucbox_research",run_id:"a".repeat(32),revision:"b".repeat(40),profile:"annual-senescence-expanded",status:"sample",seed:43,tick:3600,target_ticks:43200000,ticks_per_year:43200,living:3,births:2,deaths:1,infants:1,children:0,adolescents:0,adults:0,elders:0,founders:2,pregnancies:0}};
test("Research validates whole lifetime ledger",()=>{
 const model=validateResearch(sample);assert.equal(model.people.size,4);assert.equal(model.people.get("4").death_cause,"Disease");
 const bad=structuredClone(sample);bad.people[3].parents=["1","9"];assert.throws(()=>validateResearch(bad));
 const age=structuredClone(sample);age.research.infants=0;age.research.adults=1;assert.throws(()=>validateResearch(age));
});
test("Compressed publication round trip and identity check",async()=>{
 const report={status:"published",encoding:"gzip-base64",payload:gzipSync(JSON.stringify(sample)).toString("base64"),published_at:"2026-11-30T22:00:00Z",world_id:sample.world_id,run_id:sample.research.run_id,seed:43,tick:"3600"};
 assert.deepEqual(await decodeResearch(report),sample);
 await assert.rejects(decodeResearch({...report,seed:44}));
});
