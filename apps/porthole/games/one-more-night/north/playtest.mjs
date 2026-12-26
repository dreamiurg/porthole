// Run with Playwright available to Node. Exercise the same offline file the player opens.
import './pack.mjs';
import assert from 'node:assert/strict';
import {createRequire} from 'node:module';
import {readFileSync} from 'node:fs';
import {runInNewContext} from 'node:vm';

const {chromium}=createRequire(import.meta.url)('playwright');
const beats=runInNewContext(readFileSync(new URL('story.js',import.meta.url),'utf8')+';northStory');
const actions={
  ducks:'down left up right down right up left down left down'.split(' ').map(d=>'Swim '+d),quiet:['Look back at Jón'],envelope:['Tickets','Photo','Read the note'],
  globe:['Find Iceland',[235,216]],
  towns:['Akureyri',[287,251],[269,279]],heart:['Bakery','Keep looking','Heart light'],
  crew:['Left sailor','Right sailor','Middle sailor','Left sailor'],
  road:['west','west','west','valley','valley','bridge','east','east','east','river','bay','bay'].map(x=>'Turn the '+x+' road').concat('Drive to the falls'),
  falls:['Right bank','Set tripod','Left bank','Set tripod'],
  timer:['Timer','Eugene','Snap'],
  prints:['Lift photo 1','Log 15 July','Log 8 July','Lift photo 2','Log 15 July'],
  flukes:['8 July','Check match','15 July left tip','8 July'],
  pins:['Azores','Iceland','Save map'],
  boat:['Two masts','High front','Find the boat','Middle boat','Our boat'],
  tickets:['Duck punch','JÓN ticket','Star punch','GUEST ticket'],seats:['Seat 4','Seat 5','Window for Jón'],
  blows:['Left view','Watch','Wake','Right view','Watch','Wave','Middle view','Watch','Blow','Pass to Jón'],
  unknown:['Yes','Can’t tell yet'],group:['Tripod','Timer','Sól','Sól','Snap','Harbour'],send:['Friends','Send the card']
};

const browser=await chromium.launch();
try {
  const page=await browser.newPage({viewport:{width:480,height:480},hasTouch:true,offline:true,reducedMotion:'reduce'});
  const errors=[];
  page.on('pageerror',e=>errors.push(e.message));
  const control=name=>page.getByRole('button',{name,exact:true}).first();
  const tap=async label=>{
    if(Array.isArray(label)) return page.touchscreen.tap(...label);
    const button=control(label);
    assert.ok(await button.isVisible(),label);
    const {x,y,width,height}=await button.boundingBox();
    await page.touchscreen.tap(x+width/2,y+height/2);
  };
  // Real touches through the browser's input queue, so a swipe is not a click made by the test.
  const wire=await page.context().newCDPSession(page);
  const touch=(type,...at)=>wire.send('Input.dispatchTouchEvent',{type,touchPoints:at.map(([x,y])=>({x,y}))});
  async function swipe([x,y],dx,dy){
    await touch('touchStart',[x,y]);
    for(const i of [1,2,3])await touch('touchMove',[x+dx*i/3,y+dy*i/3]);
    await page.waitForTimeout(80);   // A finger lifted on the move makes Chromium drop the next tap.
    await touch('touchMove',[x+dx,y+dy]);
    await touch('touchEnd');
  }
  async function drag([x,y],dx,dy){
    await page.mouse.move(x,y);
    await page.mouse.down();
    await page.mouse.move(x+dx,y+dy,{steps:3});
    await page.mouse.up();
  }
  const family=()=>page.evaluate(()=>JSON.parse(localStorage['one-more-night.captain.v1']).pages.ducks?.route??[]);
  async function undoAll(){
    const {length}=await family();
    for(const left of Array(length).keys()){
      await tap('Undo');
      await page.waitForFunction(count=>JSON.parse(localStorage['one-more-night.captain.v1']).pages.ducks.route.length===count,
        length-left-1,{timeout:800});
    }
  }
  // Chromium can send the click a moment after the finger lifts.
  const lit=()=>page.waitForFunction(()=>{
    const {classList}=document.querySelector('#scene');
    if(!classList.contains('pulse'))return false;
    classList.remove('pulse');
    return true;
  },null,{timeout:800});
  // The same rescue by finger and by mouse, starting on open water, an arrow and the mother duck.
  async function duckGestures(){
    for(const go of [swipe,drag]){
      await go([240,300],100,10);
      await lit();  // a swipe at the bank lights the arrows
      await go([396,245],100,0);
      await lit();  // also when it starts on an arrow
      assert.equal((await family()).length,0);
      await go([240,410],0,-90);
      assert.equal((await family()).length,0,'a swipe from Undo');
      await go([396,245],10,60);
      await page.waitForTimeout(400);   // Chromium drops a tap that lands within milliseconds of a swipe or a drag.
      assert.deepEqual((await family()).map(s=>s.cell),[19]);
      assert.ok(!await page.locator('#scene.pulse').count());
      await tap([396,336]);
      await lit();  // a tap on the mother duck lights the arrows
      await go([300,300],-60,9);
      await page.waitForTimeout(400);
      assert.deepEqual((await family()).map(s=>s.cell),[19,17]);
      await undoAll();
    }
  }
  // The swim and the rest in the nest are only a show. A tap skips either one and presses nothing.
  async function duckShow(){
    const cells=async()=>(await family()).map(s=>s.cell);
    const place=()=>page.locator('.mother').evaluate(e=>{const {x,y}=e.getBoundingClientRect();return [Math.round(x),Math.round(y)];});
    const swims=()=>page.locator('.arrows').count().then(n=>!n);
    await page.emulateMedia({reducedMotion:'no-preference'});
    const start=await place();
    await touch('touchStart',[396,245]);
    await touch('touchEnd');
    await page.waitForFunction(()=>!document.querySelector('.arrows'));
    assert.deepEqual(await cells(),[19],'the move counts at once');
    await page.locator('.arrows').waitFor({state:'attached'});
    const end=await place();
    assert.ok(end[1]-start[1]>=130 && end[0]===start[0],'she stops at the end of the lane');
    assert.ok(await page.getByText('Ducklings 2/6').isVisible());

    await tap('Swim left');
    await page.waitForFunction(()=>!document.querySelector('.arrows'));
    await page.waitForTimeout(100);
    if(await swims())await tap('Undo');   // Skips the swim, and does not undo it.
    assert.ok(!await swims());
    assert.deepEqual(await cells(),[19,17]);
    await page.waitForTimeout(500);

    // A swipe that begins under the tap that started the swim is the next move, from the end of the lane.
    await tap('Undo');
    await tap('Swim left');
    await page.waitForTimeout(60);
    await touch('touchStart',[318,336]);
    for(const y of [310,280,250])await touch('touchMove',[318,y]);
    await touch('touchEnd');
    await page.waitForTimeout(700);
    assert.deepEqual(await cells(),[19,17,2]);
    await tap('Undo');
    await tap('Swim up');
    await page.reload();   // Leaving in the middle of the swim.
    await tap('Continue');
    assert.deepEqual(await cells(),[19,17,2]);
    assert.ok(!await swims());
    await undoAll();
    await page.emulateMedia({reducedMotion:'reduce'});
  }
  async function duckNest(){
    assert.ok(await page.getByText('Everyone is home!').isVisible());
    await page.reload();
    await tap('Continue');
    assert.ok(await page.getByText('Everyone is home!').isVisible(),'the nest is still there after a break');
    await page.waitForTimeout(2150);
    await touch('touchStart',[146,406]);
    await page.waitForTimeout(450);
    assert.ok(await page.getByText('Everyone is home!').isVisible(),'a held Back postpones the turn');
    await touch('touchEnd');
    await control('Help the mother duck').waitFor({timeout:600});
    await tap('Help the mother duck');
    assert.ok(await page.getByText('Everyone is home!').isVisible());
    await page.waitForTimeout(450);
    await page.touchscreen.tap(240,410);
    await control('Read Sól’s message').waitFor({timeout:500});
    const shown=await page.locator('#scene').innerText();
    await page.touchscreen.tap(240,410);
    await page.touchscreen.tap(240,410);
    assert.equal(await page.locator('#scene').innerText(),shown,'three fast taps turn one page');
    await page.waitForTimeout(500);
    // A burst on the picture never takes the words away. One calm tap does.
    const words=page.getByText('She waited until all six ducklings');
    const picture=()=>page.touchscreen.tap(240,200);
    await tap('View full picture');
    assert.ok(!await words.isVisible());
    for(let i=0;i<9;i++){await page.waitForTimeout(120);await picture();}
    assert.ok(await words.isVisible());
    await page.waitForTimeout(900);
    await picture();
    await words.waitFor({state:'hidden',timeout:500});
    await page.waitForTimeout(500);
    await picture();
    await words.waitFor({timeout:500});
    await page.waitForTimeout(900);
  }
  await page.goto(new URL('build/The-Captains-First-Trip.html',import.meta.url).href);
  const frame=()=>page.locator('#scene > .pic').evaluateAll(layers=>
    layers.map(layer=>layer.getBoundingClientRect().toJSON()));
  const hint=page.getByText('Tap for full picture',{exact:true});
  await page.emulateMedia({reducedMotion:'no-preference'});
  await tap('Start Iceland');
  assert.ok(!await control('Look at the mail').isVisible());
  await hint.waitFor({state:'visible',timeout:3000});
  for(const [id,,,,next] of beats) {
    if(id==='end') break;
    if(next) {
      assert.equal(await hint.isVisible(),id==='tart');
      const text=await page.locator('p').boundingBox();
      const advance=await control(next).boundingBox();
      assert.ok(text.y+text.height<=advance.y,id+' text overlaps the button');
      const before=await frame();
      await tap(id==='tart'?[240,48]:[235,132]);
      assert.ok(!await hint.isVisible());
      assert.ok(!await control(next).isVisible(),id);
      assert.deepEqual(await frame(),before,id+' moves on reveal');
      await tap([240,340]);
      assert.ok(!await hint.isVisible());
      if(id==='watch')await page.emulateMedia({reducedMotion:'no-preference'});
      await tap(next);
      if(id==='tart'){
        await tap([215,137]);
        assert.ok(await control('Read Inês’s note').isVisible());
        await page.emulateMedia({reducedMotion:'reduce'});
      }
      if(id==='guess' || id==='retire' || id==='last'){  // A double tap turns one page.
        const shown=await page.locator('#scene').innerText();
        await page.touchscreen.tap(advance.x+advance.width/2,advance.y+advance.height/2);
        assert.equal(await page.locator('#scene').innerText(),shown,id);
      }
      continue;
    }
    if(id==='ducks')await page.evaluate(()=>{  // Every rock that can stop her shows.
      const keys=[...document.querySelectorAll('#nav button')].map(b=>b.getBoundingClientRect());
      const {left,top,width}=document.querySelector('#dial').getBoundingClientRect(),scale=width/480;
      for(const cell of [0,1,4,5,16]){
        const x=left+(84+78*(cell%5))*scale,y=top+(132+68*Math.floor(cell/5))*scale;
        if(keys.some(k=>k.left<x+34*scale && k.right>x-34*scale && k.top<y+20*scale && k.bottom>y-26*scale))
          throw Error('A button hides rock '+cell);
      }
    });
    if(id==='towns')assert.deepEqual(await page.locator('.town.gold').allTextContents(),['Akureyri']);
    if(id==='ducks'){await duckGestures();await duckShow();}
    for(const [i,action] of actions[id].entries()){
      if(id==='timer' || id==='group'){
        for(const name of ['Eugene','Jón','Sól']){
          const face=control('Move '+name);
          if(!await face.count())continue;
          const center=async el=>el.evaluate(b=>b.offsetLeft+b.offsetWidth/2);
          assert.equal(await center(face),await center(control(name)),id+' mismatched label '+name);
        }
        if(action==='Snap'){
          const order=id==='timer'?['Eugene','Jón']:['Eugene','Sól','Jón'];
          const labels=await page.locator('#scene button.navy').allTextContents();
          assert.deepEqual(labels,order);
        }
      }
      await tap(action);
      if(i===1 && ['road','tickets','prints','group'].includes(id)){
        await page.reload();
        await tap('Continue');
      }
    }
    if(id==='quiet'){
      assert.ok(await control('Look back at Jón').isVisible(),'a quick tap finishes the dive on screen');
      await control('Sail home').waitFor({timeout:3000});
      await page.emulateMedia({reducedMotion:'reduce'});
    }
    if(id==='ducks')await duckNest();
    if(id==='towns'){  // Before Akureyri, Back opens the finished page, not "You've done this part".
      await tap('Back');
      await page.getByText('Where do we meet Jón?').waitFor();
      await tap('Back');
      await tap('Iceland');
      await tap('Akureyri');
    }
    if(id==='group'){
      await tap('Back');
      await tap('Try again');
      await tap('Tripod');
      await page.reload();
      await tap('Continue');
      assert.ok(await control('Try again').isVisible());
      await tap('Continue');
    }
  }
  await tap('Trip memories');
  await tap('View trio');
  await tap('Return to photos');
  await tap('Back');
  assert.ok(await page.getByText('The End',{exact:true}).isVisible());
  for(const key of ['Journal','Trip memories','Back'])await tap(key);
  await tap('Start over');
  await tap('Keep my trip');
  await tap('Continue');
  assert.ok(await page.getByText('The End',{exact:true}).isVisible());
  for(const label of ['Journal','Start over','Start over']) await tap(label);
  assert.ok(await hint.isVisible());
  assert.deepEqual(errors,[]);
  console.log('Completed',beats.length,'screens offline');
} finally {
  await browser.close();
}
