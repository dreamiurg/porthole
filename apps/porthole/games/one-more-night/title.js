// Title lettering on the same stepped grid as the landscape.
function titleLine(text, gold) {
  const glyphs = {
    ' ':[0,0,0,0,0,0,0,0,0],
    A:[28,62,119,99,99,127,127,99,99],
    "'":[12,12,24,0,0,0,0,0,0],
    C:[62,127,99,96,96,96,99,127,62],
    F:[127,127,96,96,126,96,96,96,96],
    P:[126,127,99,99,127,126,96,96,96],
    D:[124,126,103,99,99,99,103,126,124],
    E:[127,127,96,96,126,96,96,127,127],
    G:[62,127,99,96,111,103,99,127,62],
    H:[99,99,99,127,127,99,99,99,99],
    I:[63,63,12,12,12,12,12,63,63],
    L:[96,96,96,96,96,96,96,127,127],
    N:[99,115,123,123,111,111,103,99,99],
    O:[62,127,99,99,99,99,99,127,62],
    R:[126,127,99,99,127,126,108,102,99],
    S:[62,127,99,112,62,7,99,127,62],
    T:[63,63,12,12,12,12,12,12,12],
    W:[99,99,99,99,107,107,127,119,99],
  };
  const canvas=document.createElement('canvas');
  canvas.setAttribute('aria-hidden','true');
  canvas.width=text.length*9+3;
  canvas.height=15;
  const ctx=canvas.getContext('2d');
  function draw(radius,offset,color) {
    [...text].forEach((ch,i)=>glyphs[ch].forEach((row,y)=>{
      ctx.fillStyle=typeof color==='string' ? color : color[y];
      for(let x=0;x<7;x++) if(row & (64>>x)) {
        ctx.fillRect(i*9+2+x-radius,y+2+offset-radius,1+2*radius,1+2*radius);
      }
    }));
  }
  ctx.fillStyle="#0a132c";
  ctx.fillRect(2,1,canvas.width-4,12);
  draw(2,2,'#0a132c');
  draw(2,0,'#0a132c');
  draw(1,1,'#293550');
  draw(0,2,'#853832');
  draw(0,1,'#c4602a');
  draw(0,0,gold ? ['#fff9ad','#ffe879','#ffe879','#ffdb57','#ffca42','#ffca42','#ffb431','#ffa339','#ff9339']
    : ['#ffffff','#fffae0','#fffae0','#fffae0','#fff2c4','#fff2c4','#ffe9ad','#ffe9ad','#ffdf9c']);
  return canvas;
}
