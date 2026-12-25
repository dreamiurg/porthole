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
  globe:['North of Lisbon',[235,216]],
  towns:['Akureyri',[287,251],[269,279]],heart:['Bakery','Keep looking','Heart light'],
  crew:['Left sailor','Right sailor','Middle sailor','Left sailor'],
  road:['west','west','west','valley','valley','bridge','east','east','east','river','bay','bay'].map(x=>'Turn the '+x+' road').concat('Drive to the falls'),
  falls:['Right bank','Set tripod','Left bank','Set tripod'],
  timer:['Timer','Eugene','Snap'],
  prints:['Lift photo 1','Log 15 July','Log 8 July','Lift photo 2','Log 15 July'],
  flukes:['8 July','Stars match','15 July left tip','8 July'],
  pins:['Azores','Iceland','Save map'],
  boat:['Two masts','High front','Find the boat','Middle boat','Board'],
  tickets:['Duck punch','JÓN ticket','Star punch','GUEST ticket'],seats:['Seat 4','Seat 5','Jón'],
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
  await page.goto(new URL('build/The-Captains-First-Trip.html',import.meta.url).href);
  const frame=()=>page.locator('#scene > .pic').evaluateAll(layers=>
    layers.map(layer=>layer.getBoundingClientRect().toJSON()));
  const hint=page.getByText('Tap for full picture',{exact:true});
  await page.emulateMedia({reducedMotion:'no-preference'});
  await tap('Begin');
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
      await tap(next);
      if(id==='tart'){
        await tap([215,137]);
        assert.ok(await control('Turn the card over').isVisible());
        await page.emulateMedia({reducedMotion:'reduce'});
      }
      if(id==='guess' || id==='retire' || id==='last'){  // A double tap turns one page.
        const shown=await page.locator('#scene').innerText();
        await page.touchscreen.tap(advance.x+advance.width/2,advance.y+advance.height/2);
        assert.equal(await page.locator('#scene').innerText(),shown,id);
      }
      continue;
    }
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
  await tap('Our photos');
  await tap('View trio');
  await tap('Return to photos');
  await tap('Back');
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
