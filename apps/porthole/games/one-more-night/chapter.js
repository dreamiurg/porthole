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
    tiles: [3, 1, 2, 0], order: [3, 2, 0, 1], paint: 0, trail: [], pages: {}, stops: [],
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
  function cleanPosition(s,scenes) {
    const last = {arrival:intro.length+1,menu:0,reset:0,journal:1,globe:1,atlantic:1,islands:1};
    const pages = Object.fromEntries(Object.entries(s.pages || {}).filter(
      ([id,n]) => scenes.has(id) && Number.isInteger(n) && n > 0 && n <= (last[id] ?? 4)));
    const trail = Array.isArray(s.trail) ? s.trail.filter(id=>scenes.has(id)) : [];
    return {place:s.place,scene:s.scene,pages,trail};
  }
  function restore(raw) {
    try {
      const s = JSON.parse(raw);
      if (validTrip(s)) {
        restoreTiles(s);
        if (s.scene==='help') {
          s.scene='menu';
          if (s.trail.at(-1)==='menu') s.trail.pop();
        }
        if (s.scene==='explain' || s.scene==='revisit') {
          s.scene='report';
          s.trail=s.trail.filter(id=>id!=='report');
        }
        const pages = new Set([...Object.keys(scenes(start())), 'journal',
          'menu','reset','pattern','keepsake','postcard']);
        const position=cleanPosition(s,pages);
        s.pages=position.pages;
        s.trail=position.trail;
        s.stops=Array.isArray(s.stops) ? s.stops.slice(-16)
          .filter(p=>pages.has(p?.scene) && Object.hasOwn(places,p.place))
          .map(p=>cleanPosition(p,pages)) : [];
        if (!pages.has(s.scene)) {
          s.scene=s.place;
          s.trail=[];
          s.pages={};
        }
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
  // A page of the opening past the title, not a map or the bag over it.
  const opened = (id,pages) => !['menu','journal','globe','atlantic','islands'].includes(id) &&
    (id!=='arrival' || pages.arrival>0);
  const inOpening = ({place,scene,trail,pages}) => place==='lisbon' && [...trail,scene].some(id=>opened(id,pages));
  // The second page of the letter hands over the favour, so a map must not lead past it to the street.
  // Its own button goes on, and once the tiles are done the letter is only read again.
  const midLetter = s => !s.clues.includes('tile') && s.scene!=='favor' && [...s.stops,s].filter(p=>p.place==='lisbon')
    .flatMap(p=>[...p.trail,p.scene].filter(id=>opened(id,p.pages))).at(-1)==='favor';
  // Until the letter is read, Lisbon is the page the player left there. From the title it is the page after Begin.
  function returnToLisbon(s) {
    while (s.place!=='lisbon' || !opened(s.scene,s.pages)) {
      if (s.place==='lisbon' && s.trail.length) s.scene=s.trail.pop();
      else if (s.stops.length) Object.assign(s,s.stops.pop());
      else break;
    }
    if (s.place==='lisbon' && opened(s.scene,s.pages)) return;
    Object.assign(s,{place:'lisbon',scene:'arrival',trail:[],pages:{arrival:1},stops:[]});
  }
  function travel(s,id) {
    if (!s.visited.includes(id)) s.visited.push(id);
    if (id==='lisbon' && (!s.clues.includes('letter') || midLetter(s))) return returnToLisbon(s);
    const street = s.place === id && s.pages[id];
    // Keep the route back, never a second copy of discoveries or puzzle state.
    const {place,scene,trail,pages}=s;
    s.stops.push({place,scene,trail,pages});
    if (s.stops.length>16) s.stops.shift();
    s.place = id;
    s.scene = id;
    s.trail = [];
    s.pages = street ? {[id]:street} : {};
  }
  function back(s) {
    const prior=s.stops.at(-1);
    // Picking the current port from its map skips the street introduction.
    if (s.scene===s.place && prior?.place===s.place && ['atlantic','islands'].includes(prior.scene)) {
      Object.assign(s,s.stops.pop());
    } else if (s.pages[s.scene]) s.pages[s.scene]--;
    else if (s.trail.length) s.scene=s.trail.pop();
    else if (s.stops.length) Object.assign(s,s.stops.pop());
    else if (s.scene===s.place || s.scene==='arrival') follow(s,'menu');
    else s.scene=s.place;
  }
  function resume(s) {
    do { s.scene=s.trail.pop() || s.place; }
    while (['menu','globe','atlantic','islands'].includes(s.scene));
  }
  function follow(s,to) {
    if (to==='resume') return resume(s);
    // A lead starts a new activity. Close the journal and menu before following it.
    if (s.scene==='journal' && !s.pages.journal && to===leads[goal(s)][2]) resume(s);
    if (s.scene==='deckhand' && to==='ferry') record(s,'pennant');
    const clue = {cafe:'tart', favor:'letter', photo:'print', ending:'solved'}[to];
    if (clue) record(s,clue);
    if (to==='journal') delete s.pages.journal;
    // Each shutter press produces a new picture. A bookmark returns to its journal.
    // Each visit to Inês keeps its own route back too, never to the words she said the first time.
    const fresh = to==='caught' || s.scene==='ending' || (s.scene==='journal' && to!=='menu');
    const earlier = fresh ? -1 : s.trail.lastIndexOf(to);
    if (earlier>s.trail.lastIndexOf('ending')) s.trail.length=earlier;
    else if (s.scene!==to) {
      s.trail.push(s.scene);
      delete s.pages[to];
    }
    s.scene=to;
  }
  function goal(s) {
    const has = id => s.clues.includes(id);
    if (has('solved')) return 'finished';
    if (!has('letter')) {
      if (s.place!=='lisbon') return 'home';
      if (s.scene==='letter' || s.trail.includes('letter')) return 'favor';
      return s.pages.arrival===intro.length+1 ? 'letter' : 'intro';
    }
    if (!has('tile')) return s.place==='lisbon' ? 'workshop' : 'lisbon';
    if (!has('boat') && !has('balcony')) return crossingGoal(s);
    if (!has('mural')) {
      if (s.place!=='horta') return 'horta';
      return has('balcony') ? 'mural' : 'window';
    }
    return s.place==='lisbon' ? 'report' : 'return';
  }

  function crossingGoal(s) {
    if (s.scene==='ferry'||s.trail.includes('ferry')) return 'ashore';
    if (s.place==='madalena') return 'ferry';
    return s.place==='horta' ? 'camera' : 'islands';
  }

  // The journal always offers the next useful action, even after a detour.
  const leads = {
    intro:['Join Eugene on his trip.','Continue','resume'],
    favor:['Inês wrote more on the back.','Turn the page','favor'],
    letter:['A letter is waiting at the café.','Open letter','letter'],
    home:['Our story is waiting for us.','To the story','@lisbon'],
    workshop:['Meet Inês at her tile shop. Look for a whale sign.','Tile shop','studio'],
    lisbon:['Inês has a tile shop in Lisbon.','To Lisbon','@lisbon'],
    islands:['Find the whale and the colors of Dad’s sunrise.','Open map','atlantic'],
    ferry:['Try the view across the water in Horta.','Take ferry','ferry'],
    ashore:['You’re on the ferry to Horta.','Step ashore','@horta'],
    camera:['Look for a white star on a whale’s tail.','Find a whale','@horta'],
    mural:['Paint your whale on the harbour wall.','To the wall','harbour'],
    window:['Take a sunrise photo under the striped awning.','Hotel balcony','balcony'],
    horta:['The hotel and the wall are in Horta, on Faial.','Find Horta','islands'],
    return:['Take your photo to Inês in Lisbon.','To Lisbon','@lisbon'],
    report:['Help Inês find the window in Dad’s photo.','Tile shop','report'],
    finished:['You brought Dad’s sunrise home from Horta!'],
  };

  const intro = [
    {art:'family:0',title:'Hi, I’m Eugene Levy!',
      body:'I’m an actor. I get nervous when I travel. Will you come along?',
      next:'I’ll come with you!'},
    {art:'family:0',title:'Eugene',layout:'card',
      body:'“My friend Inês sent this from her tile shop in Lisbon, Portugal.”',
      next:'Read the postcard'},
    {art:'visit:1',title:'A postcard from Inês',layout:'invite',
      body:'Dear Eugene, come to Lisbon for Dad’s birthday on Saturday! I’ll leave you a surprise at our café.',
      next:'Accept the invitation'},
    {art:'lisbon:0',title:'Eugene · Off to Portugal',
      body:'“Inês is waiting for us in Lisbon. Three days until the party! You get the window seat.”',
      next:'Fly to Lisbon'},
  ];

  function invitation() {
    return {
      arrival: {
        art:'visit:0', title:'Lisbon · Café', layout:'note',
        body:'“Inês left a letter! I was hoping for a tart.”',
        options:[['Open the letter','letter']],
      },
      letter: {
        art:'visit:0', title:'Dear Eugene,', layout:'paper',
        body:'When I was little, Dad woke me at dawn. A whale swam past our hotel in the Azores!',
        post:'We watched from our window, laughing at her splashes. Dad calls it his favorite sunrise.',
        options:[['Turn the page','favor']],
      },
      favor: {
        art:'visit:0', title:'A little favor', layout:'paper',
        body:'I want to paint that sunrise on tiles for his birthday. Our photo has no color.',
        post:'I can’t leave the shop. Will you find our window and photograph the sunrise?',
        options:[['Find Inês’s tile shop','@lisbon']],
      },
    };
  }

  // A street option can name an object in the scene and a short label for it.
  function lisbonScenes(s) {
    const has = id => s.clues.includes(id);
    const strolling = has('solved') || (has('tile') && !has('mural'));
    const conclude = has('solved') ? 'ending' : has('mural') ? 'report' : 'studio';
    return {
      photo: {
        art:'photo:0', title:'Dad’s photo',
        body:'“Pico is written on the back. See the mountain and the striped awning?”',
        clues:[
          ['Stripes','“A striped awning over the window. I’ll look for those stripes!”'],
          ['Mountain','“That must be Mount Pico. Look how far away it is!”'],
        ],
        options:has('tile') ? [['Open the map','atlantic'],['Dad’s diary','diary']] : [['Read Dad’s diary','diary']],
      },
      lisbon: {
        art:'alfama:0', portrait:'map', title:'Lisbon · Alfama', hint:strolling ? 'Where next?' : 'Find the shop',
        body:strolling ? '“We know this street now! The shop, the café or the tram?”'
          : has('mural') ? '“Let’s show Inês our photos. Remember the whale sign?”'
          : '“See the whale sign beside the open blue doors? That’s Inês’s tile shop.”',
        options:[['Tile workshop',conclude,'door','Tile shop'],['Café','cafe','cafe'],['Tram to the river','tram','tram','Ride tram']],
      },
      cafe: {
        art:'photo:1', title:'Eugene · At the café', crop:122,
        body:'“One custard tart for the trip. One for the walk to the shop.”',
        options:[['Walk to the shop',conclude],['Back to the street','@lisbon']],
      },
      tram: {
        art:'travel:0', title:'Lisbon · Tram',
        body:has('tile') ? '“The Azores are across the ocean. All that way and we’re still in Portugal!”'
          : '“Next stop, the river. Wait! There’s the whale sign, right outside our window!”',
        options:[has('tile') ? ['Find the Azores','atlantic'] : ['Walk to the shop',conclude],['Back to the street','@lisbon']],
      },
      studio: {
        art:'visit:1', title:'Inês · Tile shop', layout:has('tile')?'':'note',
        body:has('tile') ? '“Look for the whale with the white star. She swam right past our hotel!”'
          : '“You came! Here’s Dad’s diary. His photo is inside.”',
        options:has('tile') ? [['Fly to the Azores','atlantic'],['Study the tiles','tiles']] : [['See Dad’s photo','photo']],
      },
      pieces: {
        art:'visit:1', title:'Inês · Tile shop',
        body:'“I found Dad’s four tiles in a box. Can you put them together to see his whale?”',
        options:[['Fix the tiles','tiles']],
      },
      tiles: {
        art:'alfama:1', portrait:'map', title:'Eugene',
        body:has('tile') ? '“A white star! Dad wrote Pico. Let’s try Pico Island in the Azores. For Inês.”' : '',
        options:has('tile') ? [['Fly to the Azores','atlantic'],['Dad’s diary','diary']] : [],
      },
      diary: {
        art:'clues:0', title:'Dad’s diary',
        body:'“Our whale came back at sunrise! I drew her tail, then painted it on four tiles.”',
        options:has('tile') ? [['Open the map','atlantic'],['See the photo','photo']] : [['Ask about the tiles','pieces']],
      },
    };
  }

  // Before the tile the islands are a detour. They say where the story is and lead back to that page.
  function detour(s) {
    if (s.clues.includes('letter')) return ['“We forgot to visit the tile shop in Lisbon.”','Return to Lisbon'];
    if (s.stops.some(inOpening)) return ['“We were in the middle of our story.”','Back to the story'];
    const [place,trip]=s.place==='horta' ? ['Horta','visit the harbour'] : ['Pico','take the ferry'];
    return [`“Welcome to ${place}! Our story starts in Lisbon, but we can ${trip} first.”`,'Start the story'];
  }

  function islandScenes(s) {
    const has = id => s.clues.includes(id);
    const [early,start] = detour(s);
    const crossing = [['Board the ferry','ferry','ferry','Ferry'],['Read the chart','islands','chart','Chart']];
    return {
      madalena: {
        art:'port:0', portrait:'map', title:'Madalena · Pico', hint:'Ferry to Horta',
        body:has('solved') ? '“Hello, Pico! This time I know where the mountain is: right behind us. Ferry to Horta?”'
          : has('tile') ? '“Low hills. No mountain. I think we’re on the wrong island! Ferry to Horta?”'
          : early,
        options:has('tile') ? [...crossing,['Ask the deckhand','deckhand','deckhand','Ask crew']]
          : [[start,'@lisbon'],['Board the ferry','ferry']],
      },
      deckhand: {
        art:'clues:1', title:'The deckhand', crop:34,
        body:has('solved') ? '“Hello, sailors! The flag is ready if you want to sail to Horta.”'
          : '“My sister runs the little boat in Horta. Show her this flag for a tip.”',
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
    const needsWindow = goal(s)==='window';
    const [early,start] = detour(s);
    return {
      horta: {
        art:'coast:0', title:'Horta · Faial', hint:has('mural')?'See our whale':has('balcony')?'Visit the wall':needsWindow?'Find the balcony':'Find the whale',
        body:!has('tile') ? early : has('mural') ? '“Our whale is still on the wall. Let’s have a look!”'
          : has('balcony') ? '“We’ve got the sunrise. Let’s paint our whale on the harbour wall.”'
          : needsWindow ? '“We still need the sunrise. Which balcony has stripes?”'
          : '“We need a sunrise photo from the striped balcony. Want to spot our whale by boat first?”',
        options:!has('tile') ? [[start,'@lisbon'],['Visit the harbour','harbour']] :
          [['Hotel balcony','balcony','balcony','Balcony'],['Skipper’s boat','boat','boat','Boat'],['Harbour wall','harbour','wall','Wall']],
      },
      boat: {
        art:'coast:1', playArt:'water:0', title:'The skipper · Horta',
        body:has('boat') ? '“Welcome back! Your star whale is still out there. Want another photo?”'
          : has('pennant') ? '“My brother sent you! Look left through the camera. Find the white star.”'
          : '“Welcome aboard! Three whales are nearby. Can you photograph the one with a white star?”', options:[],
      },
      balcony: {
        art:'water:1', title:'Hotel balcony · Early morning',
        body:'“We stayed the night. There’s Pico! Open the camera, then slide right for sunrise.”', options:[],
      },
      caught: {
        art:s.lastShot==='boat' ? 'water:0' : 'water:1', portrait:'camera', title:'Eugene',
        body:needsWindow ? '“That’s our whale! Now we need the sunrise from the hotel. Remember the stripes?”'
          : has('mural') ? '“Another photo! Does her tail match the one we painted?”'
          : '“We’ve got the sunrise! Let’s leave a little surprise for Inês and Dad on the harbour wall.”',
        options:[needsWindow ? ['Hotel balcony','balcony'] : ['Visit the wall','harbour'],['Another view','@horta']],
      },
    };
  }

  function wallScenes(s) {
    const has = id => s.clues.includes(id);
    const early = has('tile') ? '“We need that sunrise for Inês. Let’s try the hotel with the striped awning.”'
      : '“Visiting sailors paint this wall. I usually just sign the guest book.”';
    return {
      harbour: {
        art:has('mural') ? 'marina:1' : 'marina:0', title:'Horta · Wall', crop:154,
        body:has('solved') ? '“Here she is! Every sailor who comes to Horta gets to see our whale.”'
          : has('mural') ? '“It took all day! I’ll send Inês a picture of our wall. Tomorrow’s the party!”'
          : has('balcony') ? '“Sailors paint this wall for luck. Let’s paint Dad’s whale so they can find her here.”' : early,
        options:has('mural') ? [['Fly back to Lisbon','@lisbon'],['Stay in Horta','@horta']] :
          has('balcony') ? [['Paint the whale','paint'],['Back to town','@horta']] : [['Back to town','@horta']],
      },
      paint: {
        art:'marina:0', title:'Paint the whale', options:[['Paint a section','+paint']],
      },
    };
  }

  function conclusion(s) {
    const first = !s.clues.includes('solved') || ['report','rethink','compare'].includes(s.trail.at(-1));
    const views = [['Madalena','rethink'],['Horta','ending'],['Compare photos','compare']];
    return {
      report: {art:'photo:0',title:'Which view matches?',options:views},
      rethink: {art:'photo:0',title:'Look for stripes!',options:views},
      compare: {
        art:'photo:0', title:'Compare the photos', options:[['Pick a view','report']],
      },
      ending: {
        art:'visit:1', title:'Inês · Back in Lisbon',
        body:first ? '“Horta! We saw Pico across the water. Pink clouds, purple hills. Now I can paint Dad’s sunrise!”'
          : '“You came back! Dad’s sunrise is still my favorite. Want to see it again?”',
        options:[['See Dad’s gift','gift'],['Keep exploring','@lisbon']],
      },
      gift: {
        art:'family:1', title:'Dad · Saturday in Lisbon',
        body:'“Inês, you remembered our whale! I can almost hear you laughing at that window.”',
        options:[['Mail from Iceland','north']],
      },
      north: {
        art:'travel:1', title:'Eugene · Back at the café',
        body:'“A sailor saw our whale off Iceland last summer! Tonight I’m staying in Lisbon for one more tart.”',
        options:[['Visit the journal','journal'],['Explore Lisbon','@lisbon']],
      },
    };
  }
  function atlasScenes(s) {
    const title=s.trail[0]==='arrival' && !s.pages.arrival && !s.clues.includes('letter');
    return {
      globe: {
        title:'Where next?',
        body:'Spin the globe. Tap a country for its name. Our journey starts in Portugal.',
        options:[['Zoom to Portugal','atlantic'],[title?'Back to title':'Resume the journey','resume']],
      },
      atlantic: {
        title:'West of Lisbon',
        body:'Follow the plane west to the Azores. All nine islands belong to Portugal.',
        options:[['Explore the Azores','islands'],['Go to Lisbon','@lisbon'],['World map','globe']],
      },
      islands: {
        title:'Two islands',
        body:s.clues.includes('tile') ? 'Try either place. The ferry goes from Madalena to Horta.' :
          'Faial and Pico face each other across the water. Tap a place to visit.',
        options:[['Travel to Horta','@horta'],['Travel to Madalena','@madalena'],['Atlantic route','atlantic']],
      },
    };
  }

  function scenes(s) {
    return {...invitation(), ...lisbonScenes(s), ...islandScenes(s), ...hortaScenes(s), ...wallScenes(s), ...conclusion(s), ...atlasScenes(s)};
  }
  Object.assign(chapter,{start,restore,record,turn,swap,travel,back,follow,goal,leads,places,scenes,intro});
}
