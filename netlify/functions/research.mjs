import {getStore} from "@netlify/blobs";
import {timingSafeEqual} from "node:crypto";
import {gunzipSync} from "node:zlib";
import {validateResearch} from "../../website/research_model.mjs";
const MAX=2000000;
const reply=(data,status=200,cache="no-store")=>Response.json(data,{status,headers:{"Cache-Control":cache,"X-Content-Type-Options":"nosniff"}});
export default async function handler(req,context){
 try{
  if(context.deploy.context!=="production")return reply({error:"Production only"},404);
  const store=getStore({name:"pocketgenesis-research-records-v1",consistency:"strong"});
  if(req.method==="GET"){
   const report=await store.get("latest",{type:"json"});
   return reply(report??{status:"waiting"},200,"public, max-age=30, s-maxage=30");
  }
  if(req.method!=="POST")return reply({error:"Method not allowed"},405);
  const key=Netlify.env.get("PG_LAB_TOKEN")??"";
  const a=Buffer.from(req.headers.get("authorization")??""),b=Buffer.from("Bearer "+key);
  if(key.length<32||a.length!==b.length||!timingSafeEqual(a,b))return reply({error:"Unauthorized"},401);
  const length=Number(req.headers.get("content-length"));
  if(!Number.isInteger(length)||length<1||length>MAX)return reply({error:"Invalid size"},400);
  let data,packet;
  try{
   const raw=await req.text();
   if(Buffer.byteLength(raw)>MAX)throw Error("Oversized");
   packet=JSON.parse(raw);
   if(packet.encoding!=="gzip-base64"||typeof packet.payload!=="string"||!/^[A-Za-z0-9+/]+={0,2}$/.test(packet.payload))throw Error("Invalid encoding");
   data=JSON.parse(gunzipSync(Buffer.from(packet.payload,"base64"),{maxOutputLength:24000000}));
   validateResearch(data);
   if(data.research.run_id!==Netlify.env.get("PG_LAB_RUN_ID")||String(data.research.seed)!==Netlify.env.get("PG_LAB_SEED"))throw Error("Unapproved source");
  }catch(error){console.warn("Rejected research snapshot",error.message);return reply({error:"Invalid research snapshot"},400)}
  const previous=await store.getWithMetadata("latest",{type:"json"});
  if(previous&&previous.data.run_id===data.research.run_id&&previous.data.seed===data.research.seed){
   const p=previous.data;
   if(p.world_id!==data.world_id||p.revision!==data.research.revision||BigInt(p.tick)>BigInt(data.tick)||p.births>data.research.births||p.deaths>data.research.deaths)return reply({error:"Research history regressed"},409);
   if(p.tick===data.tick){
    if(p.payload!==packet.payload)return reply({error:"Immutable observation"},409);
    return reply({status:"already_published",tick:data.tick});
   }
  }
  const report={status:"published",encoding:"gzip-base64",payload:packet.payload,
   run_id:data.research.run_id,seed:data.research.seed,world_id:data.world_id,
   revision:data.research.revision,tick:data.tick,births:data.research.births,deaths:data.research.deaths,
   published_at:new Date().toISOString()};
  const result=await store.setJSON("latest",report,previous?{onlyIfMatch:previous.etag}:{onlyIfNew:true});
  return result.modified?reply({status:"published",tick:data.tick}):reply({error:"Concurrent update"},409);
 }catch(error){console.error("Research records unavailable",error);return reply({error:"Unavailable"},503)}
}
export const config={path:"/api/research",method:["GET","POST"]};
