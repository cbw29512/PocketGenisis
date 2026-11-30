// Read-only genealogy projection over validated snapshot records.
export function buildLineage(model){
 const children=new Map(),depth=new Map();
 const people=[...model.people.values()].sort((a,b)=>BigInt(a.citizen_id)<BigInt(b.citizen_id)?-1:BigInt(a.citizen_id)>BigInt(b.citizen_id)?1:0);
 for(const p of people){
  for(const id of p.parents){
   if(!children.has(id))children.set(id,[]);
   children.get(id).push(p);
  }
  const known=p.parents.map(id=>depth.get(id));
  depth.set(p.citizen_id,p.founder_flag?0:known.length===2&&known.every(Number.isInteger)?1+Math.max(...known):null);
 }
 return {people,children,depth};
}
export function familyRoute(data,p){return "#tree/"+data.world_id+"/"+p.citizen_id}
