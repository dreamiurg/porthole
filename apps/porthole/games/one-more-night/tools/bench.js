// Install before the game only in an isolated browser rehearsal. The host
// reads these semantic commands from stdout. No network, storage or touch data.
{
  let resumed = localStorage.getItem('one-more-night.wrong-island.v1') !== null;
  const at = () => Math.floor(performance.now());
  const send = (...fields) => console.log('island-bench',at(),...fields);
  globalThis.islandBench={
    note(action) { send('note',action); },
    view(scene,goal,replay,marks,via) {
      if (via==='reset') resumed=false;
      const mode = replay ? 'replay' : resumed ? 'resume' : 'new';
      send('view',scene,goal,mode,marks,via);
    },
    close(reason) { send('close',reason); },
  };
  setInterval(()=>send('tick'),30000);
  addEventListener('pagehide',()=>send('close','reload'));
}
