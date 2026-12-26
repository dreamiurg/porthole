import {readFileSync} from 'node:fs';

// Use the chapter's own renderer to print each panel. The console paints motion,
// the movable road tiles, duck family and rotating globe at run time.
export async function northStage(page,root) {
  const path=root+'north/';
  const read=file=>readFileSync(path+file,'utf8');
  const trip=read('trip.js').replace(/  render\(\);\s*\}\s*$/, `
    window.printNorth=c=>{
      book.at=c.at;book.far=c.far||c.at;book.pictureSeen=true;
      book.pages={group:{cover:c.cover},send:{card:c.post},[c.id]:c.state||{}};
      overlay=c.overlay||'';
      render();
      if(c.overlay==='title'){
        nav.replaceChildren();
        button('Portugal',99,300,122,64,()=>{},'navy').classList.add('small');
        button('Home',380,300,106,64,()=>{},'navy').classList.add('small');
      }
      if(c.overlay==='menu')button('Home',394,125,82,62,()=>{},'navy').classList.add('small');
      if(c.id==='ducks')for(const el of root.querySelectorAll('.mission>*'))el.style.visibility='hidden';
      const p=root.querySelector('.talk p');
      if(p && p.getBoundingClientRect().bottom>root.querySelector('.gold').offsetTop)
        throw Error('Caption covers the button on '+c.name);
    };
  }`);
  const source=read('ducks.js');
  if(!source.includes('  chicks.forEach') || !source.includes('  svg(art);'))throw Error('ducks.js has moved the family');
  const ducks=source.replace('  chicks.forEach','  const bank=art; chicks.forEach').replace('  svg(art);','  svg(bank);');
  await page.route('**/*',route=>{
    const name=new URL(route.request().url()).pathname.slice(1);
    const js=body=>route.fulfill({body,contentType:'application/javascript'});
    if(name==='north/trip.js')return js(trip);
    if(name==='north/ducks.js')return js(ducks);
    if(!/^(north\/)?(art\/)?[\w-]+\.(html|js|webp|css)$/.test(name))return route.abort();
    return route.fulfill({path:root+name});
  });
  await page.emulateMedia({reducedMotion:'reduce'});
  await page.addInitScript(()=>window.paintFrame=requestAnimationFrame.bind(window));
  await page.goto('http://island.invalid/north/index.html');
  await page.addStyleTag({content:'#scene *{-webkit-text-stroke:.4px currentColor} canvas.weather:not(:first-child){visibility:hidden} *{animation:none!important}'});
  await page.evaluate(async()=>{
    const urls=[...document.styleSheets[0].cssRules].map(r=>r.style?.backgroundImage).filter(s=>s?.startsWith('url'));
    await Promise.all(urls.map(url=>{const img=new Image();img.src=url.split('"')[1];return img.decode()}));
    await document.fonts.ready;
  });
}

export function northTargets({c,commands}){
  window.printNorth(c);
  const codes=new Map();
  const labels={Back:'back',Journal:'menu',Home:'home',Portugal:'portugal',Begin:'resume',
    'View full picture':'reveal','Return to photos':'album','Our photos':'album','Photo album':'album',
    'Title screen':'title','Start over':c.overlay==='reset'?'erase':'reset','Keep my trip':'menu',
    'Try again':'again',Continue:c.name==='N_retry'?'next':'resume','Look back at Jón':'next',
    'View pair':'choice0','View port':'choice1','View window':'choice2','View trio':'choice3'};
  for(const b of document.querySelectorAll('button')){
    const label=b.ariaLabel;
    const i=c.keys?.indexOf(label)??-1;
    const key=i>=0?'choice'+i:label===c.next?'next':labels[label];
    if(!key && ['globe','ducks','road'].includes(c.id))continue;
    const code=commands.indexOf(key)+1;
    if(!code || code>127)throw Error('Unknown target '+label+' on '+c.name);
    codes.set(b,code|(b.classList.contains('clear')?128:0));
  }
  function hitMap(){
    const cells=new Uint8Array(160*160);
    for(let y=0;y<160;y++)for(let x=0;x<160;x++)
      cells[y*160+x]=codes.get(document.elementFromPoint(x*3+1,y*3+1)?.closest('button'))||0;
    for(const [button,code] of codes)if(!cells.includes(code))throw Error('Unreachable '+button.ariaLabel+' on '+c.name);
    return btoa(String.fromCharCode(...cells));
  }
  return hitMap();
}
