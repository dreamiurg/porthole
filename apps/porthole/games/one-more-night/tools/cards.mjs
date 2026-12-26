// Ordered, append-only IDs in the device save. Card art itself is not persisted.
export const scenes='arrival letter favor lisbon cafe tram studio photo diary pieces tiles globe atlantic islands madalena deckhand ferry horta boat balcony caught harbour paint report rethink compare ending gift north menu journal pattern keepsake postcard reset'.split(' ');
export const commands=[...scenes,'back','next','home','replay','resume','erase','swap','stripes','mountain',
  '@lisbon','@madalena','@horta','portLisbon','portMadalena','portHorta','portIslands',
  'pinLisbon','pinMadalena','pinHorta','pinIslands','islandMadalena','islandHorta','iceland','portugal','reveal','title','again','album',
  ...Array.from({length:10},(_,i)=>'choice'+i)];
export const cards=[];
const clues=['letter','tile','boat','balcony','mural','solved'];
function card(name,scene,page=0,stage=0,opts={}) {
  cards.push({name,scene,page,stage,clues:clues.slice(0,stage),...opts});
}

for (const [n,key] of ['Cover','Hello','CardFromInes','Invite','Flight','Envelope'].entries()) card(key,'arrival',n);
card('ReplayTitle','arrival',0,0,{replay:true});
card('Letter','letter');
card('Favor','favor');
card('StreetGuide','lisbon');
card('ReturnGuide','lisbon',0,5);
card('StrollGuide','lisbon',0,2);
card('Street','lisbon',1,1);
card('ReturnStreet','lisbon',1,5);
card('Stroll','lisbon',1,2);
card('Cafe','cafe',0,1);
card('CafeReturn','cafe',0,5);
card('Tram','tram',0,1);
card('TramMap','tram',0,2);
card('Studio','studio',0,1);
card('StudioAgain','studio',0,2);
for (const n of [1,2]) {
  const again=n===2?'Again':'';
  for (const inspect of ['','Stripes','Mountain']) card('Photo'+inspect+again,'photo',0,n,{inspect});
  card('Diary'+again,'diary',0,n);
}
card('Pieces','pieces');
card('Tiles','tiles',0,1);
card('Solved','tiles',0,2);
card('Star','tiles',1,2);
card('Globe','globe');
card('GlobeNotes','globe',1,1);
card('TitleNotes','globe',1,0,{title:true});
for(const [key,scene] of [['Atlantic','atlantic'],['Islands','islands']]){
  for(let visited=0;visited<4;visited++)card(key+visited,scene,0,2,{visited});
  card(key+'Notes',scene,1,2);
}
card('FreeNotes','islands',1);
card('PicoEarly','madalena');
card('PicoOpening','madalena',0,0,{opening:true});
card('PicoLetter','madalena',0,1);
card('Pico','madalena',0,2);
card('PicoAgain','madalena',0,6);
card('Port','madalena',1,2);
card('Crew','deckhand');
card('CrewAgain','deckhand',0,6);
card('Ferry','ferry');
card('HortaEarly','horta');
card('HortaOpening','horta',0,0,{opening:true});
card('HortaLetter','horta',0,1);
for(const [suffix,n] of [['',2],['Window',3],['Wall',4],['Done',5]]){
  card('Horta'+suffix,'horta',0,n);
  card('Quay'+suffix,'horta',1,n);
}
card('Boat','boat');
card('BoatFlag','boat',0,2,{flag:true});
card('BoatAgain','boat',0,3);
card('Sea','boat',1);
card('Balcony','balcony');
card('Dawn','balcony',1);
for(const shot of ['boat','balcony']){
  const label=shot==='boat'?'Whale':'Sunrise';
  card(label,'caught',0,3,{shot});
  for(const [suffix,n] of [['More',3],['Wall',4],['Done',5]])card(label+suffix,'caught',1,n,{shot});
  card('Print'+label,'keepsake',0,4,{shot});
  card('Print'+label+'One','keepsake',1,3,{shot});
  card('Print'+label+'Both','keepsake',1,4,{shot});
}
card('WallEarly','harbour');
card('WallWait','harbour',0,2);
card('Wall','harbour',0,4);
card('Paint','paint');
card('Mural','harbour',0,5);
card('Send','harbour',1,5);
card('SendAgain','harbour',1,6);
for(const id of ['report','rethink','compare','ending','reset'])card(id[0].toUpperCase()+id.slice(1),id);
card('EndingAgain','ending',0,6);
card('MenuEarly','menu');
card('Menu','menu',0,1);
card('ReplayMenu','menu',0,0,{replay:true});
for(const id of ['gift','north','pattern','postcard']){
  const name=id[0].toUpperCase()+id.slice(1);
  card(name,id);
  card(name+'Text',id,1);
}
// Journal leads are shared with the browser. A differing list of ports changes only this small card.
export const leads=['intro','letter','favor','home','workshop','lisbon','islands','ferry','ashore','camera','window','mural','horta','return','report','finished','ashore','finished'];
const levels=[0,0,0,0,1,1,2,2,2,2,3,4,4,5,5,6,2,6];
for(const [i,lead] of leads.entries()){
  for(let visited=0;visited<4;visited++)card('Book'+i+'_'+visited,'journal',0,levels[i],
    {visited,lead,flag:i===16,replay:i===17});
}
for(const stage of [1,2,3,5,6])card('Collection'+stage,'journal',1,stage);
card('WithPrint','journal',1,1,{print:true});
