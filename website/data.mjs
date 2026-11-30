// Synthetic UI fixture only. Never upload this as an official world.
const world_id="8e5b5931-83d9-42a1-91c2-1fdcbcd08ea0";
const year=43200n;
const tick=(n)=>(BigInt(n)*year).toString();
const attributes=(birth,effective)=>Object.fromEntries(
 ["strength","endurance","constitution","perception","intelligence"].map((key,i)=>[key,{birth_score:birth[i],effective_score:effective[i]}])
);
const person=(id,name,born,role,activity,birth,eff,extra={})=>({
 citizen_id:String(id),name,birth_tick:tick(born),founder_flag:id<=2,alive:true,
 observed_tick:tick(87),primary_purpose:role,activity,attributes:attributes(birth,eff),
 current_condition:{health:92,hunger:12,thirst:8,fatigue:20},parents:[],
 accomplishments:[],technology_finds:[],...extra
});
export const fixture={
 schema_version:1,world_id,tick:tick(87),ticks_per_year:"43200",is_test:true,
 sync_status:"fixture",history_complete:true,
 people:[
 person(1,"Aven",0,"Founder","Preserving the archive",[58,63,71,55,80],[58,63,71,55,80]),
 person(2,"Mira",0,"Founder","Teaching existing knowledge",[54,74,68,82,76],[54,74,68,82,76]),
 person(28,"Aldric",1,"Inventor",null,[64,58,62,82,94],[32,29,31,53,84],{
 alive:false,observed_tick:tick(86),death_tick:tick(86),death_cause:"Old age",
 current_condition:{health:74,hunger:10,thirst:8,fatigue:40},parents:["1","2"],accomplishments:["e1"],technology_finds:["e2"]}),
 person(91,"Lyra",20,"Builder","Teaching an apprentice",[78,72,63,71,83],[39,36,31,46,74],{parents:["1","2"],accomplishments:["e3"]}),
 person(147,"Tibias",53,"Inventor","Researching improved air circulation",[42,61,73,87,94],[42,61,73,87,94],{parents:["28","91"],accomplishments:["e4"],technology_finds:["e5","e6"]}),
 person(152,"Elara",58,"Farmer","Tending crops",[81,84,69,62,53],[81,84,69,62,53],{parents:["28","91"],accomplishments:["e7"]}),
 person(189,"Orin",81,"Child","Learning from parents",[72,88,84,96,100],[36,44,42,48,50],{parents:["147","152"]})
 ],
 events:[
 {event_id:"e1",tick:tick(35),type:"achievement",title:"Completed a public workshop",subject_ids:["28"]},
 {event_id:"e2",tick:tick(47),type:"discovery",title:"Improved irrigation",technology_id:"demo-irrigation",subject_ids:["28"]},
 {event_id:"e3",tick:tick(72),type:"achievement",title:"Completed a community hall",subject_ids:["91"]},
 {event_id:"e4",tick:tick(81),type:"achievement",title:"Completed an apprenticeship",subject_ids:["147"]},
 {event_id:"e5",tick:tick(82),type:"discovery",title:"Improved ventilation",technology_id:"demo-ventilation",subject_ids:["147"]},
 {event_id:"e6",tick:tick(85),type:"discovery",title:"Charcoal filtration",technology_id:"demo-filtration",subject_ids:["147"]},
 {event_id:"e7",tick:tick(86),type:"achievement",title:"Completed a successful harvest",subject_ids:["152"]},
 {event_id:"e8",tick:tick(86),type:"death",title:"Aldric died of old age",subject_ids:["28"]}
 ]
};
