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
    tiles: [1, 3, 2, 1], paint: 0, trail: [], pages: {},
  });
  function restore(raw) {
    try {
      const s = JSON.parse(raw);
      const ids = a => Array.isArray(a) && a.every(v => typeof v === 'string');
      if (Object.hasOwn(places,s.place) && ids(s.visited) && s.visited.every(id=>Object.hasOwn(places,id))
          && ids(s.clues) && ids(s.trail)
          && typeof s.scene === 'string' && Number.isInteger(s.paint) && s.paint >= 0 && s.paint <= 511
          && s.tiles.length === 4 && s.tiles.every(n => Number.isInteger(n) && n >= 0 && n < 4)) {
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
    if (s.tiles.every(v => !v)) record(s,'tile');
  }
  function travel(s,id) {
    if (!s.visited.includes(id)) s.visited.push(id);
    const street = s.place === id && s.pages[id];
    s.place = id;
    s.scene = id === 'lisbon' && !s.clues.includes('letter') ? 'arrival' : id;
    s.trail = [];
    s.pages = street ? {[id]:street} : {};
  }
  function follow(s,to) {
    if (to==='resume') {
      do { s.scene=s.trail.pop() || s.place; }
      while (['menu','globe','atlantic','islands'].includes(s.scene));
      return;
    }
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
    if (!has('tile')) return s.place==='lisbon' ? 'workshop' : 'lisbon';
    if (!has('balcony') && !has('boat')) return s.place==='horta' ? 'camera' : 'islands';
    if (!has('mural')) return 'mural';
    return s.place==='lisbon' ? 'report' : 'return';
  }

  const leads = {
    workshop:'Find the workshop with a whale above its door in Alfama.',
    lisbon:'The letter came from a workshop in Lisbon. Start there.',
    islands:'Trace the morning ferry in the diary. Which shore was the photographer on?',
    camera:'Look for the whale from the tiles. Try the balcony or head out to sea.',
    mural:'There’s a blank stretch of wall on the breakwater in Horta.',
    return:'Take your new photograph back to Inês in Lisbon.',
    report:'Visit Inês in her workshop and tell her where her father stood.',
    finished:'The case is closed. You can still explore, take a second photograph or read your next letter.',
  };
  const letter = '“My father wrote ‘Pico’ on the back of this photograph in his immaculate hand. He had a gift for being precise and unhelpful.”';
  const diary = '“The glaze arrived on the morning ferry from Madalena. I watched it sail west across the channel, straight towards the window of my room.”';

  // Every option has a label, destination and optional point on the round illustration.
  function lisbonScenes(s) {
    const has = id => s.clues.includes(id);
    const conclude = has('solved') ? 'ending' : has('mural') ? 'report' : 'studio';
    return {
      arrival: {
        art:'lisbon:1', tag:'Chapter 01   /   Portugal', title:'The Wrong Island',
        body:'Eugene booked one quiet night in Lisbon. On the café table lies a letter for the two of you.',
        voice:'I’ve been here eleven minutes. Who could possibly have my address?',
        options:[['Open the letter','letter',[63,84]]],
      },
      letter: {
        art:'photo:1', tag:'Correspondence   /   Inês', title:'Dear travellers,',
        body:letter, note:'“Will you find the window he stood at? Bring the photograph to my workshop in Alfama. Look for the whale above the door.”',
        options:[['Examine the photograph','photo',[55,80]],['Explore Alfama','@lisbon']],
      },
      photo: {
        art:'photo:0', tag:'Evidence   /   Silver print', title:'A single word',
        body:'Pico. There’s a ferry in the foreground, a mountain on the far shore and a striped awning just above the lens.',
        voice:'The photographer appears to have done his fieldwork from a hotel. I like him already.',
        options:has('tile') ? [['Compare the diary','diary'],['Open the chart','islands']] : [['Find the workshop','@lisbon']],
      },
      lisbon: {
        art:'alfama:0', tag:'Lisbon   /   Alfama', title:'Follow the tiles',
        body:has('mural') ? 'The blue shutters are open. There’s a space in the window of the tile shop, exactly the size of a postcard.' : 'The tram rattles downhill to the water. Pink flowers spill over a café awning. A painted sign swings above a blue door.',
        options:[['Tile workshop',conclude,[76,48,'door'],'Tile shop'],['Café','cafe',[30,42]],['Tram to the river','tram',[29,71],'Tram']],
      },
      cafe: {
        art:'photo:1', tag:'Alfama   /   Café', title:'One for the road',
        body:'The waiter recognises the handwriting. “Inês still keeps a table for her father on Sundays. She spreads his old sketches on it and orders two coffees.”',
        voice:'One of these custard tarts is for the journey. The other is for the walk to the tram.',
        options:[['Walk to the shop',conclude],['Back to the street','@lisbon']],
      },
      tram: {
        art:'lisbon:1', tag:'Alfama   /   Tram stop', title:'Down to the river',
        body:'The driver points west, down the Tagus. “Beyond the bridge, the Atlantic. Beyond that, the Azores. Still Portugal, mind you.”',
        options:[['Find the Azores','atlantic'],['Walk back uphill','@lisbon']],
      },
      studio: {
        art:'port:1', tag:'Lisbon   /   The workshop', title:'Inês, the ceramist',
        body:has('tile') ? '“Father made that panel the week he got back from the islands. Try looking at the ferry crossing from the other end.”' : '“Father left me four tiles and a box of notes. The movers put them back every which way. Would you help me make sense of them?”',
        options:has('tile') ? [['Read the diary','diary'],['Study the tiles','tiles'],['Explore Alfama','@lisbon']] : [['Assemble the tiles','tiles',[53,70]]],
      },
      tiles: {
        art:'alfama:1', tag:'Workshop   /   Azulejos', title:has('tile') ? 'The white star' : 'Four pieces of blue',
        body:has('tile') ? '“The star on the right fluke! He painted this whale everywhere. Here, take his diary. I’ve marked the page that mentions the ferry.”' : 'Tap each tile to turn it a quarter turn. Follow the blue border around the corners, then join the waves across the seams.',
        options:has('tile') ? [['Read the diary','diary'],['See the photograph','photo']] : [],
      },
      diary: {
        art:'photo:0', tag:'Evidence   /   Field notes', title:'The morning ferry',
        body:diary, note:'Pico is both an island and a mountain in the Azores. Which one did the photographer mean?',
        options:[['Trace the crossing','atlantic'],['Study the photograph','photo']],
      },
    };
  }

  function islandScenes(s) {
    const has = id => s.clues.includes(id);
    const crossing = [['Board the ferry','ferry',[75,45],'Ferry'],['Read the chart','islands',[23,55],'Chart']];
    return {
      madalena: {
        art:'port:0', tag:'Pico   /   Ferry landing', title:'Madalena',
        body:'The hills across the water are low and green. Behind you, the summit of Pico disappears into cloud. A deckhand calls out, “Westbound for Horta! Room for two.”',
        voice:has('tile') ? 'We’ve come all this way to stand on the wrong side of a photograph.' : 'He said there was room for two. He made no promises about the luggage.',
        options:has('tile') ? [...crossing,['Ask the deckhand','deckhand',[53,74],'Deckhand']] : crossing,
      },
      deckhand: {
        art:'port:0', tag:'Pico   /   A detour', title:'The red pennant',
        body:'“I know that star. My sister skippers the red boat in Horta. Show her this pennant and she’ll take you out.”',
        options:[['Take the pennant','ferry'],['Stay in Madalena','@madalena']],
      },
      ferry: {
        art:'water:0', tag:'At sea   /   Westbound', title:'Across the channel',
        body:'Look back at Pico, wreathed in cloud. The ferry sails west. Ahead, on Faial, the windows of Horta glint in the sun.',
        options:[['Step ashore in Horta','@horta']],
      },
    };
  }

  function hortaScenes(s) {
    const has = id => s.clues.includes(id);
    const shot = has('boat') || has('balcony');
    const view = 'Across the channel stands Pico. The last sliver of sunlight is still clinging to the summit.';
    const hotel = has('letter') ? 'Inês might know why her father chose this view. Her workshop is back in Lisbon.'
      : 'A waiter brings a telegram from Lisbon. “You left something on the café table.”';
    return {
      horta: {
        art:'faial:0', tag:'Faial   /   Horta', title:'A room with a view',
        body:!has('tile') ? view+' '+hotel : shot ? 'The photograph is safe in your journal. The harbour wall lies just beyond the jetty. Or try the other viewpoint while the light lasts.' : 'Across the water, Pico fits the photograph. A striped awning shades a hotel balcony. At the pier, a skipper waves you aboard.',
        voice:shot ? '' : 'I’m all for getting closer to nature. Does this room have a balcony?',
        options:!has('tile') ? [['Return to Lisbon','@lisbon'],['Visit the harbour','harbour']] :
          [['Hotel balcony','balcony',[41,41],'Balcony'],['Skipper’s boat','boat',[76,64],'Boat'],['Harbour wall','harbour',[32,64,'wall'],'Wall']],
      },
      boat: {
        art:'water:0',tag:'Horta   /   At sea',title:'Three flukes',
        body:has('pennant') ? 'The skipper spots her brother’s pennant. “For family, a tip. Watch the right fluke. A star, not a crescent.”' : 'Three whales surface in the bay. Only one wears the mark from the blue tiles.',
        note:'Tap a tail to focus. When you recognise the marking, press the red shutter.', options:[],
      },
      balcony: {
        art:'water:1',tag:'Horta   /   Hotel',title:'Under the awning',
        body:'The hotel keeper remembers the potter. “He stayed for a week. Every day at dusk, he put down his coffee and reached for his camera.”',
        note:'Slide the sun to dusk. When the star appears below Pico, press the red shutter.', options:[],
      },
      caught: {
        art:s.lastShot==='boat' ? 'water:0' : 'water:1',tag:'Field journal   /   Photograph',title:'There she is.',
        body:s.lastShot==='boat' ? 'The star flashes white. Back at the quay, the skipper points to a striped awning. “The potter watched for her there every evening.”' : 'The white star, just where he painted it. Under the striped awning, you can almost see him waiting for the light.',
        options:[['Visit the harbour wall','harbour'],['Another viewpoint','@horta']],
      },
    };
  }

  function wallScenes(s) {
    const has = id => s.clues.includes(id);
    const shot = has('boat') || has('balcony');
    const wall = has('mural') ? 'marina:1' : 'marina:0';
    return {
      harbour: {
        art:wall, tag:'Horta   /   The breakwater',title:has('mural') ? 'Your mark on Faial' : 'A space on the wall',
        body:has('mural') ? 'The lamps come on. Your whale has a home between a sailboat and an octopus. There’s someone who ought to see it.' : 'Visiting sailors leave a painting on the breakwater before they set sail. There’s an empty rectangle between a sailboat and an octopus.',
        note:shot || !has('tile') ? '' : 'Find the whale with the white star before you pick up the brush.',
        options:has('mural') ? [['Fly back to Lisbon','@lisbon'],['Stay in Horta','@horta']] : shot ? [['Paint the whale','paint',[52,67]],['Go up the hill','@horta']] : [['Go up the hill','@horta']],
      },
      paint: {
        art:'marina:0', tag:'Horta   /   Studio at sea',title:'A brushful of blue',
        body:'Use your photograph as a stencil. Sweep your finger across the empty wall to fill it with blue glaze and gold stars.',
        options:[['Paint a section','+paint']],
      },
    };
  }

  function conclusion(s) {
    return {
      report: {
        art:'port:1',tag:'Lisbon   /   The workshop',title:'Where did he stand?',
        body:'Inês lays the old print beside yours. “He wrote Pico. Where should I put the pin on my map?”',
        options:[['Madalena, on Pico','rethink'],['Horta, on Faial','explain'],['Compare the prints','compare']],
      },
      compare: {
        art:'photo:0',tag:'Lisbon   /   The evidence',title:'Then and now',
        body:'Slide the brass divider to compare his photograph with yours. Look past the ferry and the whale. Which outline do you recognise in both?',
        note:diary,
        options:[['Place the pin','report']],
      },
      rethink: {
        art:'port:0', tag:'Lisbon   /   A second look',title:'Turn around',
        body:'“On Madalena’s jetty, where was the mountain? Which way did the ferry sail to reach Father’s window?”',
        options:[['Try another pin','report'],['Read the diary','diary']],
      },
      explain: {
        art:'photo:0',tag:'Lisbon   /   The evidence',title:'What convinced you?',
        body:'Inês traces the ferry’s wake with a finger. “What puts him on the far side of the channel?”',
        options:[['The ferry sailed west','ending'],['The whale’s white star','revisit']],
      },
      revisit: {
        art:'alfama:1', tag:'Lisbon   /   The evidence', title:'A moving witness',
        body:'“It’s certainly his whale. But she can swim to either side of the channel. Father’s room, on the other hand…”',
        options:[['Look at the ferry','explain']],
      },
      ending: {
        art:'marina:1',tag:'Chapter 01   /   Complete', title:'The right window',
        body:'“Pico was what he saw.” Inês turns the photograph over. Under the old caption, she writes Horta, Faial. She hangs a print of your mural in her window.',
        voice:s.clues.includes('tart') ? 'I never did finish that second tart. We could stay one more night.' : 'Do you suppose that café is still open? We could stay one more night.',
        options:[['Open the next letter','north'],['Keep exploring','@lisbon']],
      },
      north: {
        art:'journal:1',tag:'Postscript   /   Iceland',title:'Return address unknown',
        body:'A sailor in Iceland sends a sketch of the same whale. The star is on the other side. Tucked inside is a strip of photographic negatives.',
        voice:'I’ve been looking at the timetable. Purely out of curiosity. There’s a flight on Thursday.',
        note:'End of The Wrong Island. Your journal and both islands are still open.',
        options:[['Visit the journal','journal'],['Return to Lisbon','@lisbon']],
      },
    };
  }
  function atlasScenes(s) {
    return {
      globe: {
        tag:'Travel atlas   /   World', title:'Where next?',
        body:'Drag to spin the globe. Touch a country to see its name. This chapter follows the coast of Portugal out into the Atlantic.',
        options:[['Zoom to Portugal','atlantic'],['Resume the journey','resume']],
      },
      atlantic: {
        tag:'Travel atlas   /   Portugal', title:'West of Lisbon',
        body:'The Azores lie far out in the Atlantic. The nine islands and Lisbon belong to the same country. Follow the flight path to the islands, or return to the mainland.',
        options:[['Explore the Azores','islands'],['Go to Lisbon','@lisbon'],['World map','globe']],
      },
      islands: {
        tag:'Travel atlas   /   Azores', title:'Two ports, one channel',
        body:s.clues.includes('tile') ? 'The morning ferry sailed west from Madalena towards the photographer. Which port would give you his view?' : 'Faial and Pico face each other across a narrow channel. Pick a port to explore. You can cross by ferry.',
        options:[['Travel to Horta','@horta'],['Travel to Madalena','@madalena'],['Atlantic route','atlantic']],
      },
    };
  }

  function scenes(s) {
    return {...lisbonScenes(s), ...islandScenes(s), ...hortaScenes(s), ...wallScenes(s), ...conclusion(s), ...atlasScenes(s)};
  }
  Object.assign(chapter,{start,restore,record,turn,travel,follow,goal,leads,places,scenes});
}
