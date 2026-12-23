// Only loaded by playtest.mjs. Capture gesture endpoints inside the round game.
{
  const screen=document.getElementById('screen');
  const lens=document.getElementById('lens');
  let down, stopped=false;

  function status() {
    const label=screen.querySelector('.saved');
    if (!label || label.textContent==='Session only') return;
    const text=stopped ? 'Recording stopped' : 'Local recording';
    if (label.textContent!==text) label.textContent=text;
  }
  new MutationObserver(status).observe(document.getElementById('hud'),{childList:true,subtree:true});
  status();

  function point(e) {
    const r=screen.getBoundingClientRect();
    const x=(e.clientX-r.left)*480/r.width, y=(e.clientY-r.top)*480/r.height;
    if (Math.hypot(x-240,y-240)>240) return null;
    return [Math.min(479,Math.round(x)),Math.min(479,Math.round(y))];
  }
  function view() {
    const {scene,page}=screen.dataset;
    return (scene || lens.getAttribute('aria-label'))+'/'+(page || '0');
  }
  function control(target) {
    const button=target.closest('button,input[type="range"]');
    if (button) return button.getAttribute('aria-label') || button.textContent;
    if (target.closest('.paint')) return 'Paint';
    return target.closest('canvas[aria-label]') ? 'Map' : 'Background';
  }
  let pending,timer;
  async function flush() {
    clearTimeout(timer);
    const event=pending;
    pending=null;
    if (!event || stopped) return;
    event.result=view();
    event.feedback ||= document.getElementById('feedback').textContent;
    try {
      const response=await fetch('/event',{method:'POST',keepalive:true,credentials:'omit',
        headers:{'Content-Type':'application/json'},body:JSON.stringify(event)});
      stopped ||= !response.ok;
    } catch { stopped=true; }
    status();
  }
  // A touch's click may arrive in a later task. Drags and cancellations may have no click.
  function finish(event) {
    pending=event;
    timer=setTimeout(flush,350);
  }
  window.addEventListener('click',flush);
  window.addEventListener('pagehide',flush);
  screen.addEventListener('pointerdown',e=>{
    if (!e.isPrimary || e.button!==0) return;
    flush();
    const at=point(e);
    if (!at) return;
    const event={view:view(),control:control(e.target),at};
    if (event.control==='Background' && lens.querySelector('.highlight')) event.feedback='Objects highlighted';
    down={pointer:e.pointerId,x:e.clientX,y:e.clientY,event};
  },true);
  function track(e) {
    if (down?.pointer===e.pointerId && Math.hypot(e.clientX-down.x,e.clientY-down.y)>=8) down.moved=true;
  }
  window.addEventListener('pointermove',track,true);
  function release(e) {
    if (down?.pointer!==e.pointerId) return;
    track(e);
    const {event,moved}=down;
    down=null;
    const end=e.type==='pointerup' ? point(e) : null;
    if (!end) event.action='cancel';
    else if (moved) {
      event.action='drag';
      event.end=end;
    } else event.action='tap';
    finish(event);
  }
  window.addEventListener('pointerup',release,true);
  window.addEventListener('pointercancel',release,true);
  screen.addEventListener('click',e=>{
    if (!e.detail) {
      flush();
      finish({view:view(),control:control(e.target),action:'activate'});
    }
  },true);
}
