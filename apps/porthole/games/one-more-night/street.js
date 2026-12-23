// Original 2x sprites. Each pose is anchored to a chair, a paving stone or the quay.
const streetInk={
  '#':'#251b33', b:'#5d2830', w:'#fff6cf', v:'#b3c7d7', l:'#3b4771', n:'#223158',
  g:'#eda539', y:'#ffda64', a:'#ac511f', h:'#663526', t:'#bc6039', s:'#ef9853',
  f:'#ffca82', r:'#c02a39', R:'#ff6044', c:'#095867', C:'#168d90', m:'#5ec8ae',
};

function streetSprite(ctx,rows,x,y) {
  for (const [j,row] of rows.entries()) {
    for (let i=0;i<row.length;i++) {
      if (row[i]==='.') continue;
      ctx.fillStyle=streetInk[row[i]];
      ctx.fillRect(x+i,y+j,1,1);
    }
  }
}

const guests=[
  {
    sleeve:['mCC','Ccc','sft'], delay:0,
    head:['..####..','.bhha##.','bhh#hhs#','#bb#sfff','#b#tf#ff','.##sfssf','..#tffs.','...ts...'],
    coat:['..#wfw#.', '.#cmwC#.', '#cCmCCc#', '#ccCCcc#', '#ccccc##', '##cccnnn','#nnnlnll'],
  },
  {
    sleeve:['RRr','rrb','sft'], delay:42,
    head:['..####..','.b#bah##','h#bb#bff','##b#sffg','#bbtf#ff','.#gyfssf','..#tsfr.','...ts...'],
    coat:['..#wfw#.', '.#RRwR#.', '#rRRRrr#', '#brRrrr#', '#rrrbr##', '##rrrnnn','#nvwnlln'],
  },
  {
    sleeve:['wvl','lnn','sft'], delay:32,
    head:['..#vv#..','.lvwwvv.','lvv#vvsf','#vl#sfff','.lltf#ff','.vlsfsst','..lvwwv.','...ll...'],
    coat:['..#wfw#.', '.#nlvln.', '#nlllwn#', '#nwwvvl#', '#nnllln#', '#nnnnbbb','#bbblbbl'],
  },
  {
    sleeve:['ygg','gaa','sft'], delay:5,
    head:['..#gg#..','.#gyyyg.','gggyyygg','#bh#ssff','b#btf#ff','.#bsfssf','..#tffs.','...ts...'],
    coat:['..#wfw#.', '.#ggww#.', '#ayyygg#', '#agyyga#', '#aaggan#', '##aacnnn','#cclllln'],
  },
];
const cupPoses=[
  ['...#www#','...#vvv#','stsfh##.','tt##....'],
  ['..#www#','..#vvv#','..sf##.','.sf#...','tt#....'],
  ['.#www#','.#vvv#','.sf##.','sf#...','sf#...','t#....'],
];
function atTable(ctx,x,y,seat,frame) {
  const side=seat%2 ? -1:1;
  ctx.save();
  ctx.translate(x,y);
  ctx.scale(side,1);
  const guest=guests[seat];
  const tick=(frame+guest.delay)%104;
  const sip=tick<8 || tick>29 ? 0 : tick<11 || tick>26 ? 1 : 2;
  const nod=side<0 && (tick===55 || tick===56 || tick===61 || tick===62);
  streetSprite(ctx,['#nnnnl#','#nn..n#','.n#.nl#','.n#..##','.###.##'], -3,3);
  streetSprite(ctx,guest.coat,-4,-4);
  streetSprite(ctx,guest.head,-4+(sip===2?1:0),-12+(nod?1:0));
  streetSprite(ctx,guest.sleeve,-2,-2);
  streetSprite(ctx,cupPoses[sip],0,[-2,-4,-6][sip]);
  ctx.restore();
}

const sunHat=['...#ggg#...', '..#gyyyg#..', '..#ararab..', '#gyyyyyyyg#',
  '.#a#h#stf..', '.#bbbsf#s..', '..#h#tfff..', '...#btsr...'];
const dress=['...#wfw#..','..#RRfwR#.', '.#wRRRRrw#', '.#vvrRrrv#', '..#srrrb#.',
  '..#srvwv#.', '..#tlCCmc#', '.#cCCmCCc#', '.#cmCCcCc#', '#CcCCcCCcc#','#mCmcmmCmm#','.##ccccc##.'];
const steps=[
  ['.t#...ts.', '.s#....s#', '.n#....n#', '.###...###'],
  ['..t#.ts..', '...t#s#..', '..n#.n#..', '.....###.'],
  ['..ts..t#.', '.s#....s#', '.n#....n#', '.###...###'],
  ['...st.t#.', '...#s#s..', '...#n#..n', '...###...'],
  ['..ts..t#.', '..ts..s#.', '..n#..n#.', '..###.###'],
];

function marketWalk(ctx,frame) {
  // The customer walks between the tram and the flower pot, then stops to look.
  const t=(frame+16)%172;
  const phase=t%86;
  const walking=phase<48;
  const travel=Math.min(phase,48);
  const x=112+Math.round((t<86?travel:48-travel)*.55);
  const y=187+Math.round(3*Math.sin((x-112)/9));
  const step=walking ? Math.floor(phase/3)%4 : 4;
  ctx.save();
  ctx.translate(x,y);
  ctx.scale(t<86?1:-1,1);
  ctx.fillStyle='#492c526e';
  ctx.fillRect(-6,0,12,2);
  ctx.fillRect(-4,2,8,1);
  streetSprite(ctx,steps[step],-4,-4);
  const bob=step===1 || step===3 ? -1:0;
  streetSprite(ctx,dress,-5,-16+bob);
  streetSprite(ctx,sunHat,-5,-24+bob+(phase>57 && phase<71?1:0));
  streetSprite(ctx,['.sts','.s#s','#yggg#','#ggyg#','.aaga.'], -5+(walking?[-1,0,1,0][step]:0),-10+bob);
  ctx.restore();
}

function deckhand(ctx,frame) {
  ctx.save();
  ctx.translate(122,169);
  ctx.fillStyle='#492c527d';
  ctx.fillRect(-7,0,17,2);
  streetSprite(ctx,[
    '...########...', '..#llvvllnn#..', '.#lllnnnlnnn#.', '.#nnnyglnlln#.',
    '..#gggggggn#..', '.###########..', '.#bhsttsfshb#.', '.#h##sff##sh#.',
    '.tbt#sff#stf#.', '.tfssgffffsf#.', '..bbthhhttb#..', '..#h#www#hb#..',
    '...#bhhhbb#...', '..#vw####wvl#.', '.#nvlwffwlvnn#', '.#vvwvlwwwwvv#',
    '.#nnnnnnnnnnn#', '.#vvwvvvvwwvv#', '..#nnnnnnnns#.', '..#vvwwwwwvs#.',
    '..#nnnnnnnn#..', '..#vvvvvvvv#..', '..##bbgybb##..', '..#lnnnnnll#..',
    '..#llnn#nll#..', '..#nln#.#ln#..', '..#nln#.#ln#..', '..#nnn#.#nn#..',
    '..#nnn#.#nn#..', '..#nln#.#ln#..', '..####..####..', '.#blb#..#blb#.',
    '######..######',
  ],-7,-33);
  const wave=frame%89;
  if (wave>5 && wave<29) {
    const dx=[0,1,0,-1][Math.floor(wave/3)%4];
    streetSprite(ctx,['f.f','fff','ssf','tss'],dx-11,-24);
    streetSprite(ctx,['ts....','tsf...','.ssv..','..vnv.','...vnw'],-11,-20);
  } else streetSprite(ctx,['.vlw','nnnv','vwwn','.tss','.tsf','.tsf','.tsf','..sf'],-8,-18);
  ctx.fillStyle='#753e25';
  ctx.fillRect(9,-31,2,20);
  ctx.fillStyle='#ffcc64';
  ctx.fillRect(9,-31,1,19);
  streetSprite(ctx,['.yy.','gyyg','.aa.'],8,-33);
  streetSprite(ctx,['ggg','gyyyyg','gyyyyyyyg','gyyyryyyyyyg','gyyrrryyyyyyyg','gyyrrryyyyg','gyrgyryg','gyyyg','gg'],11,-30+Math.floor(frame/7)%2);
  streetSprite(ctx,['...sff','..tsfs','tsstst','ttt...'],5,-17);
  ctx.restore();
}

function streetLife(ctx,art,frame) {
  if (art==='alfama:0') {
    atTable(ctx,60,90,0,frame);
    atTable(ctx,79,90,1,frame);
    marketWalk(ctx,frame);
  }
  if (art==='coast:0') {
    atTable(ctx,92,109,2,frame);
    atTable(ctx,109,108,3,frame);
  }
  if (art==='port:0') deckhand(ctx,frame);
}
