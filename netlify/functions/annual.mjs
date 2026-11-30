import {getStore} from "@netlify/blobs";
import {authorized,readJson,apiHeaders} from "../lib/public_security.mjs";
import {validate} from "../../website/model.mjs";
const MAX=2_000_000;
const json=(body,status=200,cache="no-store")=>Response.json(body,{status,headers:{"Cache-Control":cache,...apiHeaders}});
export default async function handler(req,context){
 try{
  if(context.deploy.context!=="production")return json({error:"Production endpoint only"},404);
  const store=getStore({name:"pocketgenesis-test-reports-v1",consistency:"strong"});
  if(req.method==="GET"){
   const report=await store.get("latest",{type:"json"});
   return report?json(report,200,"public, max-age=60, s-maxage=60"):json({status:"waiting"},200,"public, max-age=30");
  }
  if(req.method!=="POST")return json({error:"Method not allowed"},405);
  if(!authorized(req,Netlify.env.get("PG_REPORT_TOKEN")))return json({error:"Unauthorized"},401);
  const expected=Netlify.env.get("PG_TEST_WORLD_ID");
  const length=Number(req.headers.get("content-length"));
  if(!expected||!Number.isInteger(length)||length<1||length>MAX)return json({error:"Invalid configuration or size"},400);
  let snapshot;
  try{
   snapshot=await readJson(req,MAX);validate(snapshot);
   if(snapshot.people.length>128||snapshot.events.length>1024)throw Error("Device record limit");
   if(snapshot.world_id!==expected||snapshot.sync_status!=="trial_snapshot"||snapshot.history_complete!==false)throw Error("Unapproved source");
  }catch(error){console.warn("Rejected annual report");return json({error:"Invalid test snapshot"},400)}
  const year=BigInt(snapshot.tick)/BigInt(snapshot.ticks_per_year);
  const old=await store.getWithMetadata("latest",{type:"json"});
  if(old){
   const previous=old.data;
   if(previous.snapshot.world_id!==snapshot.world_id||previous.snapshot.ticks_per_year!==snapshot.ticks_per_year)return json({error:"World or calendar changed"},409);
   if(year===BigInt(previous.year)&&JSON.stringify(previous.snapshot)===JSON.stringify(snapshot))return json({status:"already_published",year:String(year)});
   if(year<=BigInt(previous.year))return json({error:"Year already published or regressed"},409);
  }
  const report={status:"published",year:String(year),published_at:new Date().toISOString(),snapshot};
  const result=await store.setJSON("latest",report,old?{onlyIfMatch:old.etag}:{onlyIfNew:true});
  return result.modified?json({status:"published",year:String(year)}):json({error:"Concurrent update; retry"},409);
 }catch(error){console.error("Annual report endpoint failed");return json({error:"Report service unavailable"},503)}
}
export const config={path:"/api/annual",method:["GET","POST"],rateLimit:{action:"rate_limit",windowSize:60,windowLimit:60,aggregateBy:["ip","domain"]}};
