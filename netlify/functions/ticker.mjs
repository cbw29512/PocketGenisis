import {getStore} from "@netlify/blobs";
import {authorized,readJson,apiHeaders} from "../lib/public_security.mjs";
import {validateTicker} from "../../website/ticker_model.mjs";
const reply=(body,status=200)=>Response.json(body,{status,headers:{"Cache-Control":"no-store",...apiHeaders}});
export default async function handler(req,context){
 try{
  if(context.deploy.context!=="production")return reply({error:"Production only"},404);
  const store=getStore({name:"pocketgenesis-research-ticker-v1",consistency:"strong"});
  if(req.method==="GET")return reply(await store.get("latest",{type:"json"})??{status:"waiting"});
  if(req.method!=="POST")return reply({error:"Method not allowed"},405);
  if(!authorized(req,Netlify.env.get("PG_LAB_TOKEN")))return reply({error:"Unauthorized"},401);
  const length=Number(req.headers.get("content-length"));
  if(!Number.isInteger(length)||length<1||length>4096)return reply({error:"Invalid size"},400);
  let snapshot;
  try{
   snapshot=validateTicker(await readJson(req,4096));
   if(snapshot.run_id!==Netlify.env.get("PG_LAB_RUN_ID")||String(snapshot.seed)!==Netlify.env.get("PG_LAB_SEED"))throw Error("Unapproved experiment");
  }catch(error){console.warn("Ticker rejected");return reply({error:"Invalid research snapshot"},400)}
  const old=await store.getWithMetadata("latest",{type:"json"});
  if(old){
   const p=old.data.snapshot;
   if(p.run_id===snapshot.run_id&&p.seed===snapshot.seed){
    if(p.revision!==snapshot.revision||p.profile!==snapshot.profile||p.target_ticks!==snapshot.target_ticks||p.tick>snapshot.tick||p.births>snapshot.births||p.deaths>snapshot.deaths)return reply({error:"Experiment identity or counters regressed"},409);
    if(JSON.stringify(p)===JSON.stringify(snapshot))return reply({status:"already_published",tick:snapshot.tick});
    if(p.status!=="sample"||p.tick===snapshot.tick&&snapshot.status==="sample")return reply({error:"Immutable observation"},409);
   }
  }
  const value={status:"published",published_at:new Date().toISOString(),snapshot};
  const result=await store.setJSON("latest",value,old?{onlyIfMatch:old.etag}:{onlyIfNew:true});
  return result.modified?reply({status:"published",tick:snapshot.tick}):reply({error:"Concurrent update"},409);
 }catch(error){console.error("Research ticker unavailable");return reply({error:"Unavailable"},503)}
}
export const config={path:"/api/ticker",method:["GET","POST"],rateLimit:{action:"rate_limit",windowSize:60,windowLimit:60,aggregateBy:["ip","domain"]}};
