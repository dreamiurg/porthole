// Place IDs and clue IDs are saved, independently of the order of scenes.
const chapter = {};
{
  // Longitude and latitude from GeoNames (https://www.geonames.org/, CC BY 4.0).
  const places = {
    lisbon: {name:'Lisbon', region:'Portugal', point:[-9.1498,38.72509]},
    madalena: {name:'Madalena', region:'Pico, Azores', point:[-28.5266,38.53642]},
    horta: {name:'Horta', region:'Faial, Azores', point:[-28.62615,38.53737]},
  };
  const start = () => ({
    scene: 'arrival', place: 'lisbon', visited: ['lisbon'], clues: [],
    tiles: [3, 1, 2, 0], order: [3, 2, 0, 1], paint: 0, trail: [], pages: {},
  });
  function restoreTiles(s) {
    const aligned = [0,1,2,3];
    if (s.clues.includes('tile')) {
      s.order=aligned;
      s.tiles.fill(0);
    } else if (s.order===undefined && s.tiles.join('')==='1321' && s.scene!=='tiles' && !s.trail.includes('tiles')) {
      // An untouched puzzle from the old chapter can start with shuffled pieces.
      const fresh=start();
      s.order=fresh.order;
      s.tiles=fresh.tiles;
    } else if (!Array.isArray(s.order) || s.order.length!==4 || !aligned.every(i=>s.order.includes(i))) {
      s.order=aligned;
    }
  }
  function validTrip(s) {
    const ids = a => Array.isArray(a) && a.every(v => typeof v === 'string');
    return Object.hasOwn(places,s.place) && ids(s.visited) && s.visited.every(id=>Object.hasOwn(places,id))
      && ids(s.clues) && ids(s.trail)
      && typeof s.scene === 'string' && Number.isInteger(s.paint) && s.paint >= 0 && s.paint <= 511
      && Array.isArray(s.tiles) && s.tiles.length === 4 && s.tiles.every(n => Number.isInteger(n) && n >= 0 && n < 4);
  }
  function restore(raw) {
    try {
      const s = JSON.parse(raw);
      if (validTrip(s)) {
        restoreTiles(s);
        if (s.scene==='explain' || s.scene==='revisit') {
          s.scene='report';
          s.trail=s.trail.filter(id=>id!=='report');
        }
        const pages = new Set([...Object.keys(scenes(s)), 'journal',
          'menu','help','reset','pattern','keepsake','postcard']);
        const last = {menu:0,help:0,reset:0,journal:1,globe:1,atlantic:1,islands:1};
        s.pages = Object.fromEntries(Object.entries(s.pages || {}).filter(
          ([id,n]) => pages.has(id) && Number.isInteger(n) && n > 0 && n <= (last[id] ?? 4)));
        s.trail = s.trail.filter(id => pages.has(id));
        if (!pages.has(s.scene)) travel(s,s.place);
        return s;
      }
    } catch { /* An incomplete save must still allow a new trip. */ }
    return start();
  }
  function record(s,id) {
    if (!s.clues.includes(id)) s.clues.push(id);
  }
  function turn(s,i) {
    if (s.clues.includes('tile')) return;
    s.tiles[i] = (s.tiles[i]+1)%4;
    checkTiles(s);
  }
  function swap(s,a,b) {
    if (s.clues.includes('tile')) return;
    for (const row of [s.order,s.tiles]) [row[a],row[b]]=[row[b],row[a]];
    checkTiles(s);
  }
  function checkTiles(s) {
    if (s.tiles.every((turns,i) => turns===0 && s.order[i]===i)) record(s,'tile');
  }
  function travel(s,id) {
    if (!s.visited.includes(id)) s.visited.push(id);
    const street = s.place === id && s.pages[id];
    s.place = id;
    s.scene = id === 'lisbon' && !s.clues.includes('letter') ? 'arrival' : id;
    s.trail = [];
    s.pages = street ? {[id]:street} : {};
  }
  function resume(s) {
    do { s.scene=s.trail.pop() || s.place; }
    while (['menu','globe','atlantic','islands'].includes(s.scene));
  }
  function follow(s,to) {
    if (to==='resume') return resume(s);
    // A lead starts a new activity. Close the journal and menu before following it.
    if (s.scene==='journal' && !s.pages.journal && to!=='menu') resume(s);
    if (s.scene==='deckhand' && to==='ferry') record(s,'pennant');
    if (to==='cafe') record(s,'tart');
    if (to==='letter') record(s,'letter');
    if (to==='ending') record(s,'solved');
    const earlier = s.trail.indexOf(to);
    if (earlier>=0) s.trail.length=earlier;
    else if (s.scene!==to) {
      s.trail.push(s.scene);
      delete s.pages[to];
    }
    s.scene=to;
  }
  function goal(s) {
    const has = id => s.clues.includes(id);
    if (has('solved')) return 'finished';
    if (!has('letter')) return s.place==='lisbon' ? 'letter' : 'home';
    if (!has('tile')) return s.place==='lisbon' ? 'workshop' : 'lisbon';
    if (!has('boat') && !has('balcony')) {
      if (s.place==='madalena') return 'ferry';
      return s.place==='horta' ? 'camera' : 'islands';
    }
    if (!has('mural')) return s.place==='horta' ? 'mural' : 'horta';
    return s.place==='lisbon' ? 'report' : 'return';
  }

  // The journal always offers the next useful action, even after a detour.
  const leads = {
    letter:['A letter is waiting at the café.','Open letter','letter'],
    home:['We left a letter at the café in Lisbon.','To Lisbon','@lisbon'],
    workshop:['Help Inês put the whale tiles together.','Tile shop','studio'],
    lisbon:['Inês has a tile shop in Lisbon.','To Lisbon','@lisbon'],
    islands:['Find the whale with a star in the Azores.','Open map','atlantic'],
    ferry:['Try the view across the water in Horta.','Take ferry','ferry'],
    camera:['Look for a white star on a whale’s tail.','Find a whale','@horta'],
    mural:['Paint your whale on the harbour wall.','To the wall','harbour'],
    horta:['The wall is in Horta, on Faial.','Find Horta','islands'],
    return:['Take your photo to Inês in Lisbon.','To Lisbon','@lisbon'],
    report:['Help Inês find the window in Dad’s photo.','Tile shop','report'],
    finished:['You found the window in Horta!'],
  };

  // Each option has a label, destination and optional point on the illustration.
  function lisbonScenes(s) {
    const has = id => s.clues.includes(id);
    const conclude = has('solved') ? 'ending' : has('mural') ? 'report' : 'studio';
    return {
      arrival: {
        art:'lisbon:1', title:'Lisbon · Portugal',
        body:'“A letter for us? I haven’t even unpacked.”',
        options:[['Open the letter','letter']],
      },
      letter: {
        art:'port:1', title:'A letter from Inês',
        body:'“Dad took this photo from a hotel window. Can you find the window?”',
        options:[['See Dad’s photo','photo']],
      },
      photo: {
        art:'photo:0', title:'Dad’s photo',
        body:'“Dad wrote Pico on the back. Look at the striped awning above the mountain.”',
        options:has('tile') ? [['Open the map','atlantic'],['Dad’s diary','diary']] : [['Meet Inês in Lisbon','@lisbon']],
      },
      lisbon: {
        art:'alfama:0', portrait:'map', title:'Lisbon · Alfama', hint:'Find the shop',
        body:has('mural') ? '“Let’s show Inês our photo. Remember the blue door?”'
          : '“Inês said to look for a whale above a blue door. That’s her tile shop.”',
        options:[['Tile workshop',conclude,[76,48,'door'],'Tile shop'],['Café','cafe',[30,42]],['Tram to the river','tram',[29,71,'tram'],'Tram']],
      },
      cafe: {
        art:'photo:1', portrait:'coffee', title:'Eugene',
        body:'“One custard tart for the trip. One for the walk to the tram.”',
        options:[['Walk to the shop',conclude],['Back to the street','@lisbon']],
      },
      tram: {
        art:'lisbon:1', title:'Lisbon · Tram',
        body:'“The Azores are across the ocean. All that way and we’re still in Portugal!”',
        options:[['Find the Azores','atlantic'],['Walk back uphill','@lisbon']],
      },
      studio: {
        art:'port:1', title:'Inês · Tile shop',
        body:has('tile') ? '“The whale on your tiles lives in the Azores. Will you take her picture?”'
          : '“Dad’s whale got mixed up! Drag the tiles to swap them. Tap to turn.”',
        options:has('tile') ? [['Fly to the Azores','atlantic'],['Study the tiles','tiles']] : [['Fix the tiles','tiles']],
      },
      tiles: {
        art:'alfama:1', portrait:'map', title:'Eugene',
        body:has('tile') ? '“A white star on her tail! Let’s find this whale in the Azores.”' : '',
        options:has('tile') ? [['Fly to the Azores','atlantic'],['Dad’s diary','diary']] : [],
      },
      diary: {
        art:'photo:0', title:'Dad’s diary',
        body:'“The ferry sails west from Madalena. At sunset, the whale swims past my window.”',
        options:[['Open the map','atlantic'],['See the photo','photo']],
      },
    };
  }

  function islandScenes(s) {
    const has = id => s.clues.includes(id);
    const crossing = [['Board the ferry','ferry',[75,45],'Ferry'],['Read the chart','islands',[23,55],'Chart']];
    return {
      madalena: {
        art:'port:0', portrait:'map', title:'Madalena · Pico', hint:'Ferry to Horta',
        body:has('tile') ? '“Low hills. No mountain. I think we’re on the wrong island! Ferry to Horta?”'
          : '“The ferry goes to Horta. They have room for two. What about my bags?”',
        options:has('tile') ? [...crossing,['Ask the deckhand','deckhand',[53,74],'Deckhand']] : crossing,
      },
      deckhand: {
        art:'port:0', title:'The deckhand',
        body:'“My sister runs the red boat in Horta. Show her this flag for a tip.”',
        options:[['Take flag & sail','ferry'],['Stay in town','@madalena']],
      },
      ferry: {
        art:'water:0', portrait:'rain', title:'Ferry to Faial',
        body:'“Look back. That’s Mount Pico! How long before the floor stops moving?”',
        options:[['Step ashore in Horta','@horta']],
      },
    };
  }

  function hortaScenes(s) {
    const has = id => s.clues.includes(id);
    const shot = has('boat') || has('balcony');
    const early = has('letter') ? '“We forgot to visit the tile shop in Lisbon.”' : '“We left a letter on the café table in Lisbon!”';
    return {
      horta: {
        art:'faial:0', portrait:'rain', title:'Horta · Faial', hint:shot?'Visit the wall':'Find the whale',
        body:!has('tile') ? early : has('mural') ? '“Our whale is still on the wall. Let’s have a look!”'
          : shot ? '“We’ve got the photo. Let’s paint our whale on the harbour wall.”'
          : '“We can spot the whale from a boat or a balcony. I vote for the balcony.”',
        options:!has('tile') ? [['Return to Lisbon','@lisbon'],['Visit the harbour','harbour']] :
          [['Hotel balcony','balcony',[41,41],'Balcony'],['Skipper’s boat','boat',[76,64,'boat'],'Boat'],['Harbour wall','harbour',[32,64,'wall'],'Wall']],
      },
      boat: {
        art:'water:0', portrait:'rain', title:'On the boat',
        body:has('pennant') ? '“The skipper knows that flag! Her tip? Look for a star on the leftmost tail.”'
          : '“Tap the tail with a white star. Then press the red button.”', options:[],
      },
      balcony: {
        art:'water:1', portrait:'coffee', title:'Hotel balcony',
        body:'“Slide the sun to sunset. When the whale appears, press the red button.”', options:[],
      },
      caught: {
        art:s.lastShot==='boat' ? 'water:0' : 'water:1', portrait:'camera', title:'Eugene',
        body:has('mural') ? '“Another photo! Does her tail match the one we painted?”'
          : '“We got her! Let’s paint that starry tail on the harbour wall.”',
        options:[['Visit the wall','harbour'],['Another view','@horta']],
      },
    };
  }

  function wallScenes(s) {
    const has = id => s.clues.includes(id);
    const shot = has('boat') || has('balcony');
    const early = has('tile') ? '“We need a whale photo first. Try the balcony or the boat.”'
      : '“Visiting sailors paint this wall. I usually just sign the guest book.”';
    return {
      harbour: {
        art:has('mural') ? 'marina:1' : 'marina:0', portrait:has('mural')?'camera':'rain', title:'Horta · Wall',
        body:has('mural') ? '“I’ve got blue paint on my best eyebrow. Let’s show Inês our photo!”'
          : shot ? '“Sailors paint this wall. See that empty spot? Swipe over it to paint our whale.”' : early,
        options:has('mural') ? [['Fly back to Lisbon','@lisbon'],['Stay in Horta','@horta']] :
          shot ? [['Paint the whale','paint'],['Go up the hill','@horta']] : [['Go up the hill','@horta']],
      },
      paint: {
        art:'marina:0', title:'Paint the whale', options:[['Paint a section','+paint']],
      },
    };
  }

  function conclusion(s) {
    const views = [['Madalena','rethink'],['Horta','ending'],['Compare photos','compare']];
    return {
      report: {art:'photo:0',title:'Which view matches?',options:views},
      rethink: {art:'photo:0',title:'Look for stripes!',options:views},
      compare: {
        art:'photo:0', title:'Compare the photos', options:[['Pick a view','report']],
      },
      ending: {
        art:'port:1', title:'Inês · Case solved',
        body:'“You found it! Dad was in Horta. Pico was the mountain he saw across the water.”',
        options:[['Next letter','north'],['Keep exploring','@lisbon']],
      },
      north: {
        art:'journal:1', title:'Iceland · Next trip',
        body:s.clues.includes('tart') ? '“Our whale’s in Iceland? One more night here. I still have a tart to finish.”'
          : '“They spotted our whale in Iceland. I’ve only just unpacked!”',
        options:[['Visit the journal','journal'],['Return to Lisbon','@lisbon']],
      },
    };
  }
  function atlasScenes(s) {
    return {
      globe: {
        title:'Where next?',
        body:'Spin the globe. Tap a country for its name. Our journey starts in Portugal.',
        options:[['Zoom to Portugal','atlantic'],['Resume the journey','resume']],
      },
      atlantic: {
        title:'West of Lisbon',
        body:'Follow the plane west to the Azores. All nine islands belong to Portugal.',
        options:[['Explore the Azores','islands'],['Go to Lisbon','@lisbon'],['World map','globe']],
      },
      islands: {
        title:'Two islands',
        body:s.clues.includes('tile') ? 'Try either port. The ferry goes from Madalena to Horta.' :
          'Faial and Pico face each other across the water. Tap a port to visit.',
        options:[['Travel to Horta','@horta'],['Travel to Madalena','@madalena'],['Atlantic route','atlantic']],
      },
    };
  }

  function scenes(s) {
    return {...lisbonScenes(s), ...islandScenes(s), ...hortaScenes(s), ...wallScenes(s), ...conclusion(s), ...atlasScenes(s)};
  }
  Object.assign(chapter,{start,restore,record,turn,swap,travel,follow,goal,leads,places,scenes});
}
