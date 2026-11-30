// The public observatory has no mutation routes for visitors.
import {createHash,timingSafeEqual} from "node:crypto";
const hash=value=>createHash("sha256").update(value).digest();
export function authorized(req,key){
 return typeof key==="string"&&key.length>=32&&
 timingSafeEqual(hash(req.headers.get("authorization")??""),hash("Bearer "+key));
}
export async function readJson(req,max){
 if(req.headers.get("content-type")?.split(";")[0].trim().toLowerCase()!=="application/json")throw Error("Content type");
 const declared=req.headers.get("content-length");
 if(!declared||!/^\d{1,10}$/.test(declared)||Number(declared)<1||Number(declared)>max||!req.body)throw Error("Body size");
 const reader=req.body.getReader();
 const chunks=[];let size=0;
 try{
  while(true){
   const {done,value}=await reader.read();
   if(done)break;
   size+=value.byteLength;
   if(size>max||size>Number(declared))throw Error("Body limit");
   chunks.push(Buffer.from(value));
  }
  if(size!==Number(declared))throw Error("Body length mismatch");
  return JSON.parse(Buffer.concat(chunks,size).toString("utf8"));
 }catch(error){try{await reader.cancel()}catch{}throw error}
 finally{reader.releaseLock()}
}
export const apiHeaders={"X-Content-Type-Options":"nosniff","Referrer-Policy":"no-referrer","X-Frame-Options":"DENY","Content-Security-Policy":"default-src 'none'; frame-ancestors 'none'; sandbox","Permissions-Policy":"camera=(), microphone=(), geolocation=()"};
