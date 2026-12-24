function drawTiles(lens, s, act) {
  const panel=document.createElement('div');
  panel.className='tiles';
  const turns=s.tiles.slice();
  function rotate(slot) {
    const b=panel.children[slot];
    const name=['upper left','upper right','lower left','lower right'][slot];
    const corner=([0,1,3,2][s.order[slot]]+s.tiles[slot])%4;
    const direction=['northwest','northeast','southeast','southwest'][corner];
    b.setAttribute('aria-label','Rotate '+name+' tile, flower points '+direction+'. Arrow keys swap tiles.');
    b.firstChild.style.transform='rotate('+turns[slot]*90+'deg)';
  }
  function move(from,to) {
    act(from,to);
    if (from===to && panel.isConnected) {
      turns[from]++; // Keep rotating clockwise through 360 degrees.
      rotate(from);
    }
  }
  s.order.forEach((id,slot)=>{
    const b=document.createElement('button');
    b.type='button';
    const tile=document.createElement('span');
    tile.style.backgroundPosition=(id%2 ? '87.5%' : '70.4%')+' '+(id>1 ? '76.5%' : '39.3%');
    b.append(tile);
    panel.append(b);
    rotate(slot);
    // Pointer gestures finish on the panel. Keyboard and assistive clicks have no click count.
    b.onclick=e=>{if (!e.detail) move(slot,slot);};
    b.onkeydown=e=>{
      const horizontal=slot%2 ? 'ArrowLeft' : 'ArrowRight';
      const vertical=slot<2 ? 'ArrowDown' : 'ArrowUp';
      if (e.key!==horizontal && e.key!==vertical) return;
      e.preventDefault();
      const to=slot^(e.key===horizontal ? 1 : 2);
      move(slot,to);
      lens.querySelectorAll('.tiles button')[to]?.focus({preventScroll:true});
    };
  });
  tileGestures(panel,move);
  lens.append(panel);
}

function tileGestures(panel,move) {
  const buttons=[...panel.children];
  let down;
  function clear() {
    for (const b of buttons) {
      b.classList.remove('lifted','landing');
      b.firstChild.style.translate='';
    }
    down=null;
  }
  panel.onpointerdown=e=>{
    if (down || !e.isPrimary || e.button!==0 || !buttons.includes(e.target)) return;
    e.preventDefault();
    e.target.focus({preventScroll:true});
    panel.setPointerCapture(e.pointerId);
    down=e;
  };
  function point(e) {
    const source=down.target;
    const dx=e.clientX-down.clientX, dy=e.clientY-down.clientY;
    const to=buttons.indexOf(document.elementFromPoint(e.clientX,e.clientY));
    if (!source.classList.contains('lifted') && Math.hypot(dx,dy)<8) return buttons[to]===source ? to : -1;
    const rect=source.getBoundingClientRect();
    source.classList.add('lifted');
    source.firstChild.style.translate=(100*dx/rect.width)+'% '+(100*dy/rect.height)+'%';
    for (const b of buttons) b.classList.toggle('landing',b===buttons[to] && b!==source);
    return buttons[to]===source ? -1 : to;
  }
  panel.onpointermove=e=>{if (down?.pointerId===e.pointerId) point(e);};
  panel.onpointerup=e=>{
    if (down?.pointerId!==e.pointerId) return;
    const from=buttons.indexOf(down.target);
    const to=point(e);
    clear();
    if (to>=0) move(from,to);
    else globalThis.islandBench?.note('Cancel');
  };
  function cancel() {
    globalThis.islandBench?.note('Cancel');
    clear();
  }
  panel.onpointercancel=panel.onlostpointercapture=e=>{
    if (down?.pointerId===e.pointerId) cancel();
  };
  panel.onkeydown=e=>{
    if (down && e.key==='Escape') {
      e.stopPropagation();
      cancel();
    }
  };
}
