// Discoveries with more than one entry point, including optional stops in town.
function shorePuzzle(id,ui) {
  if(id==='quiet')return watchBay(ui);
  const scenes={envelope:northEnvelope,heart:northHeart,pins:northSightings,
    unknown:northGuess,send:northSend};
  scenes[id](ui);
}

function shoreHit(button,name,rect,fn) {
  const [x,y,w,h] = rect;
  return button(name,x,y,w,h,fn,'clear');
}

function northEnvelope(ui) {
  const {state:s,backdrop,pic,button,caption,svg,label,redraw,win} = ui;
  const paper='#fff1c6',navy='#102139';
  backdrop('mail');
  const ready=s.tickets&&s.photo;
  const hint=s.tickets?'Take the photo too.':s.photo?'Take both tickets.':'What did he send?';
  caption(ready?'Ready to go':'From Jón',ready?'Photo and tickets packed.':hint);
  if(!s.tickets) {
    for(const [y,n] of [[171,'JÓN'],[253,'GUEST']]) {
      svg(`<g transform="translate(106 ${y-35})">
          <rect width="268" height="70" fill="${paper}" stroke="${navy}" stroke-width="4"/>
          <rect width="136" height="66" x="2" y="2" fill="#167781"/>
          <text x="70" y="43" fill="white" text-anchor="middle">HÚSAVÍK</text>
          <text x="197" y="43" fill="${navy}" text-anchor="middle">${n}</text></g>`);
    }
    shoreHit(button,'Pocket tickets',[240,212,270,159],()=>{s.tickets=true;redraw();});
  }
  if(!s.photo) {
    const x=s.tickets?240:336;
    pic('jon',x,220,138,138).classList.add('framed');
    shoreHit(button,'Jón’s picture',[x,220,141,141],()=>{s.photo=true;redraw();});
  }
  if(ready) {
    pic('jon',240,214,152,152).classList.add('framed');
    label('Meet Jón in Akureyri',240,315);
    button('Read the note',240,390,210,68,win);
  }
  if(!s.tickets)button('Tickets',s.photo?240:153,364,144,67,()=>{s.tickets=true;redraw();});
  if(!s.photo)button('Photo',s.tickets?240:325,364,144,67,()=>{s.photo=true;redraw();});
}

function northHeart(ui) {
  const {state:s,backdrop,pic,button,label,redraw,win,say} = ui;
  backdrop('town');
  if(s.look==='bench'||s.look==='bread'){
    const bench=s.look==='bench';
    if(bench)pic('cup',194,178,226,226);
    const d=label(bench?'Excellent bench. No Jón.':'A warm roll! Look up by the pole.',240,310);
    d.style.fontSize='20px';
    button('Keep looking',240,390,190,67,()=>{s.look='';redraw();});
    return;
  }
  label('Find the red heart',240,340);
  shoreHit(button,'Heart light',[164,124,99,101],win);
  shoreHit(button,'Bench',[386,283,124,86],()=>{s.look='bench';redraw();});
  shoreHit(button,'Bakery',[55,231,87,138],()=>{s.look='bread';redraw();});
  shoreHit(button,'Church',[343,149,94,108],()=>say('Twin towers above the town.',281));
  button('Clue',240,404,127,66,()=>say('Look for a traffic light.',281));
}

function northSightings(ui) {
  const {state:s,root,button,caption,label,redraw,win,say} = ui;
  const view=northEarth(root);
  atlasProject(view,-22,51);
  atlasPaint(view);
  caption('Our whale',s.both?'Two sightings, one whale!':s.south?'Now mark Iceland.':'Mark the Azores first.');
  const points=[['Iceland',252,178,s.both],['Azores',217,291,s.south]];
  points.forEach(([place,x,y,found],i)=>{
    view.pin([x/2,y/2],found);
    const side=i?-1:1;
    button(place,x+side*82,y,125,66,()=>{
      if(i)s.south=true;
      else if(s.south)s.both=true;
      else return say('Start where Inês saw her.',347);
      redraw();
    },found?'navy':'gold');
    shoreHit(button,'Pin '+place,[x,y,46,66],()=>root.querySelector('[aria-label="'+place+'"]').click());
  });
  if(s.both)button('Save map',240,398,172,66,win);
  else label('North Atlantic',240,385);
}

function northGuess(ui) {
  const {state:s,backdrop,button,label,redraw,win} = ui;
  backdrop('whales');
  label('Is it Star?',240,267);
  const check=()=>{
    s.tried=true;
    redraw();
  };
  if(s.tried)label('Can we see the tail?',240,207);
  button('Yes',151,335,124,67,check,'navy');
  button('No',329,335,124,67,check,'navy');
  button('Can’t tell yet',240,412,185,66,win);
}

function northSend(ui) {
  const {state:s,backdrop,pic,button,caption,svg,redraw,win} = ui;
  const gold='#ffcf55';
  backdrop('night');
  caption('For Inês','Choose a postcard.');
  ['pair','trio','whales'].forEach((name,i)=>{
    const x=101+i*139,y=239;
    pic(name,x,y,123,123).classList.add('framed');
    if(s.card===name)svg(`<path fill="${gold}" d="M${x-17} 319h34l-17 -14z"/>`);
    shoreHit(button,['Waterfall','Friends','Whales'][i],[x,y,130,130],()=>{s.card=name;redraw();});
  });
  if(s.card)button('Send the card',240,385,197,69,win);
}
